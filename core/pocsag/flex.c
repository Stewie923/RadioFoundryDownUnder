// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
//
// FLEX 1600 receive. The address ranges, vector types and message header fields
// follow TI application report SPRA193. The sync run, data offset, word layout,
// checksums and bit order were derived from off-air captures.
#include "flex.h"
#include <string.h>

// The part of the sync section matched here, and the distance to the first data bit.
#define SYNC_RUN 0x5939555u
#define SYNC_MASK 0xFFFFFFFu
#define SYNC_SKIP 108u
#define SHORT_FIRST 0x008001u
#define SHORT_LAST 0x1E0000u
#define GROUP_FIRST 0x1F7800u
#define GROUP_LAST 0x1F780Fu
#define CAPCODE_OFFSET 32768u
#define VECTOR_ALPHA 5u
#define PENDING_FRAMES 32u

enum { SEARCH, SKIP, DATA };

bool flex_init(flex_t *f, uint32_t rate, pocsag_page_fn ready, void *ctx)
{
	memset(f, 0, sizeof(*f));
	if (rate < FLEX_BAUD * 4 || rate > 192000)
		return false;
	f->rate = rate;
	f->ready = ready;
	f->ctx = ctx;
	return true;
}

void flex_gap(flex_t *f)
{
	f->state = SEARCH;
	f->shift = 0;
	f->sampled = false;
}

// 21 information bits, first received bit least significant; negative if uncorrectable.
static int32_t word_value(flex_t *f, unsigned index)
{
	uint32_t word = f->words[index];
	int errors = pocsag_correct(&word);
	if (errors < 0) {
		++f->stats.invalid;
		return -1;
	}
	if (errors)
		++f->stats.corrected;
	uint32_t value = 0;
	for (unsigned i = 0; i < 21; ++i)
		value |= ((word >> (31 - i)) & 1u) << i;
	return (int32_t)value;
}

// Block and vector words carry a 4-bit checksum: the nibbles sum to 0xF.
static bool nibbles_ok(uint32_t v)
{
	unsigned sum = 0;
	for (unsigned s = 0; s < 24; s += 4)
		sum += (v >> s) & 15u;
	return (sum & 15u) == 15u;
}

static void append(pocsag_page_t *p, uint8_t c)
{
	if (c == 0x03 || c == 0x00)
		return;
	size_t n = strlen(p->text);
	if (n == POCSAG_TEXT_MAX) {
		p->truncated = true;
		return;
	}
	p->text[n] = (c >= 32 && c < 127) ? (char)c : ' ';
	p->text[n + 1] = '\0';
}

static void alpha(flex_t *f, uint32_t address, unsigned start, unsigned length)
{
	if (length < 2 || start + length > FLEX_WORDS) {
		++f->stats.rejected;
		return;
	}
	int32_t header = word_value(f, start);
	if (header < 0) {
		++f->stats.rejected;
		return;
	}
	bool more = (header >> 10) & 1;
	uint8_t fragment = (header >> 11) & 3, number = (header >> 13) & 63;
	bool first = fragment == 3;
	if (!first && !(f->pending && f->pending_address == address &&
	                f->pending_number == number && f->pending_next == fragment)) {
		++f->stats.rejected;
		return;
	}
	// K is the complemented sum of the message words, taken as 8+8+5 bit groups,
	// with the K field itself cleared.
	uint32_t sum = 0;
	pocsag_page_t page = first ? (pocsag_page_t){ .ric = address - CAPCODE_OFFSET, .flex = true } : f->page;
	for (unsigned i = 0; i < length; ++i) {
		int32_t v = i ? word_value(f, start + i) : (int32_t)(header & ~1023);
		if (v < 0) {
			++f->stats.rejected;
			return;
		}
		sum += (v & 255) + ((v >> 8) & 255) + ((v >> 16) & 31);
		if (!i)
			continue;
		// The first character slot of an initial fragment holds the signature.
		for (unsigned c = (first && i == 1) ? 1 : 0; c < 3; ++c)
			append(&page, (v >> (7 * c)) & 127);
	}
	if ((~sum & 1023u) != ((uint32_t)header & 1023u)) {
		++f->stats.rejected;
		return;
	}
	if (more) {
		f->page = page;
		f->pending = true;
		f->pending_age = 0;
		f->pending_address = address;
		f->pending_number = number;
		f->pending_next = first ? 0 : (fragment + 1) % 3;
		return;
	}
	if (!first)
		f->pending = false;
	if (!page.text[0])
		return;
	++f->stats.pages;
	if (f->ready)
		f->ready(f->ctx, &page);
}

static void frame(flex_t *f)
{
	++f->stats.frames;
	if (f->pending && ++f->pending_age > PENDING_FRAMES)
		f->pending = false;
	int32_t biw = word_value(f, 0);
	if (biw < 0 || !nibbles_ok((uint32_t)biw))
		return;
	unsigned first = 1 + ((biw >> 8) & 3), vectors = (biw >> 10) & 63;
	if (vectors < first)
		return;
	for (unsigned i = first; i < vectors; ++i) {
		unsigned at = vectors + (i - first);
		int32_t address = word_value(f, i);
		if (address < 0 || at >= FLEX_WORDS)
			continue;
		bool plain = (uint32_t)address >= SHORT_FIRST && (uint32_t)address <= SHORT_LAST;
		bool group = (uint32_t)address >= GROUP_FIRST && (uint32_t)address <= GROUP_LAST;
		if (!plain && !group) {
			// Long addresses take two address and two vector words.
			++f->stats.unsupported;
			++i;
			continue;
		}
		int32_t vector = word_value(f, at);
		if (vector < 0 || !nibbles_ok((uint32_t)vector)) {
			++f->stats.rejected;
			continue;
		}
		if (((vector >> 4) & 7) != VECTOR_ALPHA) {
			++f->stats.unsupported;
			continue;
		}
		alpha(f, (uint32_t)address, (vector >> 7) & 127, (vector >> 14) & 127);
	}
}

void flex_bit(flex_t *f, bool bit)
{
	++f->stats.bits;
	if (f->state == SEARCH) {
		f->shift = (f->shift << 1) | bit;
		unsigned distance = __builtin_popcount((f->shift ^ SYNC_RUN) & SYNC_MASK);
		if (distance <= 2 || distance >= 26) {
			f->stats.inverted = distance >= 26;
			++f->stats.syncs;
			f->state = SKIP;
			f->count = 0;
		}
		return;
	}
	if (f->state == SKIP) {
		if (++f->count == SYNC_SKIP) {
			f->state = DATA;
			f->count = 0;
			memset(f->words, 0, sizeof f->words);
		}
		return;
	}
	// Blocks of eight words, sent one bit column at a time.
	unsigned n = f->count++;
	f->words[(n / 256) * 8 + n % 8] |= (uint32_t)(bit ^ f->stats.inverted) << (31 - (n % 256) / 8);
	if (f->count == FLEX_WORDS * 32) {
		frame(f);
		f->state = SEARCH;
		f->shift = 0;
	}
}

void flex_sample(flex_t *f, int16_t sample)
{
	++f->stats.samples;
	if (!f->rate)
		return;
	if (!f->sampled) {
		f->low = f->high = sample;
		f->phase = 0;
		f->level = false;
		f->sampled = true;
	}
	int32_t decay = (f->high - f->low) / 4096 + 1;
	if (sample < f->low)
		f->low = sample;
	else if (sample - f->low > decay)
		f->low += decay;
	if (sample > f->high)
		f->high = sample;
	else if (f->high - sample > decay)
		f->high -= decay;
	bool level = sample > (f->low + f->high) / 2;
	uint32_t previous = f->phase;
	f->phase += FLEX_BAUD;
	if (level != f->level) {
		f->level = level;
		// Pull the bit clock a quarter of the way toward the transition; the
		// half-rate point of the phase accumulator is the sampling instant.
		int32_t error = (int32_t)previous + (int32_t)FLEX_BAUD / 2;
		if (error >= (int32_t)f->rate)
			error -= (int32_t)f->rate;
		if (error > (int32_t)f->rate / 2)
			error -= (int32_t)f->rate;
		int32_t next = (int32_t)f->phase - error / 4;
		f->phase = next < 0 ? (uint32_t)(next + (int32_t)f->rate) : (uint32_t)next;
	}
	if (previous < f->rate / 2 && f->phase >= f->rate / 2)
		flex_bit(f, level);
	if (f->phase >= f->rate)
		f->phase -= f->rate;
}
