// SPDX-License-Identifier: MIT
// Runs the recovery image's own erase code (core/app/recovery_erase.h) against a simulated 16 MB data flash and fails
// if one byte outside the three intended ranges changes. All data here is made up.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "app/recovery_erase.h"

#define SIZE 0x1000000u
static uint8_t mem[SIZE], before[SIZE];
static unsigned erases;
static bool read_fails;
static int failed;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failed = 1; } } while (0)

void hal_delay_ms(uint32_t ms) { (void)ms; }

// Written out again here on purpose, not taken from the code under test
static bool intended(uint32_t a)
{
	return (a >= 0x700000u && a <= 0x70FFFFu) || (a >= 0x711000u && a <= 0x71AFFFu) || (a >= 0x720000u && a <= 0x81FFFFu);
}

static bool rd(uint32_t a, void *b, uint32_t n)
{
	if (read_fails || a >= SIZE || n > SIZE - a) {
		return false;
	}
	memcpy(b, mem + a, n);
	return true;
}

static bool er(uint32_t a)
{
	erases++;
	if (a % 0x1000u != 0 || a >= SIZE || !intended(a) || !intended(a + 0xFFFu)) {
		printf("FAIL erase outside the intended ranges: 0x%06X\n", (unsigned)a);
		failed = 1;
		return false;
	}
	memset(mem + a, 0xFF, 0x1000u);
	return true;
}

static hal_flash_map_t map;
static hal_flash_t flash;

static void reset(bool blank_ranges)
{
	uint32_t x = 0x12345678u;
	for (uint32_t i = 0; i < SIZE; i++) {
		x = x * 1664525u + 1013904223u;
		mem[i] = blank_ranges && intended(i) ? 0xFF : (uint8_t)((x >> 24) % 255u);	// never 0xFF
	}
	memcpy(before, mem, SIZE);
	memset(&map, 0, sizeof(map));
	map.openfw_eeprom = 0x700000u;
	map.settings_addr = 0x711000u;
	map.settings_size = 0x8000u;
	map.journal_addr = 0x719000u;
	map.openfw_flash = 0x720000u;
	memset(&flash, 0, sizeof(flash));
	flash.size = SIZE;
	flash.erase_size = 0x1000u;
	flash.read = rd;
	flash.erase = er;
	flash.map = &map;
	erases = 0;
	read_fails = false;
}

static void outside_same(void)
{
	uint32_t bad = 0;
	for (uint32_t i = 0; i < SIZE; i++) {
		bad += !intended(i) && mem[i] != before[i];
	}
	CHECK(bad == 0);
	CHECK(memcmp(mem + 0x0B1000u, before + 0x0B1000u, 0x1000u) == 0);	// factory calibration
	CHECK(memcmp(mem, before, 0x700000u) == 0);				// all factory data
	CHECK(memcmp(mem + 0xFFF000u, before + 0xFFF000u, 0x1000u) == 0);	// factory end sector
}

static void refused(void)
{
	recovery_erase(&flash);
	CHECK(erases == 0 && memcmp(mem, before, SIZE) == 0);
}

int main(void)
{
	reset(false);
	recovery_erase(&flash);
	outside_same();
	CHECK(erases == 282);
	for (uint32_t i = 0; i < SIZE; i++) {
		if (intended(i) && mem[i] != 0xFF) {
			CHECK(!"an intended byte was left");
			break;
		}
	}
	erases = 0;
	recovery_erase(&flash);		// a second start finds it blank: no more wear
	CHECK(erases == 0);
	outside_same();

	reset(true);			// already blank
	refused();
	reset(true);			// one dirty byte at each edge of each range
	static const uint32_t edge[] = { 0x700000u, 0x70FFFFu, 0x711000u, 0x71AFFFu, 0x720000u, 0x81FFFFu };
	for (unsigned i = 0; i < 6; i++) {
		mem[edge[i]] = 0;
	}
	recovery_erase(&flash);
	CHECK(erases == 6);
	outside_same();
	reset(false);			// a flash that can't be read still never erases elsewhere
	read_fails = true;
	recovery_erase(&flash);
	outside_same();

	// Any other radio or layout: nothing at all
	recovery_erase(NULL);
	reset(false); flash.map = NULL; refused();
	reset(false); flash.erase = NULL; refused();
	reset(false); flash.size = 0x800000u; refused();
	reset(false); flash.erase_size = 0x10000u; refused();
	reset(false); map.openfw_eeprom = 0; refused();
	reset(false); map.settings_addr = 0; refused();
	reset(false); map.journal_addr = 0; refused();
	reset(false); map.openfw_flash = 0x20000u; refused();

	puts(failed ? "ERASE TEST: FAILED" : "ERASE TEST: PASSED, nothing outside the three ranges changed");
	return failed;
}
