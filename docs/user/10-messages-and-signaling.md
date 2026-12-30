<!-- SPDX-License-Identifier: MIT -->

# Messages, Call Alert and Radio Check

DMR text messages, call alert and radio check work on DMR channels. APRS text messages can also be sent over FM on
builds with an AFSK transmit path. The [Radio reference](23-radios.md) says which radios have each path verified.
None of them needs the codec. DMR sending needs a DMR channel you may transmit on and your DMR ID; APRS sending
needs a valid callsign in **Settings > My radio**, an amateur APRS frequency and a board with AFSK transmit.

## Receiving a message

When a message arrives, the radio shows a banner with the sender and the first words for 8 s. Press **#** while the
banner is up to open the message. The radio plays a short three-note tone with the banner unless **Settings > Sound >
Message tone** is off. On a radio with a vibration motor it also vibrates twice, unless **Settings > Sound > Vibrate**
is off. A call alert or a private call to you gives one long vibration, an emergency four.

<img src="../ux/screens/160x120i5/banner_message.png" width="200" alt="A message banner">

After the banner, the status line shows "M" and the number of unread messages, and the hub shows "1 new" next to
Messages.

## Reading messages

1. Press **OK**, **2** (Messages). The newest message is first. Unread messages are highlighted.
2. Focus a message and press **OK**. The radio shows the sender, how long ago it arrived and the text. It marks the
   message read.
3. Below the text:

   | Row | Does |
   |---|---|
   | Full message | Shows the whole text on its own page. **Up** and **Down** scroll it, **Back** returns. Only when the text is too long for the screen, which ends it with "…" |
   | Reply "OK" | Sends "OK" to the sender |
   | Reply "On my way" | Sends "On my way" to the sender |
   | Call | Makes the sender the talk target for now |
   | Delete | Deletes the message. There is no undo |

An open DMR message stays selected when another arrives. If the inbox fills and replaces it, Delete returns to Messages
so you can choose another.

**#** on a DMR message opens the actions for its sender. **PTT** in an open DMR message calls the sender. The Call
action is unavailable for APRS messages, whose sender is a callsign. **#** on an APRS message opens a composer addressed
to that callsign.

<img src="../ux/screens/160x120i5/messages.png" width="200" alt="Messages">
<img src="../ux/screens/160x120i5/message_view.png" width="200" alt="A message">
<img src="../ux/screens/160x120i5/message_long.png" width="200" alt="A long message: the Full message row, and its whole text">
<img src="../ux/screens/160x120i5/message_read.png" width="200" alt="">

The radio keeps DMR and APRS messages in memory. They are lost when the radio turns off. On DMR, it keeps the messages
sent to you, to the channel's talkgroup or its listen list, and to a talkgroup you chose for now.

## POCSAG pager (experimental)

On a build with POCSAG enabled, open **Custom Tools > Pager RX** (OK, 8, 1). Set the receive frequency and cycle through 512, 1200 and
2400 baud, then select **Receive only** to begin. A build with FLEX also offers **1600 FLEX**, which receives 1600 bit/s
two-level FLEX pages into the same inbox. The radio listens exclusively to pages even when navigating other
screens. Home shows the paging frequency and baud instead of the suspended channel or VFO. A Pager status indicator
shows that normal reception and transmission are suspended. To restore the normal channel, return to Custom Tools > Pager RX and switch
Receive only off. The default is 148.5875 MHz at 512 baud.

A new page wakes the display and appears at the top of the Home inbox without interrupting the current screen. Use **Up** and
**Down** to select a page, then **OK** to open its full text. Unread pages have an asterisk beside their RIC.
In the message view, press **OK** to acknowledge locally and return to the inbox, or **Back** to leave it unread.
Select **Read all** (or **Acknowledge all** on compact screens) to mark every stored page as read. Select **Delete all**, then **Yes**, to clear the pager inbox (including unread pages) without stopping reception. Select **Menu** to access the other radio menus.
All stored pages are also listed under **Messages**. Acknowledgment does not transmit or stop reception. Ten RAM slots are available; when full, a new page replaces the oldest stored page, even if unread. The existing
rising three-note message chime plays locally when a page is stored. Known RICs show their agency and alias; unknown RICs show their number. RICs are shown as seven digits, including leading zeros. No replies or RF transmissions are supported. The radio remembers
the frequency and baud rate after a restart. The alpha decoder rejects empty or malformed pages and addresses requiring two-bit repair. The Rejected pages
count helps distinguish these from successfully stored pages. See the [pager specification](../spec/pocsag.md) for diagnostic counts.

<img src="../ux/screens/240x320i10x5/pager_home.png" width="200" alt="Home while paging is active">
<img src="../ux/screens/240x320i10x5/pager.png" width="200" alt="Pager settings and diagnostics">
<img src="../ux/screens/240x320i10x5/pager_message.png" width="200" alt="A test paging message">

### Pager Trigger

Open **Pager Trigger** inside **Pager RX**. Enter a saved channel number, and a capcode, keywords or both, then select
**Arm trigger**. A page matches when its capcode is yours **or** its text holds one of the keywords. Start Pager RX as
usual. The pager still receives other pages while the trigger is armed. The trigger works with POCSAG and FLEX.

You can enter up to 12 digits for the capcode, including leading zeros. To remove the capcode, open **Capcode** and
press **OK** with nothing entered.

To set keywords, open **Keywords**, type up to 31 characters with commas between words, and press **OK**. Upper and lower
case match each other, and a keyword also matches inside a longer word, so `FIRE` matches `BUSHFIRE`. Only the first 160
characters of a page are searched.

**Page beep** on the same screen chooses which new pages sound the message tone. Select the row to change between
**All pages** (the default), **Matches only** (your capcode or a keyword, whether or not the trigger is armed) and
**Off**. The choice is saved. The tone also follows the radio's sound settings.

When a valid page matches, the radio shows the finished page and **Paging paused**. It listens on the saved
channel using its mode and receive settings. The trigger is receive-only on every mode, including DMR Tier III
and P25 trunking. It skips encrypted P25 trunked calls.

Press **OK** on the page or choose **Resume paging** in Pager RX to start receiving pages again. The radio saves
the capcode, keywords and channel when you confirm each entry. After a restart, select **Arm trigger** again.

<img src="../ux/screens/240x320i10x5/pager_trigger.png" width="200" alt="Pager Trigger showing the matching page and paused paging status">

### Pager aliases

Aliases give received capcodes names and can be updated without flashing firmware. In the Codeplug Editor, open
**Capcodes (Pager aliases)**. Stop Pager RX, connect the radio in Chrome or Edge, and select **Read aliases from radio**.
Select **Export alias CSV** to keep a backup. Use **Add capcode**, **Edit**, or **Delete** to update the list.
Select **Write aliases to radio** and confirm to replace the entire list. Firmware with dedicated pager alias banks
is required. Save an alias CSV separately from the codeplug file.

Copy the
[header-only CSV template](../../tools/pager_aliases.example.csv) to a private location and add one row per capcode.
Keep the header `RIC,Agency,Alias`.

- Enter each RIC as a unique decimal number from 0 to 2097151. A radio with dedicated alias banks supports up to 2,000 entries.
- Use 1–30 printable ASCII characters total across Agency and Alias. You can leave either field empty.
- Quote fields containing commas. Keep your populated CSV and any exports outside the repository.

To load the list from a checkout, install `pyserial` in your Python environment, stop Pager RX, then connect
the powered-on radio with its programming cable. Replace `PORT` with the cable's serial port, such as
`/dev/cu.usbserial-1110` on macOS or `COM3` on Windows. Export a backup before importing, then export again
to verify the new list.

```sh
python3 tools/pager_aliases.py --port PORT export "$HOME/pager-aliases-backup.csv"
python3 tools/pager_aliases.py --port PORT import "$HOME/pager-aliases.csv"
python3 tools/pager_aliases.py --port PORT export "$HOME/pager-aliases-verify.csv"
```

Alternatively, open the local or updated RadioFoundry Codeplug Editor, read the radio, select **Pager aliases**,
import the CSV, then select **Write aliases to radio**. Use **Read aliases from radio** before exporting.

**Import replaces the entire alias list. Importing the unfilled template clears it.** The radio stores aliases
in dedicated flash banks separately from ordinary codeplug storage. Resume Pager RX after programming.

## Sending a message

1. Open the actions for the person or talkgroup. Press **#** on Home for the last caller, or **#** on a contact.
2. Press **3** (Message).
3. Pick a preset ("OK", "On my way", "Call me" or "Can't talk now"), or choose **Write...** to type your own text.
   Press **OK** to send. Presets are sent in the radio's language (Settings > Display > Language).

<img src="../ux/screens/160x120i5/compose.png" width="200" alt="The message composer">

The radio shows "Sending to ..." and returns to Home. A message to a person asks for a confirmation. When none comes, the radio tries again, in every format. The result
comes as a banner:

| Banner | Meaning |
|---|---|
| "Delivered to ..." | The person's radio confirmed the message |
| "No answer from ...", with "Not delivered: send it again" | No confirmation came. The message isn't kept for a retry. Send it again from the actions |
| "Sent to ..." | A message to a talkgroup has gone out. Talkgroup messages have no confirmation |

With confirmed IP data turned off (`tools/rfoundry_debug.py data ip-settings auto off`), ETSI messages to a person also go
once, with "Sent to".

In **Write...**, use the number keys to enter letters, **#** to switch between ABC, 123 and abc, and **Back** to
delete. A DMR message can hold up to 143 characters. Messages you send aren't stored in the radio.

### Sending over APRS

1. Open **Messages > New APRS message** when APRS is built and your callsign is set. You can also open **Stations heard**,
   select a station and choose **Message** to fill its callsign.
2. Select **To callsign** and enter the recipient's callsign, with an optional
   SSID (for example, `K1ABC-9`). Press **OK** to keep it.
3. Choose **Request acknowledgment** and **Include position** if needed, then pick a preset or **Write...** and press
   **OK** to send. Both choices apply only to this message. APRS messages hold up to 67 characters. Presets use the
   radio's language; accented letters are sent without accents to keep the AX.25 text printable. The radio queues
   the APRS message on the configured FM frequency. "Sending to ..." means queued, not delivered.

**Request acknowledgment** starts on. The radio retries while waiting for a reply. Turn it off for a one-shot message
that needs no delivery confirmation. **Include position** starts off. When on, the radio adds the current GPS, computer
or fixed position as decimal coordinates to the message text. It refuses to send if no position is available or the
text plus coordinates exceeds 67 characters. The position is part of the message body, not a separate position beacon.

The APRS destination is a callsign, not a DMR ID. A new outgoing message replaces one still awaiting an acknowledgment.
Sending is refused if the callsign or text is invalid or the APRS RF path is unavailable. **Tools > APRS** shows the
configured frequency and any blocking reason. Received APRS messages appear in Messages; replies go over APRS.

## Message formats

**Settings > Connections > Message format** picks the encoding of new DMR messages. The setting does not affect
reception. Canned inbox replies use the received format where available. Text sent from the composer uses the
selected setting.

| Format | Use it for |
|---|---|
| Automatic (default) | Uses Tier III control-channel short data for up to 23 characters on a Tier III channel without data privacy. Longer messages and messages on other channels use ETSI IP text. |
| ETSI | The standard DMR text message (ETSI IP text). Radios and dispatch software set to "DMR standard" text read it. Delivery to a person is confirmed |
| ETSI short | Radios that only show ETSI short data messages. Delivery is confirmed |
| TMS | Commercial radios and dispatch software set to TMS text messages. Delivery is confirmed. Not in builds made without TMS support |

If your radio was set up before ETSI became the default and its data settings were saved, the radio keeps sending TMS
messages until you change the setting.

## Call alert

A call alert pages another radio. It rings there, even when that radio's user isn't listening to your talkgroup.

1. Open the actions for the person (**#** on Home, or **#** on a contact).
2. Press **5** (Call alert). The radio shows "Call alert to ..." and returns to Home.
3. The radio tries up to 3 times. The result is a banner: "... answered the alert" or "No answer from ...".

When someone sends you a call alert, the radio rings twice and shows "Call alert from ..." with "PTT replies". A
radio with a vibration motor also vibrates once, unless **Settings > Sound > Vibrate** is off. The ring has no setting
of its own: **Settings > Sound > Tone volume** sets the ring's loudness, and 0 silences every tone. Press **#** while
the banner is up for the caller's actions. Your radio acknowledges the alert unless **Settings > Connections > Answer call
alerts** is off.

<img src="../ux/screens/160x120i5/banner_call_alert.png" width="200" alt="A call alert banner">

## Radio check

A radio check asks another radio to answer, without its user doing anything. It shows whether that radio is on and in
range.

1. Open the actions for the person.
2. Press **4** (Radio check). The radio shows "Checking ...".
3. The radio tries up to 3 times. The result is a banner. "... answered (0.8 s)" gives the round-trip time. "...: no
   answer" comes with "Off, out of range or elsewhere".

<img src="../ux/screens/160x120i5/banner_radio_check.png" width="200" alt="A radio check result">

Your radio answers radio checks from others while **Settings > Connections > Answer radio checks** is on, the default.
An answer is a short transmission the radio makes without you pressing PTT; turn the setting off if you don't want that.

Radio checks work both ways with commercial DMR portables. Radio checks between a newer and an older RadioFoundry
build get no answer until both radios are updated.

## Registration (ARS) and location (LRRP)

ARS registers the radio with a presence server at power-up and after a channel change. It is off until a server ID is
set: **Settings > Connections > Data services > ARS server**. Type the server's DMR ID and press **OK**; 0 turns ARS
off. The screen shows the registration: Registering, Registered, Refused or No answer. The ID is saved in the
codeplug, so the [Codeplug Editor](04-programming.md) can set it too.

LRRP answers location requests from a dispatcher. A radio without GPS ([Radio reference](23-radios.md)) answers "no
fix". Periodic reports go 30 s to 1 day apart, whatever the dispatcher asks. **Settings > Location > Answer GPS
requests** turns the answers off.

## Send a page

**Do not transmit on licensed paging frequencies.** Use only frequencies and modes you are authorized
to transmit on, and verify the frequency before choosing **Transmit**.
Pager TX is blocked on **148.5875 MHz** and **148.9875 MHz**. Pager RX can still listen on both frequencies.

On a build with Pager TX, select any channel that allows transmission and open **8 Custom Tools → 3 Pager TX**.
Sending interrupts reception and returns the radio to its selected channel afterward. A trunked channel reacquires
its system. Pager TX leaves an ongoing transmission alone.
Enter the recipient RIC and up to 40 printable ASCII characters. Set **Frequency** with the same digits as the VFO
(for example, `4399875` for 439.9875 MHz). Press **OK** on **Baud rate** to cycle through 512, 1200, and 2400 bit/s,
or on **Power** to cycle through the radio's power levels. The defaults after power-on are 439.9875 MHz, 1200 bit/s,
and the lowest power.

Choose **Send page**, check the settings, then choose **Transmit**. The radio returns to its selected channel after the
page. **Transmitted** means the modem finished the burst. There is no delivery acknowledgment.

## Receiver handoff

Pager RX, P25 Site Finder, Waterfall, and ACARS RX can start from a digital channel, including P25 and DMR trunking.
They pause reception and restore the selected channel on exit. Trunked channels reacquire their control channel. An idle DMR repeater role resumes when the tool releases the receiver.
Starting one of these receive tools interrupts an active channel transmission. Release PTT before returning to
the channel. Pager TX still uses the normal transmit checks.

## P25 Site Finder

On builds with the optional P25 discovery feature, open **Custom Tools > P25 Site Finder** from an FM or digital channel. Stop other receiver services first. **Scan source** defaults to **NSW Preset**, which checks the same 137 frequencies used by P25T Roam. Select **VIC Preset** to check 88 listed control frequencies.
Choose **Manual range** to sweep the start and end frequencies in 6.25 kHz steps (default 400–430 MHz). Select **RX-only scan** to start. A wide manual sweep can take 20 minutes or more. Confirmed control channels appear
below the counters; select a result to view the NAC, WACN, system, RFSS, site, signal level, received and advertised
frequency, and any decoded channel plans, neighbors and secondary control channels. Neighbor advertisements are
not independent reception confirmations. **Site name** shows the matching label from the codeplug or **Unknown**.
Results are held in RAM until the next scan or power cycle.
The finder remains receive-only after the sweep completes. Select the scan row again or leave the finder to
restore your previous channel.

From a site result, select **Listen** to stop the sweep and hear clear group calls from that site.
While listening, **TSBK/s** shows the rate of control signaling blocks received with a valid checksum.
During playback, **Talkgroup** shows the saved group name or the numeric ID.
The status bar shows **P25T** while you listen. The radio follows grants from the observed control channel and returns there between calls.
Select **Listen** again or press **Back** to return to your previous channel. The site results remain available.



## P25T Roam

Open **Custom Tools > P25T Roam**. **Scan source** defaults to **NSW Preset**. **Manual range** scans from the first to the last
frequency in 6.25 kHz steps. A narrower range helps the radio find a site sooner. **NSW Preset** scans the 137
listed control frequencies below 430 MHz, from 413.1125 to 423.7000 MHz. **VIC Preset** scans 88 listed control frequencies from 165.3750 to 168.1875 MHz. Turn on **Receive only** to start.
Before starting, choose an **RX group list** from the codeplug to hear only its group talkgroups. **All talkgroups**
is the default. Stop Roam before changing lists. The selected list applies across site handoffs.
The radio locks to the WACN and System ID of the first verified site. **Current site** shows the RFSS and Site ID together, and **Control channel**
shows the frequency. **Neighbors** lists the learned RFSS and Site IDs with their control frequencies, or the
advertised channel number while the band plan is unknown. A signal dropout keeps the list until Roam confirms a
different site. Friendly site labels require a custom-prepared codeplug until the official Codeplug Editor
adds support for the site label field. Roam shows the label alongside the RFSS and Site ID when the configured
network and site IDs match. **Site history** shows the last six site visits, newest
first. The list records sites the radio acquired for listening. Return to Home to see the active P25T layout with a
**Roam** indicator. The display shows scanning or reacquisition until a site is available. Open **P25T Roam**
again and turn **Receive only** off to restore the previous channel. Starting Roam again clears both lists.

With **All talkgroups** selected, press **#** on Home or in P25T Roam to hold the current or last-heard talkgroup.
The **HOLD** row shows its name or numeric ID. Press **#** again or select the row to release the hold.
The hold follows you across site changes and clears when you stop Roam.

The radio keeps a usable site, learns advertised control channels, and briefly samples a neighbor about every 15
seconds while on the control channel. If the site drops out, it tries learned channels before resuming the range
scan for the same system. The radio follows supported unencrypted voice calls passively. It sends no affiliation or
registration. A call grant can be missed during a neighbor check.

![P25T Roam showing the current RFSS and Site ID](../ux/screens/240x320i10x5/p25_roam.png)

![Call Focus Home display while P25T Roam follows a site](../ux/screens/240x320i10x5/p25_roam_home.png)

## Waterfall

Open **8 Custom Tools → 4 Waterfall** on a build with `CONFIG_WATERFALL=y`. Set **Center frequency** and **Span**,
then choose **Start sweep**. Each row shows one pass across the displayed frequency range. Brighter bands are stronger
signals. Short transmissions can fall between sweeps.

Press **OK** to pause or resume and **Back** to return to the previous channel. Stop Pager RX or leave Site Finder
before starting a sweep. The waterfall uses the receiver while it is open, including while paused.


## ACARS RX

**ACARS RX is experimental.** It may miss or fail to decode live VHF traffic, even when the receiver is
providing audio samples. Use Diagnostics when the inbox stays empty.

Open **8 Custom Tools → 5 ACARS RX** on a build with `CONFIG_ACARS=y`. The initial preset is **Australia,
131.550 MHz**. Select the frequency row and press **OK** to cycle the presets. Turn **Receive only** on to listen.
The **ACARS RX** row in Custom Tools shows whether it is on or off.
Messages appear below the settings, on **Home** while listening, and in **Messages**. The green **ACARS** indicator
identifies the receive view and message detail. Select a message to read it and press **OK** to acknowledge it.
Leave the squelch at its usual setting. The speaker stays muted while ACARS uses the audio tap.

To use another receive tool or return to the original channel, turn **Receive only** off. The experimental inbox
holds the six latest messages in RAM and clears on restart.

Open **Diagnostics** from **ACARS RX** to see live sample, sync, and decode counters while listening.
If **Samples** increases but **Frame syncs** stays at zero, audio is reaching the decoder, but it has
yet to recognize a frame start. If **Frame syncs** increases but **Decoded blocks** stays at zero, the
parity, CRC, and format counters show which checks rejected candidate blocks. **Back** returns to the
ACARS menu and leaves reception running. **Dropped PCM blocks** counts missing audio blocks since tuning. See the [ACARS receiver notes](../spec/acars.md#compare-live-reception) for a side-by-side test.

<img src="../ux/screens/240x320i10x5/acars.png" width="200" alt="ACARS presets and received messages">
<img src="../ux/screens/240x320i10x5/acars_diagnostics.png" width="200" alt="ACARS diagnostic counters on the radio display">
