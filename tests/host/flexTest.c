// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// Synthetic FLEX 1600 frames only; no off-air traffic.
#include "../../core/pocsag/flex.h"
#include "../../core/pocsag/pager.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static pocsag_page_t got;
static unsigned pages;
static void ready(void *ctx, const pocsag_page_t *p) { (void)ctx; got = *p; ++pages; }

// Information bits (bit 0 sent first) to a codeword whose bit 31 is sent first.
static uint32_t codeword(uint32_t value)
{
	uint32_t w = 0;
	for (unsigned i = 0; i < 21; ++i)
		w |= ((value >> i) & 1u) << (31 - i);
	uint32_t r = w >> 1;
	for (int i = 30; i >= 10; --i)
		if (r & (1u << i))
			r ^= 0x769u << (i - 10);
	w |= (r & 0x3FFu) << 1;
	return w | (__builtin_popcount(w) & 1u);
}

static uint32_t nibbled(uint32_t v)
{
	unsigned sum = 0;
	for (unsigned s = 4; s < 24; s += 4)
		sum += (v >> s) & 15u;
	return (v & ~15u) | ((15u - sum) & 15u);
}

static void message(uint32_t *v, unsigned vec, unsigned addr, unsigned start,
                    uint32_t capcode, const char *text, bool first, bool more, unsigned fragment)
{
	unsigned len = strlen(text), skip = first ? 1 : 0, chars = skip + len;
	unsigned words = 1 + (chars + 2) / 3, c = 0;
	v[addr] = capcode + 32768;
	v[vec] = nibbled((5u << 4) | (start << 7) | (words << 14));
	v[start] = ((uint32_t)more << 10) | (fragment << 11);
	for (unsigned i = 1; i < words; ++i) {
		uint32_t w = 0;
		for (unsigned k = 0; k < 3; ++k, ++c) {
			uint32_t ch = c < skip ? 0x55 : c - skip < len ? (uint8_t)text[c - skip] : 3;
			w |= ch << (7 * k);
		}
		v[start + i] = w;
	}
	uint32_t sum = 0;
	for (unsigned i = 0; i < words; ++i)
		sum += (v[start + i] & 255) + ((v[start + i] >> 8) & 255) + ((v[start + i] >> 16) & 31);
	v[start] |= ~sum & 1023u;
}

typedef void (*bit_fn)(void *ctx, bool bit);
static void send(const uint32_t *v, bool invert, unsigned errors, bit_fn out, void *ctx)
{
	uint32_t w[FLEX_WORDS];
	for (unsigned i = 0; i < FLEX_WORDS; ++i) {
		w[i] = codeword(v[i]);
		for (unsigned e = 0; e < errors; ++e)
			w[i] ^= 1u << ((i + 11 * e) % 32);
	}
	for (unsigned i = 0; i < 64; ++i)
		out(ctx, (i & 1) ^ invert);
	for (int i = 27; i >= 0; --i)
		out(ctx, ((0x5939555u >> i) & 1) ^ invert);
	for (unsigned i = 0; i < 108; ++i)
		out(ctx, (i & 1) ^ invert);
	for (unsigned n = 0; n < FLEX_WORDS * 32; ++n)
		out(ctx, ((w[(n / 256) * 8 + n % 8] >> (31 - (n % 256) / 8)) & 1) ^ invert);
}

static void to_bit(void *ctx, bool bit) { flex_bit(ctx, bit); }

static uint32_t at, noise = 1;
static void to_samples(void *ctx, bool bit)
{
	flex_t *f = ctx;
	// 16 kHz audio at 1600 bit/s, with a DC offset and bounded noise.
	for (at += 16000; at >= 1600; at -= 1600) {
		noise = noise * 1103515245u + 12345u;
		flex_sample(f, (int16_t)((bit ? 3000 : -3000) + 700 + (int)(noise >> 20) - 2048));
	}
}

// A receive tap that replays samples through the pager, as Pager RX does.
static int16_t tape[16000];
static unsigned tape_len, tape_at;
static void to_tape(void *ctx, bool bit)
{
	(void)ctx;
	for (unsigned i = 0; i < 5; ++i)	// 8 kHz tap, 5 samples a bit
		tape[tape_len++] = bit ? 3000 : -3000;
}
static bool tap_start(void) { return true; }
static void tap_stop(void) {}
static uint16_t tap_read(int16_t *buf, uint16_t max)
{
	uint16_t n = 0;
	while (n < max && tape_at < tape_len)
		buf[n++] = tape[tape_at++];
	return n;
}

static void fill(uint32_t *v)
{
	for (unsigned i = 0; i < FLEX_WORDS; ++i)
		v[i] = i & 1 ? 0x1FFFFF : 0;
}

int main(void)
{
	static flex_t f;
	uint32_t v[FLEX_WORDS];
	assert(!flex_init(&f, 4000, ready, 0));
	for (unsigned invert = 0; invert < 2; ++invert)
		for (unsigned errors = 0; errors < 3; ++errors) {
			assert(flex_init(&f, 16000, ready, 0));
			pages = 0;
			fill(v);
			v[0] = nibbled(3u << 10); // two addresses at 1, vectors at 3
			message(v, 3, 1, 5, 1234567, "SYNTHETIC TEST 1", true, false, 3);
			message(v, 4, 2, 20, 7654, "SECOND", true, false, 3);
			send(v, invert, errors, to_bit, &f);
			assert(pages == 2 && got.ric == 7654 && !strcmp(got.text, "SECOND"));
			assert(f.stats.inverted == invert);
		}

	// Three errors in every word must be detected, not miscorrected into a page.
	flex_init(&f, 16000, ready, 0);
	pages = 0;
	send(v, false, 3, to_bit, &f);
	assert(pages == 0);

	// A wrong K checksum rejects the message.
	flex_init(&f, 16000, ready, 0);
	v[5] ^= 1;
	send(v, false, 0, to_bit, &f);
	assert(pages == 1 && f.stats.rejected == 1);

	// Fragment reassembly.
	flex_init(&f, 16000, ready, 0);
	pages = 0;
	fill(v);
	v[0] = nibbled(2u << 10);
	message(v, 2, 1, 3, 100000, "FRAGMENT ONE ", true, true, 3);
	send(v, false, 0, to_bit, &f);
	assert(pages == 0);
	fill(v);
	v[0] = nibbled(2u << 10);
	message(v, 2, 1, 3, 100000, "AND TWO.", false, false, 0);
	send(v, false, 0, to_bit, &f);
	assert(pages == 1 && !strncmp(got.text, "FRAGMENT ONE AND TWO.", 21));

	// Audio samples through the slicer.
	flex_init(&f, 16000, ready, 0);
	pages = 0;
	fill(v);
	v[0] = nibbled(2u << 10);
	message(v, 2, 1, 3, 1900000, "SAMPLED PATH", true, false, 3);
	send(v, false, 0, to_samples, &f);
	for (unsigned i = 0; i < 16; ++i)
		to_samples(&f, i & 1);
	assert(pages == 1 && got.ric == 1900000 && !strcmp(got.text, "SAMPLED PATH"));
	// Speed 1600 on Pager RX selects FLEX and fills the ordinary inbox.
	static const hal_baseband_t tap = { .rx_rate_hz = 8000, .rx_channels = 1, .rx_start = tap_start,
		.rx_read = tap_read, .rx_stop = tap_stop };
	send(v, false, 0, to_tape, 0);
	for (unsigned i = 0; i < 16; ++i)
		to_tape(0, i & 1);
	assert(pager_start(&tap, 148000000, FLEX_BAUD));
	while (tape_at < tape_len)
		pager_poll();
	assert(pager_view()->status.count == 1 && pager_view()->status.stats.pages == 1);
	assert(!strcmp(pager_view()->messages[0].page.text, "SAMPLED PATH"));
	assert(pager_view()->messages[0].page.flex);	// the inbox labels it FLEX
	pager_stop();

	// The saved speed: 0 is what an older settings record reads, and FLEX needs a FLEX build.
	static const uint32_t speeds[] = { 512, 1200, 2400, FLEX_BAUD };
	for (unsigned i = 0; i < 4; ++i)
		assert(pager_speed_baud(pager_speed_code(speeds[i]), true) == speeds[i]);
	assert(pager_speed_baud(0, true) == 512 && pager_speed_baud(255, true) == 512);
	assert(pager_speed_baud(pager_speed_code(FLEX_BAUD), false) == 512);
	puts("flexTest OK");
	return 0;
}
