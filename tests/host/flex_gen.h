// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// Builds synthetic FLEX 1600 frames for the host tests.
#ifndef FLEX_GEN_H
#define FLEX_GEN_H
#include "pocsag/flex.h"
#include <string.h>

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

#endif
