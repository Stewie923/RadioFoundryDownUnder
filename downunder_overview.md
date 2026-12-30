<!-- SPDX-License-Identifier: MIT -->
<!-- Copyright (c) 2026 The RadioFoundry Authors -->

# RadioFoundry Down Under feature guide

RadioFoundry Down Under is a fork of [RadioFoundry](https://github.com/RadioFoundry/RadioFoundry). It adds on-radio
paging, signal monitoring, scanning, and P25 trunked listening tools, plus changes to Home, the radio controls,
and the boot screen.

> [!WARNING]
> **The Down Under release image is for the digital Baofeng DM-32UV. Flash at your own risk. If it breaks
> your radio, you get to keep both pieces.**

Download the firmware and checksum from [GitHub Releases](https://github.com/penguinzephyr/RadioFoundryDownUnder/releases/latest).
Back up your codeplug and follow the [installation instructions](docs/user/02-installing.md) for your radio.
The release image ships without the voice codec. See the [codec instructions](README.md#the-ambe-codec) for
preserving or obtaining the codec from your own radio.

## Custom Tools

From **Home**, press **OK → 8 Custom Tools**. The menu shows the tools enabled in the build and supported
by the radio. If another tool owns the receiver, a message such as **Receiver in use: Pager RX** tells you what
to stop first. Tools that take over the receiver can start on FM or supported digital channels, including
DMR and P25 trunking. They restore the previous channel on exit. Starting a receive tool can interrupt an
active channel transmission. Release PTT before returning to the channel.

### 1. Pager RX

Receive POCSAG text pages directly on the radio. This is useful for monitoring a known paging frequency
and reading pages without a computer.

1. Open **Pager RX**. Set the receive frequency and select **512**, **1200**, or **2400** baud. The default
   is 148.5875 MHz at 512 baud.
2. Turn on **Receive only**. The pager indicator on **Home** shows that paging has taken over the receiver.
3. Select a page on Home or in **Messages** and press **OK** to read it. The inbox keeps the latest ten
   pages in RAM. Turn off **Receive only** to restore the selected channel.

#### Pager Trigger

Use a capcode or keywords to switch the radio to a saved channel. For example, a page can put the radio into
receive-only listening on a P25T channel so you can hear follow-up traffic.

1. In **Pager RX → Pager Trigger**, enter the destination’s **saved channel number**, then a capcode, keywords,
   or both. The capcode field accepts leading zeros. Separate keywords with commas. The destination can be FM, DMR,
   P25T, or another supported mode.
2. Select **Arm trigger**, then start Pager RX. Other pages continue to arrive. A page matches when its capcode
   is yours **or** its text holds a keyword. The radio then displays it with **Paging paused** and listens on the
   destination channel.
3. Choose **Resume paging**, or press **OK** on the trigger page, to return to paging. The capcode, keywords and
   channel survive a reboot. Arm the trigger again after rebooting.

The destination is receive-only while the trigger holds it. Trunked listening sends no affiliation or
registration, and encrypted P25 trunked calls are skipped.

#### Edit capcodes in the browser

Open **Capcodes (Pager aliases)** in the development Codeplug Editor. Stop Pager RX and select
**Read aliases from radio** to load the existing list. Export a CSV backup, then add, edit, or delete
entries. Select **Write aliases to radio** and confirm to replace the list. See the
[pager alias guide](docs/user/10-messages-and-signaling.md#pager-aliases).

#### Import capcode aliases with Python

Aliases show an agency and name alongside a matching page. Copy the [empty CSV template](tools/pager_aliases.example.csv)
to a private location and add one row per capcode. Keep the header `RIC,Agency,Alias`. A RIC is a decimal capcode
from 0 to 2097151. Keep populated CSV files and exports outside the repository.

Install `pyserial`, stop Pager RX, and connect the powered-on radio with its programming cable. Replace `PORT`
with your serial port and use the [pager alias tool](tools/pager_aliases.py) to back up, import, and verify the list.

```sh
python3 tools/pager_aliases.py --port PORT export "$HOME/pager-aliases-backup.csv"
python3 tools/pager_aliases.py --port PORT import "$HOME/pager-aliases.csv"
python3 tools/pager_aliases.py --port PORT export "$HOME/pager-aliases-verify.csv"
```

**Import replaces the current alias list. An empty CSV clears that list.** The aliases live separately from
the ordinary codeplug. See the [alias limits and CSV rules](docs/user/10-messages-and-signaling.md#pager-aliases).

### 2. P25 Site Finder

Find P25 control channels when you know the likely frequencies but have no site programmed.

1. Use the default **NSW Preset** to check 137 known control-channel frequencies below 430 MHz. Select **VIC Preset** to check 88 listed control frequencies. Use
   **Manual range** and set the start and end frequencies for a sweep in 6.25 kHz steps.
2. Select **RX-only scan**. Open a result to see the detected NAC, WACN, system ID, RFSS, site ID, signal,
   and any decoded channel plans, alternate control channels, or neighbors.
3. Select **Listen** to follow supported unencrypted group calls on that site. The screen shows **TSBK/s**
   and the playing talkgroup’s name or ID. Toggle **Listen** off or press **Back** to restore the previous channel.

A neighbor shown in a result is an advertisement from the site. The radio confirms reception separately
when it tunes that neighbor. See the [Site Finder operating guide](docs/user/10-messages-and-signaling.md#p25-site-finder).

### 3. Pager TX

Compose and send POCSAG text from the radio for authorized paging or bench testing. Open **Pager TX**
from a channel that allows transmission. Enter the recipient capcode and text, set **Frequency**,
**Baud rate**, and **Power**, then choose **Send page → Transmit** after checking the settings. Defaults
are 439.9875 MHz, 1200 baud, and the lowest power. Supported rates are 512, 1200, and 2400 baud.

The radio temporarily switches its transmit setup and restores the previous channel afterward, including
a DMR or P25T channel. A trunked channel reacquires its control channel. **Transmitted** confirms the
burst finished on the radio.

**Do not transmit on licensed paging frequencies. Use only frequencies and modes you are authorized to use.
The firmware explicitly blocks Pager TX on 148.5875 MHz.**

### 4. Waterfall

The experimental waterfall plots signal strength over time. Use it to spot activity across a span before
choosing a frequency to investigate. Set **Center frequency** and **Span**, then choose **Start sweep**.
Brighter marks indicate stronger received signals. Press **OK** to pause or resume and **Back** to release
the receiver. A short burst can fall between sweeps.

### 5. ACARS RX

Receive VHF AM ACARS bursts from aircraft and read messages on the radio. In **ACARS RX**, press **OK**
on the frequency row to cycle regional presets. **Australia, 131.550 MHz** is the default. Turn on
**Receive only**. The Custom Tools row shows **On** or **Off**, and a green **ACARS** indicator identifies
the inbox on Home. Messages are also available under **Messages**. The six latest messages are kept in RAM.

**ACARS remains experimental and may miss or fail to decode live traffic.** The decoder uses the wider
AM filter on the DM-32UV and checks timing with adaptive tone and phase-based MSK detectors alongside the
original detector. In **Diagnostics**, compare **Samples**, **Dropped PCM blocks**, **Frame syncs**, and
**Decoded blocks**. To test reception, tune a known working receiver to the same frequency and compare
which messages arrive during the same listening window. Speech squelch can stay at its usual setting.
Turn off **Receive only** when finished. See the [ACARS receiver notes](docs/spec/acars.md).

### 6. System Stats

Use **System Stats** to check estimated CPU load, task heap and channel-slot usage, uptime, last reset
reason, and battery charge and voltage. Open **Details** for stack headroom, heap fragmentation,
zone, contact, and ID database usage, and modem and audio counters. Reopen **Details** to refresh the snapshot.

### 7. SmartScan

SmartScan scans multiple zones and checks recently active channels more often. This helps you keep tabs on
active channels while still scanning the rest of your selected zones.

1. Open **Zones** and press **OK** on each zone to include or exclude it. The current zone is selected by default.
2. Set **Hot timeout (min)** and **Hot check interval**. By default, a channel remains hot for five minutes
   and SmartScan inserts one hot-channel check after four normal stops.
3. Toggle **Scanning**. The green **SmartScan** indicator on Home shows that it is running. Toggle it
   off again to return to the starting channel or VFO. If the radio reports **No scannable channels**,
   check that a selected zone contains conventional channels included in scans.

### 8. P25T Roam

Roam follows unencrypted group calls as you move between sites on the same P25 system. It identifies the
first verified network by WACN and System ID, learns neighboring control channels, and checks neighbors
periodically between calls. If the current site drops out, it tries learned control channels before falling
back to the scan. It retains the neighbor list until it confirms a different site.

1. Choose **Scan source**. Use the default **NSW Preset**, **VIC Preset**, or **Manual range**. Choose **All talkgroups** or a saved **RX group list** before
   turning on **Receive only**.
2. Check **Current site** and **Control channel** to see where the receiver is listening. **Neighbors**
   shows learned sites, and **Site history** retains the last six site visits. Starting a new session clears both lists.
3. Return to Home to see the selected P25T layout with live Roam status. Reopen P25T Roam and turn off
   **Receive only** to restore your previous channel.

Roam is passive and sends no registration or affiliation. See the [Roam operating guide](docs/user/10-messages-and-signaling.md#p25t-roam).

## P25 audio, names, and Home displays

### Talkgroup Hold

While following **All talkgroups** on a regular P25T channel or in **P25T Roam**, press **#** during a
group call or after you have heard one. The radio holds the current or last-heard group. **HOLD** shows
the saved name or numeric ID. Press **#** again to resume all-talkgroup listening. In Roam, you can also
select the **HOLD** row to release it.

A hold follows the same talkgroup through Roam site changes and control-channel recovery. The hold
clears when you change channels, stop Roam, or reboot. It changes incoming call selection only.

<img src="docs/ux/screens/240x320i10x5/p25_talkgroup_hold.png" width="200" alt="P25T Home showing the held talkgroup name">

### Talkgroup names and P25 unit IDs

When a call comes in, P25T can show the caller’s alphanumeric name and the destination talkgroup name.

- **Talkgroup names** come from group contacts. In the Codeplug Editor’s **DMR ID or Talkgroup** list,
  save the numeric P25 talkgroup ID as a **Group** contact with the name you want to see.
- **Caller names** work on conventional P25 and P25T. The radio looks for a matching **Private** contact,
  then checks the **DMR ID Database**, then displays the numeric P25 unit ID. Use a private contact to
  override a shared numeric ID in the database.

To load a larger unit list, put the P25 unit IDs in the ID column of a RadioID-style CSV. For example,
use `Radio_ID,Callsign,First_Name`, with the decimal unit ID in `Radio_ID` and the desired display text
in the name fields. In the Codeplug Editor, open **DMR ID Database → RadioID User File**, import the CSV,
choose the display fields and preview the names, then select **Write ID Database → Write to Radio**.
DMR and P25 share that numeric ID space. Keep your existing DMR records in the import if you want them in
the resulting database. Use **Contacts** for a small set of overrides and **DMR ID Database** for bulk names.
See the [database import instructions](docs/user/04-programming.md#dmr-id-database-and-contacts-from-radioidnet).

### Detected site details and labels

**Heard** shows the control channel’s detected NAC in hex, plus RFSS and Site ID in decimal. A wildcard NAC
in the codeplug can match different received NACs. For example, **Heard NAC 1A3 4-27** means the radio
detected NAC `1A3`, RFSS `4`, and site `27`. **TSBK/s** counts checksum-valid trunking signaling blocks per
second on the control channel, which helps assess control-channel reception.

Open the [Down Under Codeplug Editor](https://penguinzephyr.github.io/RadioFoundryDownUnder/) and follow
the [P25 site label guide](docs/user/04-programming.md#name-p25-sites). Add names under **Sites**, link each
frequency to the corresponding local site number under **Control channels**, then save and export the codeplug
or write the changes to the radio.

The radio matches the detected WACN, System ID, RFSS, and Site ID against the codeplug. The expanded Home
layouts use the name in the **Detected site** heading. Roam uses matching names for current, neighboring, and
previous sites. Site Finder shows the matching name in the result details, or **Unknown**.


### Home layouts

On a supported portrait color display, open **Settings → Display → P25T Home layout**. Press **OK** to
cycle and save the choice.

| Layout | What it shows |
|---|---|
| **Classic** (default) | The standard Home layout with the call and detected control-channel details. |
| **Call focus** | Gives more room to the caller and talkgroup. **Last heard** keeps the previous played call visible between calls. |
| **Site focus** | Emphasizes the detected site, control-channel strength, and **TSBK/s**, with a smaller call card below. |

<img src="docs/ux/screens/240x320i10x5/p25_home_call.png" width="200" alt="P25T Call focus layout">
<img src="docs/ux/screens/240x320i10x5/p25_home_site.png" width="200" alt="P25T Site focus layout">

### Phase 2 audio and DM-32UV Model B

P25T can follow supported unencrypted Phase 1 and Phase 2 calls. When the control channel assigns a
supported Phase 2 TDMA voice slot, the radio tunes to it, plays the call through its voice codec, and returns
to the control channel afterward. A supported receive build, a working codec, and a decodable signal are
required.

The DM-32UV digital Model B uses an updated receive filter for P25. The firmware detects revision B and
selects the filter automatically. For passive monitoring, use a listen-only P25T system or start **Listen**
in Site Finder or **Receive only** in Roam.

## Controls and boot screen

- **Top knob.** On the DM-32UV and the 5 W Retevis RT3S, open **Settings → Keys → Top knob** and choose
  **Channel** (default) or **Zone** for memory mode. In VFO mode, the knob adjusts the frequency with
  either setting.
- **Key lock.** Hold **\*** on Home to lock or unlock the controls on a radio with the supported keypad.
  Use **Settings → Key lock → Auto lock** to set an inactivity timeout.
- **Boot splash.** The Down Under kangaroo with a handheld radio appears during startup on supported displays.
  The splash shows the build commit and, for a build from a named branch, the branch name. Use the commit
  when reporting a problem.
- **Display preferences.** Existing theme, highlight color, and status-bar settings are under **Settings → Display**
  on supported color displays. The expanded P25T layouts use the selected color theme.

## Build profiles and releases

Stable version tags on `downunder` trigger two DM-32UV builds and a 5 W Retevis RT3S build in GitHub Actions.

| Release asset | Profile |
| --- | --- |
| `rfoundry_dm32.bin` | Regular firmware with all eight Custom Tools, including experimental ACARS RX. |
| `rfoundry_dm32_ysf.bin` | YSF (System Fusion/C4FM) firmware with ACARS RX and the Spanish display language disabled. Waterfall, TFTP, SNMP, and live web control are enabled. |
| `rfoundry_rt3s.bin` | 5 W Retevis RT3S firmware with Pager RX, P25T, and YSF. Pager TX and Pager Trigger are disabled. |

The Web Flasher's **Target firmware version** picker offers stable releases of the regular image and defaults
to the latest stable release. To install the YSF image, download
`rfoundry_dm32_ysf.bin` from GitHub Releases and select the local firmware file in the flasher.
Each new release image ships with a same-name `.json` manifest. Keep the two files together and run
`rfoundry flash <image>.bin` to flash from the CLI. The release's `SHA256SUMS` covers the images and manifests.
Development tags publish prereleases. The fork distributes firmware through GitHub Releases.
Open the [Down Under Web Flasher](https://penguinzephyr.github.io/RadioFoundryDownUnder/flash/) and choose **Update**
to update a radio already running RadioFoundry. Connect the radio, then use **Target firmware version** to keep the
latest stable release or choose another published build. The flasher verifies the release checksum before continuing.
For a first installation, use **Use my own firmware build** with the downloaded release image. See the
[installation guide](docs/user/02-installing.md#install-a-down-under-release).

The Pages build mirrors published images with checksums. To refresh the picker after a stable release publishes,
allow stable version tags in the repository’s **github-pages** deployment environment alongside the
`downunder` branch. The release workflow refreshes Pages after the firmware and checksum are attached.

For a local DM-32UV build with Docker, use [build_radiofoundry_dm32uv.sh](build_radiofoundry_dm32uv.sh)
and enable the remaining tools explicitly:

```sh
./build_radiofoundry_dm32uv.sh CONFIG_ACARS=y CONFIG_WATERFALL=y \
    CONFIG_SYSTEM_STATS=y CONFIG_SMARTSCAN=y CONFIG_PAGER_TRIGGER=y
```

The standard DM-32UV script profile leaves YSF off.
On Model B, the receiver uses separate filters for DMR (including Tier III) and raw P25 reception,
including the P25T control channel and Phase 2 voice.

The separate [RT3S script](build_radiofoundry_rt3s.sh) targets the 5 W Retevis RT3S (MD-UV380 family) with a
P25-focused configuration and diagnostics. It disables P25 Site Finder and Roam, pager tools, Waterfall,
System Stats, SmartScan, and USB networking by default. RT3S builds also include startup and UI stack
headroom fixes. The [build guide](docs/dev/building.md) covers toolchains and custom configurations.

### Local YSF build

Build the same YSF profile locally.

```sh
./build_radiofoundry_dm32uv.sh --ysf all stack-check
```

The local image is `build/dm32-ysf/rfoundry_dm32.bin`. GitHub Actions publishes the YSF profile under the
distinct `rfoundry_dm32_ysf.bin` filename.

In the VFO, press **`*`**, **4** to cycle to **YSF**, then tune a known C4FM channel. To transmit, set
**YSF callsign** under **Settings → DMR ID and name** and use a channel you are authorized to transmit on.
The [YSF guide](docs/user/07-channels-zones-vfo.md#ysf-in-the-vfo) covers DN, VW, and DG-ID. This profile
has passed the build and host tests and still needs on-radio testing.
