// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
#ifndef RFOUNDRY_ACARS_H
#define RFOUNDRY_ACARS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define ACARS_DEFAULT_HZ 131550000u
#define ACARS_AUDIO_HZ 8000u
#define ACARS_TEXT_MAX 220
#define ACARS_INBOX_SIZE 6
#define ACARS_HEADER_SIZE 12

typedef struct {
	uint16_t id;
	bool unread;
	char address[8];
	char label[3];
	char text[ACARS_TEXT_MAX + 1];
} acars_message_t;

typedef struct {
	uint32_t sync;
	uint16_t length, crc;
	uint8_t byte, bits;
	bool frame, suffix, decoded_bit, inverted;
	uint8_t bcs_bytes;
	uint8_t data[ACARS_HEADER_SIZE + 1 + ACARS_TEXT_MAX + 1];
} acars_lane_t;

typedef struct {
	uint32_t samples, pcm_drops, syncs, parity_errors, crc_errors, format_errors, decoded;
	uint16_t pcm_peak;
} acars_stats_t;

typedef enum {
	ACARS_ALL, ACARS_FIXED, ACARS_TIMED, ACARS_PHASE,
} acars_demod_t;

typedef struct {
	int32_t i[8], q[8], sum_i, sum_q, ref_i, ref_q;
	int16_t clock;
	uint8_t osc, quarter, quiet, fast;
	bool tone, have_tone;
} acars_timing_t;

typedef struct {
	acars_lane_t lane[8], timed, coherent;
	acars_timing_t timing;
	acars_demod_t demod;
	acars_message_t inbox[ACARS_INBOX_SIZE];
	acars_stats_t stats;
	uint32_t last_at;
	uint16_t next_id, last_crc;
	uint8_t count, unread, next, phase, sample_pos, sample_count;
	int16_t audio[8];
	int32_t dc, history[8];
	uint8_t history_pos, history_count;
} acars_rx_t;

// Reset symbol timing and framing after tuning, keeping previously decoded messages.
void acars_rx_reset(acars_rx_t *rx);
// Ungated 8 kHz, mono AM audio. Accepts any block size.
void acars_rx_samples(acars_rx_t *rx, const int16_t *samples, size_t count);
bool acars_message(const acars_rx_t *rx, uint16_t index, bool by_id, acars_message_t *out);

void acars_ack(acars_rx_t *rx, uint16_t id);
void acars_clear(acars_rx_t *rx);
#endif
