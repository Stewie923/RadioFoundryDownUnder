// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
#ifndef FLEX_H
#define FLEX_H
#include "pocsag.h"

// Receive-only FLEX, 1600 bit/s two-level mode only.
#define FLEX_BAUD 1600u
#define FLEX_WORDS 88u

typedef struct {
	uint32_t samples, bits, syncs, frames, corrected, invalid, pages, rejected, unsupported;
	bool inverted;
} flex_stats_t;

typedef struct {
	flex_stats_t stats;
	pocsag_page_fn ready;
	void *ctx;
	// Single reassembly slot for a fragmented message.
	pocsag_page_t page;
	uint32_t pending_address;
	uint8_t pending_number, pending_next, pending_age;
	bool pending;
	// Framing.
	uint32_t shift, words[FLEX_WORDS];
	uint16_t count;
	uint8_t state;
	// Sample slicer.
	uint32_t rate, phase;
	int32_t low, high;
	bool level, sampled;
} flex_t;

bool flex_init(flex_t *f, uint32_t rate, pocsag_page_fn ready, void *ctx);
void flex_bit(flex_t *f, bool bit);
void flex_sample(flex_t *f, int16_t sample);
void flex_gap(flex_t *f);
#endif
