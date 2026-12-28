// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
#include "pager.h"
#if CONFIG_FLEX
#include "flex.h"
#endif
#include <string.h>

static pager_view_t view = { .status = { .hz = PAGER_DEFAULT_HZ, .baud = PAGER_DEFAULT_BAUD } };
static pocsag_t decoder;
#if CONFIG_FLEX
static flex_t flex;
static bool flex_mode;	// Pager RX speed 1600 selects FLEX
#endif
static const hal_baseband_t *source;
static uint16_t next_id;
static uint32_t expected_us;
static bool timed, arrived;

static void ready(void *ctx, const pocsag_page_t *page)
{
	(void)ctx;
	// Keep the newest ten receptions, even if the oldest page is still unread.
	unsigned index = view.status.count;
	if (index == PAGER_INBOX) {
		if (view.messages[0].unread) {
			--view.status.unread;
			++view.status.unread_replaced;
		}
		for (unsigned i = 0; i + 1 < view.status.count; ++i)
			view.messages[i] = view.messages[i + 1];
		index = view.status.count - 1;
	} else {
		++view.status.count;
	}
	// The screen holds a 16-bit identifier. Skip zero and any still-held ID on wrap.
	bool collision;
	do {
		if (++next_id == 0) ++next_id;
		collision = false;
		for (unsigned i = 0; i < view.status.count; ++i)
			if (view.messages[i].id == next_id) collision = true;
	} while (collision);
	view.messages[index] = (pager_message_t){ .page = *page, .id = next_id, .unread = true };
	view.status.last_id = next_id;
	++view.status.unread;
	arrived = true;
}

static bool decoder_init(uint32_t rate, uint32_t baud)
{
#if CONFIG_FLEX
	flex_mode = baud == FLEX_BAUD;
	if (flex_mode)
		return flex_init(&flex, rate, ready, NULL);
#endif
	return pocsag_init(&decoder, rate, baud, ready, NULL);
}

static void decoder_gap(void)
{
#if CONFIG_FLEX
	if (flex_mode) {
		flex_gap(&flex);
		return;
	}
#endif
	pocsag_gap(&decoder);
}

static void update_stats(void)
{
#if CONFIG_FLEX
	if (flex_mode) {
		const flex_stats_t *s = &flex.stats;
		view.status.stats = (pocsag_stats_t){ .samples = s->samples, .bits = s->bits, .syncs = s->syncs,
			.valid = s->frames * FLEX_WORDS - s->invalid, .corrected = s->corrected, .invalid = s->invalid,
			.pages = s->pages, .rejected = s->rejected, .inverted = s->inverted };
		return;
	}
#endif
	view.status.stats = decoder.stats;
}

bool pager_start(const hal_baseband_t *tap, uint32_t hz, uint32_t baud)
{
	if (view.status.active || !tap || !tap->rx_start || !tap->rx_read || !tap->rx_stop || tap->rx_channels != 1 ||
	    !decoder_init(tap->rx_rate_hz, baud) || !tap->rx_start()) {
		view.status.failed = true;
		return false;
	}
	source = tap;
	view.status.active = true;
	view.status.failed = false;
	view.status.hz = hz;
	view.status.baud = baud;
	update_stats();
	view.status.gaps = 0;
	timed = false;
	return true;
}

void pager_stop(void)
{
	if (view.status.active) {
		source->rx_stop();
		decoder_gap();
		update_stats();
		view.status.active = false;
	}
}
void pager_fail(void) { view.status.failed = true; }

#if CONFIG_PAGER_TRIGGER
void pager_allow_empty(uint32_t ric_plus_one) { decoder.empty_ric_plus_one = ric_plus_one; }

static char keywords[PAGER_KEYWORDS_MAX + 1];
static uint8_t beep_mode;

void pager_beep_set(uint8_t mode) { beep_mode = mode < PAGER_BEEP_MODES ? mode : PAGER_BEEP_ALL; }
uint8_t pager_beep_get(void) { return beep_mode; }

void pager_keywords_set(const char *list)
{
	unsigned i = 0;
	while (list && i < PAGER_KEYWORDS_MAX && list[i]) {
		keywords[i] = list[i];
		++i;
	}
	keywords[i] = 0;
}

static char upper(char c) { return c >= 'a' && c <= 'z' ? (char)(c - 'a' + 'A') : c; }

bool pager_keywords_match(const char *text)
{
	for (const char *k = keywords; *k; ) {
		while (*k == ' ' || *k == ',')
			++k;
		const char *end = k;
		while (*end && *end != ',')
			++end;
		unsigned n = (unsigned)(end - k);
		while (n && k[n - 1] == ' ')
			--n;
		for (const char *t = text; n && *t; ++t) {
			unsigned i = 0;
			while (i < n && upper(t[i]) == upper(k[i]))
				++i;
			if (i == n)
				return true;
		}
		k = end;
	}
	return false;
}
#endif

bool pager_poll(void)
{
	if (!view.status.active)
		return false;
	arrived = false;
	// Bound work per tick while draining more than one receive half if necessary.
	int16_t buf[64];
	for (unsigned chunk = 0; chunk < 8; ++chunk) {
		uint32_t start = source->rx_time_us ? source->rx_time_us() : 0;
		uint16_t n = source->rx_read(buf, sizeof buf / sizeof buf[0]);
		if (!n)
			break;
		if (source->rx_time_us) {
			int32_t delta = (int32_t)(start - expected_us);
			if (timed && (delta > 2000 || delta < -2000)) {
				++view.status.gaps;
				decoder_gap();
			}
			expected_us = start + (uint32_t)n * 1000000u / source->rx_rate_hz;
			timed = true;
		}
#if CONFIG_FLEX
		if (flex_mode) {
			for (unsigned i = 0; i < n; ++i)
				flex_sample(&flex, buf[i]);
			continue;
		}
#endif
		for (unsigned i = 0; i < n; ++i)
			pocsag_sample(&decoder, buf[i]);
	}
	update_stats();
	return arrived;
}

void pager_delete_all(void)
{
	memset(view.messages, 0, sizeof view.messages);
	view.status.count = 0;
	view.status.unread = 0;
}

void pager_ack(uint16_t id)
{
	for (unsigned i = 0; i < view.status.count; ++i)
		if ((id == 0 || view.messages[i].id == id) && view.messages[i].unread) {
			view.messages[i].unread = false;
			--view.status.unread;
		}
}
const pager_view_t *pager_view(void) { return &view; }
