// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// Decode FLEX 1600 from stdin: a text stream of sliced bits ('0' and '1'), or,
// given a sample rate argument, raw signed 16-bit mono audio.
#include "../core/pocsag/flex.h"
#include <stdio.h>
#include <stdlib.h>

static void ready(void *ctx, const pocsag_page_t *p)
{
	(void)ctx;
	printf("%07u %s%s\n", (unsigned)p->ric, p->text, p->truncated ? " [truncated]" : "");
}

int main(int argc, char **argv)
{
	static flex_t f;
	uint32_t rate = argc > 1 ? (uint32_t)strtoul(argv[1], 0, 10) : 16000;
	if (!flex_init(&f, rate, ready, 0))
		return 1;
	if (argc > 1) {
		int16_t sample;
		while (fread(&sample, sizeof sample, 1, stdin) == 1)
			flex_sample(&f, sample);
	}
	for (int c; argc == 1 && (c = getchar()) != EOF;) {
		if (c == '0' || c == '1')
			flex_bit(&f, c == '1');
		else if (c == '\n')
			flex_gap(&f); // one capture slice per line
	}
	fprintf(stderr, "syncs %u frames %u corrected %u invalid %u pages %u rejected %u unsupported %u\n",
	        (unsigned)f.stats.syncs, (unsigned)f.stats.frames, (unsigned)f.stats.corrected,
	        (unsigned)f.stats.invalid, (unsigned)f.stats.pages, (unsigned)f.stats.rejected,
	        (unsigned)f.stats.unsupported);
	return 0;
}
