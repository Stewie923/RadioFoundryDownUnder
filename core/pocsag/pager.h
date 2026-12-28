// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
#ifndef PAGER_H
#define PAGER_H
#include "pocsag.h"
#include "hal_baseband.h"
#define PAGER_DEFAULT_HZ 148587500u
#define PAGER_DEFAULT_BAUD 512u
#define PAGER_INBOX 10
#define PAGER_KEYWORDS_MAX 31		// trigger keywords, comma separated
#define PAGER_TRIGGER_NO_RIC UINT32_MAX	// trigger on keywords alone
// Which new pages sound the message tone (settings_t.pager_beep). A match is the trigger capcode or a keyword.
enum { PAGER_BEEP_ALL, PAGER_BEEP_MATCH, PAGER_BEEP_OFF, PAGER_BEEP_MODES };

// The receive speed as settings_t.pager_speed stores it: 0 = the default, so an older record reads as 512
static inline uint8_t pager_speed_code(uint32_t baud)
{
	return baud == 1200 ? 1 : baud == 2400 ? 2 : baud == 1600 ? 3 : 0;
}
static inline uint32_t pager_speed_baud(uint8_t code, bool flex)
{
	return code == 1 ? 1200 : code == 2 ? 2400 : code == 3 && flex ? 1600 : PAGER_DEFAULT_BAUD;
}

typedef struct {
	pocsag_page_t page;
	uint16_t id;
	bool unread;
} pager_message_t;

typedef struct {
	pocsag_stats_t stats;
	uint32_t hz, baud, gaps, unread_replaced;
	uint16_t last_id;	// newest stored reception
	uint8_t count, unread;
	bool active, failed;
} pager_status_t;

typedef struct {
	pager_status_t status;
	pager_message_t messages[PAGER_INBOX];
} pager_view_t;

// Owned by the radio task. No RF transmit operation exists in this interface.
bool pager_start(const hal_baseband_t *tap, uint32_t hz, uint32_t baud);
void pager_stop(void);
void pager_fail(void);
#if CONFIG_PAGER_TRIGGER
void pager_allow_empty(uint32_t ric_plus_one); // zero keeps the ordinary text-only policy
void pager_keywords_set(const char *list);	// trigger keywords; empty or NULL for none
bool pager_keywords_match(const char *text);	// true when text holds any of them, in either case
void pager_beep_set(uint8_t mode);		// PAGER_BEEP_*
uint8_t pager_beep_get(void);
#endif
bool pager_poll(void); // true when at least one new page has arrived
void pager_delete_all(void); // clear stored pages without resetting reception
void pager_ack(uint16_t id); // 0 acknowledges all stored pages
const pager_view_t *pager_view(void);
#endif
