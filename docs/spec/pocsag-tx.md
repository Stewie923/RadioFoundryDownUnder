<!-- SPDX-License-Identifier: MIT -->
<!-- Copyright (c) 2026 RadioFoundry Down Under -->
# Experimental POCSAG bench transmit

Do not transmit on licensed paging frequencies or operational paging networks. Verify the frequency
and use only frequencies and modes you are authorized to transmit on.

The host tool `tools/pocsag_tx.py` encodes one alphanumeric page from ITU-R M.584-2 Annex I.
It is independent of the receive-only pager and does not change the radio's firmware or TX permission.
The default is offline generation, with no serial connection. It generates the alternating preamble,
frame-positioned address, extended BCH words, batch synchronization and idle termination.
An output file is optional; all three paging rates can be encoded offline.

The existing raw air debug-link bench (`CONFIG_AIR_RAW=y`, see [debuglink.md](debuglink.md#328-air))
is the experimental RF transport. It needs a provider that accepts a continuous two-level 4800-symbol/s
profile. Repeat each outer symbol four or two times for 1200 or 2400 bits/s respectively. The requested
NRZ pulse shaping may be approximated by the provider's fixed filter. The host bench tool supports 512 bits/s only for offline encoding. Nominal deviation is 4500 Hz; logical 1 is negative deviation
and logical 0 positive. Inverted polarity is optional. RF deviation, waveform, timing and readable
reception have not been validated on a physical radio.

## On-radio Pager TX

The firmware explicitly denies Pager TX at 148.5875 MHz before retuning. Raw-air bench transmit
is also blocked at this frequency because it can carry unlabelled POCSAG symbols. Pager RX remains available.

`CONFIG_PAGER_TX=y` requires `CONFIG_BENCH_DIAG=y` (which enables `CONFIG_AIR_RAW`) and a provider that fits the continuous two-level profile.
Custom Tools > Pager TX composes one page for a decimal RIC, function 3, and up to 40 printable ASCII characters.
Its session settings default to 439.9875 MHz, 1200 bit/s, and the board's lowest power. Baud cycles through 512, 1200, and 2400 bit/s. At 512 bit/s the firmware uses nine or ten modem symbols per bit,
rounding each bit boundary to the nearest 4800-symbol/s tick. The timing error is at most half a modem symbol. Power cycles through the board's levels. The confirmation shows the frequency, baud, and power.
The selected channel must allow transmission. Pager TX interrupts channel reception, including an active call,
and leaves an ongoing transmission alone. The radio task tunes to the page frequency and applies the band, inhibit,
battery, and hardware checks. With busy-channel lockout enabled, a carrier on the page frequency prevents
transmission. One bounded page is streamed through the raw-air provider. The modem returns to the selected channel
on completion, refusal after retuning, underrun, timeout, PTT, or power-off. A trunked channel reacquires its system.
Settings last until restart.
A completed transmission is reported as transmitted. Reception must be checked separately.

## Host bench tool

Run offline:
```sh
python3 tools/pocsag_tx.py --ric 1234567 --text "TEST MESSAGE" --baud 1200 --bits-out /tmp/test-page.bits
```

For an authorized, isolated RF bench test, configure a simplex FM test channel on the radio with a
suitable load and attenuation to the receiving test equipment. Stop paging, site discovery and other
radio tools. The frequency is explicitly confirmed by the operator; there is no default transmit
frequency, automatic retuning, repeating transmission, or automatic transmission from the pager UI.
Use the low-power raw bench path only. Do not transmit on operational paging networks.

```sh
python3 tools/pocsag_tx.py --ric 1234567 --text "TEST MESSAGE" --baud 1200 \
  --port /dev/your-radio-port --frequency-hz YOUR_TEST_FREQUENCY_HZ --allow-rf
```

A frequency is required in integer Hz. The tool checks the selected simplex FM channel before and
after opening the air session, requires TX fit, and invokes the radio core's existing TX checks.
The burst is bounded by its encoded duration plus a margin; a failure aborts and closes the session.
An underrun or missing completion is reported as failure, not proof of reception. A successful
completion reports only modem TX completion; verify the waveform using a separate receiver.
Hardware TX can be refused by the core or provider. The radio is never accessed by host tests.

```sh
python3 -B tests/host/pocsagTxTest.py
```
