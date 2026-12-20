// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// VHF ACARS (ARINC 618): 2400 bit/s, 1200 Hz for a bit change and 2400 Hz for no change,
// 7-bit characters with odd parity, LSB first. The BCS includes parity bits.
#include "acars.h"
#include <string.h>

#define ACARS_SYNC 0x011616u	// SYN, SYN, SOH in a right-shifting LSB-first register
#define ACARS_ETX 0x03u
#define ACARS_ETB 0x17u
#define ACARS_STX 0x02u
#define ACARS_DUP_SAMPLES (ACARS_AUDIO_HZ / 20u)

static uint16_t bcs_byte(uint16_t crc, uint8_t byte)
{
	crc ^= byte;
	for (unsigned i = 0; i < 8; i++)
		crc = (uint16_t)((crc >> 1) ^ ((crc & 1u) ? 0x8408u : 0u));
	return crc;
}

static void deliver(acars_rx_t *rx, const acars_lane_t *lane)
{
	uint16_t crc = 0;
	for (unsigned i = 0; i < lane->length; i++)
		crc = bcs_byte(crc, lane->data[i]);
	// Multiple timing phases often decode the same burst.
	if (rx->count && rx->last_crc == crc && rx->stats.samples - rx->last_at < ACARS_DUP_SAMPLES)
		return;
	rx->last_crc = crc;
	rx->last_at = rx->stats.samples;
	rx->stats.decoded++;
	acars_message_t *m = &rx->inbox[rx->next];
	if (++rx->next_id == 0)
		rx->next_id++;
	if (m->unread)
		rx->unread--;
	m->id = rx->next_id;
	m->unread = true;
	rx->unread++;
	for (unsigned i = 0; i < 7; i++)
		m->address[i] = (char)(lane->data[i + 1u] & 0x7Fu);
	m->address[7] = 0;
	for (unsigned i = 0; i < 2; i++)
		m->label[i] = (char)(lane->data[i + 9u] & 0x7Fu);
	m->label[2] = 0;
	const unsigned text_start = ACARS_HEADER_SIZE + 1u;
	unsigned n = lane->length > text_start ? lane->length - text_start - 1u : 0;
	for (unsigned i = 0; i < n; i++) {
		uint8_t ch = lane->data[text_start + i] & 0x7Fu;
		m->text[i] = ch == '\r' || ch == '\n' ? '\n' : ch >= 32u && ch < 127u ? (char)ch : ' ';
	}
	m->text[n] = 0;
	rx->next = (uint8_t)((rx->next + 1u) % ACARS_INBOX_SIZE);
	if (rx->count < ACARS_INBOX_SIZE)
		rx->count++;
}

static void character(acars_rx_t *rx, acars_lane_t *lane, uint8_t byte)
{
	if (lane->suffix) {
		lane->crc = bcs_byte(lane->crc, byte);
		// The BCS covers the block through ETX or ETB. The trailing DEL is outside it.
		if (++lane->bcs_bytes == 2u) {
			if (lane->crc != 0)
				rx->stats.crc_errors++;
			else
				deliver(rx, lane);
			lane->frame = false;
		}
		return;
	}
	if (!__builtin_parity((unsigned)byte)) {
		rx->stats.parity_errors++;
		lane->frame = false;
		return;
	}
	uint8_t ch = byte & 0x7Fu;
	bool end = ch == ACARS_ETX || ch == ACARS_ETB;
	if (lane->length == sizeof lane->data ||
	    (lane->length == ACARS_HEADER_SIZE && ch != ACARS_STX && !end)) {
		rx->stats.format_errors++;
		lane->frame = false;
		return;
	}
	lane->data[lane->length++] = byte;
	lane->crc = bcs_byte(lane->crc, byte);
	lane->suffix = lane->length > ACARS_HEADER_SIZE && end;
}

static void symbol(acars_rx_t *rx, acars_lane_t *lane, bool bit)
{
	lane->sync = (lane->sync >> 1) | ((uint32_t)bit << 23);
	if (!lane->frame) {
		if (lane->sync == ACARS_SYNC || lane->sync == (ACARS_SYNC ^ 0xFFFFFFu)) {
			rx->stats.syncs++;
			lane->inverted = lane->sync != ACARS_SYNC;
			lane->frame = true;
			lane->suffix = false;
			lane->bits = lane->byte = lane->bcs_bytes = 0;
			lane->crc = lane->length = 0;
		}
		return;
	}
	bool one = bit ^ lane->inverted;
	lane->byte = (uint8_t)((lane->byte >> 1) | ((uint8_t)one << 7));
	if (++lane->bits == 8u) {
		lane->bits = 0;
		character(rx, lane, lane->byte);
	}
}

static void tone_bit(acars_rx_t *rx, acars_lane_t *lane, bool same)
{
	lane->decoded_bit ^= !same;
	symbol(rx, lane, lane->decoded_bit);
}

// At 19.2 kHz the 1800 Hz midpoint advances 3/32 of a cycle per sample.
// Integrate the complex baseband over one bit so its phase is measured
// near the center of the window, where the tone discriminator also looks.
static void phase_sample(acars_timing_t *t, unsigned pos, int16_t x)
{
	static const int8_t sine[] = {
		0, 25, 49, 71, 90, 106, 117, 125, 127, 125, 117, 106, 90, 71, 49, 25,
		0, -25, -49, -71, -90, -106, -117, -125, -127, -125, -117, -106, -90, -71, -49, -25,
	};
	int32_t i = x * sine[(t->osc + 8u) & 31u], q = -x * sine[t->osc];
	t->sum_i += i - t->i[pos];
	t->sum_q += q - t->q[pos];
	t->i[pos] = i;
	t->q[pos] = q;
	t->osc = (uint8_t)((t->osc + 3u) & 31u);
}

static void phase_bit(acars_rx_t *rx)
{
	acars_timing_t *t = &rx->timing;
	int32_t i = t->sum_i / 1024, q = t->sum_q / 1024;
	// After mixing, either tone moves by a quarter turn per bit. Remove the
	// advancing quarter turn to compare each edge with one reference axis.
	switch (t->quarter++ & 3u) {
	case 1: { int32_t old = i; i = q; q = -old; break; }
	case 2: i = -i; q = -q; break;
	case 3: { int32_t old = i; i = -q; q = old; break; }
	default: break;
	}
	bool bit = i * t->ref_i + q * t->ref_q < 0;
	if (bit) {
		i = -i;
		q = -q;
	}
	t->ref_i += (i - t->ref_i) / 4;
	t->ref_q += (q - t->ref_q) / 4;
	symbol(rx, &rx->coherent, bit);
}

// Clock units are 1/256 sample. A tone change marks a symbol boundary;
// move the clock quickly on the first changes after the steady preamble,
// then use smaller corrections so isolated noisy decisions have less effect.
static void timed_sample(acars_rx_t *rx, bool same)
{
	acars_timing_t *t = &rx->timing;
	if (t->have_tone && same != t->tone) {
		if (t->quiet >= 96u)
			t->fast = 6;
		t->quiet = 0;
		int error = t->clock >= 1024 ? t->clock - 2048 : t->clock;
		t->clock -= error / (t->fast ? 2 : 8);
		if (t->fast)
			t->fast--;
	} else if (t->quiet < UINT8_MAX) {
		t->quiet++;
	}
	t->have_tone = true;
	t->tone = same;
	int before = t->clock;
	t->clock += 256;
	if (before < 1024 && t->clock >= 1024 &&
	    (rx->demod == ACARS_ALL || rx->demod == ACARS_TIMED))
		tone_bit(rx, &rx->timed, same);
	if (t->clock >= 2048) {
		t->clock -= 2048;
		if (rx->demod == ACARS_ALL || rx->demod == ACARS_PHASE)
			phase_bit(rx);
	}
}

// Check eight phases per bit. Take every other sample for the tone decision:
// a + c = 2*cos(w)*b for a sinusoid at 9.6 kHz.
static void symbol_sample(acars_rx_t *rx, int32_t audio)
{
	rx->audio[rx->sample_pos] = (int16_t)(audio / 16);
	if (rx->demod == ACARS_ALL || rx->demod == ACARS_PHASE)
		phase_sample(&rx->timing, rx->sample_pos, rx->audio[rx->sample_pos]);
	rx->sample_pos = (uint8_t)((rx->sample_pos + 1u) & 7u);
	if (rx->sample_count < 7u && ++rx->sample_count < 7u)
		return;
	unsigned p = (rx->sample_pos + 1u) & 7u;
	int a = rx->audio[p];
	int b = rx->audio[(p + 2u) & 7u];
	int c = rx->audio[(p + 4u) & 7u];
	int d = rx->audio[(p + 6u) & 7u];
	int x = a + c, y = b + d;	// 2400 Hz: 2*cos(pi/2) = 0
	int u = x - 181 * b / 128, v = y - 181 * c / 128;	// 1200 Hz: 2*cos(pi/4)
	bool same = x * x + y * y < u * u + v * v;
	if (rx->demod == ACARS_ALL || rx->demod == ACARS_FIXED)
		tone_bit(rx, &rx->lane[p], same);
	if (rx->demod != ACARS_FIXED)
		timed_sample(rx, same);
}

// 8 kHz to 19.2 kHz. Each row is an eight-tap Hann-windowed sinc at delay 3 + phase/12,
// normalized to unity DC gain in Q14. Linear interpolation attenuates the 2400 Hz tone disproportionately.
static const int16_t interp[12][8] = {
	{ 0, 0, 0, 16384, 0, 0, 0, 0 },
	{ -54, 303, -1033, 16175, 1289, -375, 79, 0 },
	{ -85, 523, -1796, 15565, 2803, -803, 180, -3 },
	{ -95, 659, -2291, 14584, 4495, -1257, 298, -9 },
	{ -91, 716, -2535, 13289, 6306, -1702, 422, -21 },
	{ -76, 705, -2557, 11736, 8167, -2096, 542, -37 },
	{ -57, 642, -2396, 10003, 10003, -2396, 642, -57 },
	{ -37, 542, -2096, 8167, 11736, -2557, 705, -76 },
	{ -21, 422, -1702, 6308, 13287, -2535, 716, -91 },
	{ -9, 298, -1257, 4493, 14586, -2291, 659, -95 },
	{ -3, 180, -803, 2803, 15565, -1796, 523, -85 },
	{ 0, 79, -375, 1288, 16176, -1033, 303, -54 },
};

void acars_rx_reset(acars_rx_t *rx)
{
	memset(rx->lane, 0, sizeof rx->lane);
	rx->timed = (acars_lane_t){0};
	rx->coherent = (acars_lane_t){0};
	rx->timing = (acars_timing_t){0};
	rx->phase = rx->sample_pos = rx->sample_count = 0;
	rx->history_pos = rx->history_count = 0;
	rx->dc = 0;
	rx->stats = (acars_stats_t){0};
	rx->last_at = 0u - ACARS_DUP_SAMPLES;
}

void acars_rx_samples(acars_rx_t *rx, const int16_t *samples, size_t count)
{
	while (count--) {
		int16_t next = *samples++;
		rx->stats.samples++;
		unsigned magnitude = next < 0 ? (unsigned)-(int32_t)next : (unsigned)next;
		if (magnitude > rx->stats.pcm_peak)
			rx->stats.pcm_peak = (uint16_t)magnitude;
		// AM taps can carry a baseline offset. Remove it below the tone band.
		rx->dc += ((int32_t)next * 256 - rx->dc) / 32;
		rx->history[rx->history_pos] = (int32_t)next - rx->dc / 256;
		rx->history_pos = (rx->history_pos + 1u) & 7u;
		if (rx->history_count < 8u && ++rx->history_count < 8u)
			continue;
		while (rx->phase < 12u) {
			int32_t audio = 0;
			for (unsigned i = 0; i < 8; i++)
				audio += rx->history[(rx->history_pos + i) & 7u] * interp[rx->phase][i];
			symbol_sample(rx, audio / 16384);
			rx->phase += 5u;
		}
		rx->phase -= 12u;
	}
}

bool acars_message(const acars_rx_t *rx, uint16_t index, bool by_id, acars_message_t *out)
{
	for (unsigned i = 0; i < rx->count; i++) {
		const acars_message_t *m = &rx->inbox[(rx->next + ACARS_INBOX_SIZE - 1u - i) % ACARS_INBOX_SIZE];
		if (index == (by_id ? m->id : i)) {
			*out = *m;
			return true;
		}
	}
	return false;
}

void acars_ack(acars_rx_t *rx, uint16_t id)
{
	for (unsigned i = 0; i < ACARS_INBOX_SIZE; i++) {
		acars_message_t *m = &rx->inbox[i];
		if (m->unread && (!id || m->id == id)) {
			m->unread = false;
			rx->unread--;
		}
	}
}

void acars_clear(acars_rx_t *rx)
{
	memset(rx->inbox, 0, sizeof rx->inbox);
	rx->count = rx->unread = rx->next = 0;
}
