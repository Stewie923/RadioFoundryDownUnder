<!-- SPDX-License-Identifier: MIT -->
<!-- Copyright (c) 2026 The RadioFoundry Authors -->
# POCSAG receive

## Decoder

The hardware-independent decoder in `core/pocsag/` is receive-only and is built with `CONFIG_POCSAG=y`. Source: ITU-R
[M.584-2](https://www.itu.int/rec/R-REC-M.584/en), Annex 1. No other firmware source is used.

- 512, 1200 or 2400 bits/s; signed discriminator samples (at least three samples per bit).
- A two-level slicer and transition-timed sampling recover bits. Sync is searched in either polarity, even without a
  complete preamble. Batch sync must recur at the expected boundary. A lost sync or sample discontinuity drops the
  incomplete message and returns to sync search.
- A batch consists of a sync word (`0x7CD215D8`) and 16 codewords. The address's 18 bits and its frame number (word
  index divided by two) give the 21-bit RIC. The idle word is `0x7A89C197`.
- Correct up to two bit errors in the extended BCH(31,21) codeword (generator `0x769`, even overall parity). Count
  an uncorrectable word separately; discard any message it damages rather than presenting partial text as valid.
  A RIC address with two repaired bits is also rejected as a conservative false-page check. Payload words still
  allow two-bit correction.
- Interpret all four function values as 7-bit alpha, keeping the original function for diagnostics. Characters are
  assembled least-significant bit first across 20-bit message payloads, including across batch boundaries. NUL,
  ETX or EOT stops text assembly. Tab, CR and LF display as spaces; other control characters invalidate the page.
  Address-only and whitespace-only pages are rejected in this alpha-only implementation. The next address or idle word
  completes the page. Up to 160 characters are kept; longer pages are flagged as truncated.
- Deliver a completed page once by callback. Identical text in separately received pages produces separate callbacks.
  No RIC filter is performed; alias lookup is a UI operation, outside the decoder.

The decoder reports input samples, recovered bits, syncs, valid words (including corrected words), corrected words,
invalid words, completed pages, rejected pages, lost locks, current lock and polarity. Rejected pages include
malformed text, low-confidence addresses and incomplete addressed pages lost to a gap or sync loss. Input counters alone do not establish reception.
Exact sync matching and the simple slicer are initial choices to validate against known transmissions, not guarantees
of performance under weak signal, frequency error, filtering or sample loss.

## Receive path validation

A board with `board.baseband` can expose discriminator samples through the existing debug link's air tap
([debuglink.md](debuglink.md#328-air)). No new RF register configuration is required to test the decoder against
that tap. The host tool `tools/pocsag_decode.c` uses the same decoder as the firmware, not a second parser.

## Radio service

The experimental service owns the receiver exclusively while enabled. It requires `board.baseband` with one receive
channel. It suspends normal channel operation, inhibits keying in the radio core, and takes the receiver tap. A
bounded read every radio tick processes samples and uses the tap clock to identify gaps where available. The modem
and previous channel are restored on explicit stop after the local alert's PCM has drained. No paging transmit path exists.

Custom Tools > Pager RX (OK, 8, 1) provides a start/stop row, receive frequency (default 148.5875 MHz), and baud (default 512). The numeric
frequency editor reuses the VFO frequency parser. The frequency and speed are saved in the settings record
(`pager_hz`, `pager_speed`, [settings store](settings-store.md)). The pager plays the existing local rising three-note message chime at the configured tone volume.
The screen shows sync/lock state, sample and bit counts, valid, corrected and invalid words, rejected pages, gaps, losses and unread pages replaced by newer arrivals. Hardware sync is unavailable for the generic sample tap. Leaving the Pager screen does not stop reception.
With `CONFIG_PAGER_TRIGGER=y`, Pager RX can match a 21-bit capcode on a complete, valid page. The configured
capcode can also trigger on an address-only page. The menu retains leading zeros while matching its numeric value. Pager RX stores the page before handing the receiver to the saved
P25 trunked channel. The follower uses the channel's system and group filter with uplink disabled and skips encrypted
traffic. The radio retains a copy of the page for display even if the inbox is cleared. Only **Resume paging** closes
the follower and restarts the pager at its previous receive frequency and baud. The capcode and target channel are stored in radio settings. Arming is session-only.

The status strip identifies the active pager; Home replaces the suspended channel or VFO with the actual receive
frequency and baud. The radio remains receive-only until the user switches Receive only off.

Ten message slots hold up to 160 characters each. Once full, each new page replaces the oldest stored page, even
if unread. The unread count is adjusted and the diagnostic counts unread pages replaced. Each message has
an independent reception identifier, so polling a held message cannot repeat the alert or insert another record.
Pages appear in the shared Messages screen, before the DMR/APRS rows, and as a newest-first inbox on Home.
A newly stored reception wakes the display without interrupting the current screen. Home shows the RIC, text preview, unread marker and counts. Large portrait displays show a frequency header,
two-line previews with the alias beside the RIC, and a fixed Menu, Read all and Delete all action bar. Smaller
displays retain the compact list with Acknowledge all and Delete all rows. Up/Down or the navigation encoder selects a row; OK opens
the selected page or performs the selected action. OK in the message view acknowledges that page and returns to the
previous screen; Back leaves it unread. Acknowledge all clears the unread flags without deleting stored pages. Delete all asks for confirmation (default No), then clears all stored pages without stopping reception or changing the aliases.
Reception continues while navigating or acknowledging. No reply or call action is provided for a paging message. All messages are RAM-only. Known RICs display the agency/alias in the list (with the RIC on large displays); the full view also shows the numeric RIC. Unknown RICs display the numeric RIC. Numeric RICs use seven decimal digits, including leading zeros.

The decoder and radio ownership have host coverage; the integrated receiver, alert isolation and resource budget
still need a physical-radio test.

## FLEX 1600

With `CONFIG_FLEX=y`, Pager RX has a fourth speed, `1600 FLEX`, that decodes 1600 bit/s two-level FLEX
(`core/pocsag/flex.c`). It is receive only. Messages share the POCSAG inbox, capcode aliases and trigger.

The layout was derived from captured frames and public descriptions, without reference to another decoder:

| Item | Layout |
|---|---|
| Code | BCH(31,21) as POCSAG, even parity last; 11 blocks of 8 words, sent one bit column at a time |
| Data start | 136 bits after the start of the 28-bit sync run; either polarity |
| Block information word | bits 0-3 checksum, bits 8-9 extra information words, bits 10-15 vector field start |
| Short address | capcode + 32768; vectors follow in address order |
| Vector | bits 0-3 checksum, 4-6 type (101 alphanumeric), 7-13 first message word, 14-20 length in words |
| Alphanumeric header | bits 0-9 message checksum, 10 continued, 11-12 fragment (3 = first), 13-18 message number |
| Text | 7-bit characters, three to a word, ETX fill; the first of a message's first fragment is a signature |

Not implemented: long addresses, numeric and other vector types, group address assignment, and the 3200 and
6400 bit/s modes. Fragment reassembly is covered by synthetic tests only. Text is limited to 160 characters.

`tests/host/flexTest` covers the decoder with synthetic frames.

## Alias storage

Boards that reserve a pager alias flash region support 2,000 RIC-only entries. Two 72 KiB banks hold independently
committed lists. Each begins with a 16-byte header: ASCII PGA2, generation u32 (nonzero), count u16 (0–2000),
record size u16 (35), and CRC-32 over the first 12 header bytes followed by all records. All integers are
little endian. Each fixed-size record has a RIC u24 (0–0x1FFFFF), agency length u8, alias length u8, then
1–30 printable ASCII bytes and zero padding to 35 bytes. RICs are strictly increasing. The highest valid
generation wins. A bank with PGW2 magic is incomplete. The UI validates each bank on first use and after an alias upload, then binary-searches records directly in flash, caching up to ten displayed aliases.

The fast codeplug INFO extension reports the two-bank region's image-relative address and bank size.
It is outside the ordinary codeplug image, accessible only through the fast link; direct writes are journaled
and refused when the reserved native header is not erased. An importer refuses unrecognized nonblank bank
data, writes the inactive bank with PGW2, verifies all its blocks, then commits PGA2 last. An interrupted
upload leaves the previous valid bank intact. A committed empty list clears the database.

Without a valid committed bank, or on boards without a bank reservation, RICs display without aliases.

The CLI `tools/pager_aliases.py` and the Codeplug Editor import and export CSV (RIC, Agency, Alias).
The editor's Capcodes tab also lets users add, edit, and delete alias records before writing a bank. A bank upload replaces the entire list; a header-only CSV clears it. Stop paging before programming.
The decoder receives all RICs regardless of the list. Ordinary codeplug writes do not replace the dedicated
alias banks; export aliases separately.

## Pager Trigger

A page matches when its capcode is the configured one, or its text holds one of the configured keywords
(`pager_keywords`: up to 31 characters, comma separated, matched as substrings without regard to ASCII case).
Either condition is optional. It applies to POCSAG and FLEX pages. Address-only pages can match by capcode in POCSAG
only.

`pager_beep` chooses the pages that sound the message tone: every page (0, the default), matches only (1, armed or
not) or none (2). A match that switches channel also sounds.

After a matching page finishes, the pager releases the receiver and listens on the configured saved channel.
The channel must use a mode supported by the radio. The radio keeps the completed page visible and inhibits
transmission throughout the handoff. Trunked targets follow calls without registration or affiliation.
Resume paging restores the pager’s frequency and baud rate. If the target fails to start, paging continues.

## Host verification

`make -C tests/host pocsagTest` builds the decoder tests; `tests/host/pocsagTest` runs them. The standard host suite
also runs them. The tests synthesize pages, generate BCH codewords, inject errors, and exercise all three rates,
both polarities, every frame, every function value, batch crossings, repeated receptions and lock recovery.
`radioCoreTestPager` tests receiver ownership, PTT refusal and restoration. `radioCoreTestDiscovery` also
exercises the trigger using matching and nonmatching pages, an address-only page, FM and DMR reception, clear P25 playback, and manual
resume. `uiFlowTestCustomTools` exercises trigger setup and the paused-page screen.

To decode a contiguous 8 kHz signed PCM file from the debug link offline:

```
cc -std=c99 -Wall -Wextra -Werror -Icore tools/pocsag_decode.c core/pocsag/pocsag.c -o /tmp/pocsag-decode
/tmp/pocsag-decode 512 8 /tmp/pager.raw
```

The second argument is `8` for signed bytes or `16` for little-endian signed 16-bit samples. A return value of 1 means
no complete page, not necessarily a receiver fault; 2 indicates a usage or input error. The raw file format does not
preserve gaps, so use an uninterrupted capture for validation. Keep captures outside the repository. Do not commit
live messages or recordings.
