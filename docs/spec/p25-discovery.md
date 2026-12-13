<!-- SPDX-License-Identifier: MIT -->
<!-- Copyright (c) 2026 The RadioFoundry Authors -->
# P25 Site Finder

An experimental passive single sweep, enabled by `CONFIG_P25_DISCOVERY=y` (requires `CONFIG_P25_TRUNK=y` and a
board with a P25 receive provider). It uses the existing P25 framer and TSBK/AMBTC decoders, not the trunking
follower during the sweep. Selecting **Listen** in a result stops the sweep and starts the existing trunking
follower on the observed control channel with the discovered NAC, WACN, and system ID. The follower learns
channel plans from the control channel and follows clear group calls, including Phase 2 on builds and providers
that support it. The status bar shows P25T while the follower owns the receiver. It skips grants marked encrypted and mutes calls identified as encrypted by the voice decoder.
The temporary configuration is receive-only and has no transmit frequency, registration, or affiliation.

Custom Tools > P25 Site Finder accepts start and end frequencies (defaults 400 and 430 MHz), on a 6.25 kHz grid relative
to the start. The end must align with the step. The radio checks the supported receive band at each tune. Start
is refused while paging, scanning, in hotspot/bench mode, or tracking satellites. An active channel transmission
is aborted before the sweep retunes.
Starting from a digital channel releases its modem session before opening the scan receiver. An idle DMR repeater
role is suspended for the scan and restarted on exit. A trunked channel reacquires its control channel after the tool
exits. Normal registration and affiliation can resume at that point if the system is configured to transmit.
The radio task owns the RF receiver until explicit exit, including after the sweep completes. It ignores ordinary
RF requests and keeps the central transmit gate closed. Leaving the screen or selecting the scan row again restores
the selected channel after PTT is released. The sweep uses a provider adapter with no TX operation pointers and no TX fit flag.

Each stop tunes, settles for at least 50 ms, then opens the receive session for at least 200 ms. A CRC-valid
signaling block extends the dwell to four seconds. No RSSI-only threshold excludes weak carriers; a full default
sweep has 4,801 stops, at least 20 minutes plus retuning and candidate dwell. Real timing, weak signals and supported
modulation require physical validation. A frame sync alone, conventional voice, data activity, or a neighboring
site advertisement does not identify a discovered site. A valid network status and RFSS status with matching NAC
and system identity are required. Conflicting identities at one stop are rejected. Standard outbound TSBKs and
CRC-validated explicit network/RFSS status are accepted. Partial detections have a separate counter.

Results are RAM-only, retained until a new scan or restart. Up to 64 distinct NAC/WACN/system/RFSS/site identities
are retained, with 128 shared detail records (up to 32 acquired per stop) for identifiers, neighbors and secondary
control channels. Repeated detections retain one identity and prefer an observed frequency matching an advertised
plan, otherwise the strongest measured RSSI. The received frequency remains distinguishable from the advertised
frequency. Unknown frequency plans are not invented; the detail screen shows channel numbers and any frequencies
resolved using that site's learned plan. Raw transmit offset fields are informational, not used to tune or key.
A capacity counter reports discarded results/details. No codeplug or flash writes are made by discovery.

Host tests: `radioCoreTestDiscovery` uses a synthetic P25 site and verifies identity, plans, neighbors, secondary
channels, single-sweep completion, empty frequencies, refusal on invalid range or lack of provider and no RF keying
or registration even when PTT/bench requests or voice grants arrive. `uiFlowTestDiscovery` exercises the menu.
