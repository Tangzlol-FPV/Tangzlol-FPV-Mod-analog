# Analog FPV (`analog`)

Analog 5.8 GHz video on the DJI Goggles 3, received by their own radio. No receiver module, no PC, nothing
to solder: **ANALOG** is one more aircraft in the stock Select Aircraft menu.

```
VTX ))) the goggles' O4 radio ─ receive hook ─USB─► analog_view ─ FM, NTSC/PAL ─► VIDEO0, below the stock UI
```

Status: **stable**, Goggles 3 with firmware 01.00.1600 (build 38460) only. On anything else the mod changes
nothing. Tested with one NTSC transmitter, on the bench and in flight. What was validated and what was not is in
[docs/safety.md](../../docs/safety.md).

## Using it

1. Middle button > **Status** > **Switch** > **ANALOG**. If a channel is remembered it tunes straight to it; the first time
   it opens the channel matrix without a search, where you pick a channel or press **Search**.
2. Another channel, or a new search: **More > tinkerglass > Mods > Analog FPV > Band and channel** (the page's first row).
   The left rail switches between **Matrix** (default: 5x8 Band × Channel grid starting on your last channel, with a top
   **last** quick-tune bar and a **Main 5 / More 5** band pager), **Detected** (hits from the last scan, strongest first),
   and **Search** (optional one-shot band scan, or **Live Spectrum** for a continuous frequency-sorted sweep highlighting
   the cleanest channel). OK on any channel tunes it, remembers it and closes the page. The console's Home
   shows whether analog is on, the channel and the picture's state.
3. Back to O4: choose the aircraft in the same menu. The radio restarts with DJI's firmware.

### Quick bar

Over the analog picture, push the joystick **up**: a bar opens at the foot of the screen, where DJI's camera
settings open over an O4 picture.

| Tile | |
|---|---|
| Search | OK: a new search of the band, then the channel list. With a picture on air it asks for a second OK (`OK?`), as the list does: a search takes the picture away for about 13 s (9 s at 10 MHz) |
| Lost drone | OK: the finder, below (Tangzlol-FPV Mod) |
| Picture | OK: brightness, contrast and colour, below (Tangzlol-FPV Mod) |
| Band | Up/Down: the band letter |
| Channel | Up/Down: the channel number |
| Frequency | what band and channel give; **OK TO TUNE** over it while they are not tuned yet |
| Signal | the picture's level, bars from its sync, NTSC or PAL; green with a picture, amber with a carrier only |

Left/Right move between Search, Lost drone, Picture, Band and Channel. Up/Down only choose; a choice not yet tuned shows in
amber. OK on Band or Channel tunes it; Back closes without tuning, and so does 10 s without a key. Only
channels the radio takes (5470 to 5969 MHz) are offered: band X, L1-4, D1-3, U1-7 and H8 are skipped.
In DJI's menus and panels the joystick stays theirs: the picture's process (`view/quickkey.c`) claims the key
through core.display's lease, which keeps it from the UI only while the UI shows nothing that takes the buttons.

| | |
|---|---|
| Channels | bands A, B, E, F, R and the others of the list between 5472 and 5967 MHz |
| Antennas | the four fold-out antennas, combined (Tangzlol-FPV Mod leaves the headband's unused: see below) |
| No signal | the noise stays visible, always: a pilot may still see something in it. DJI's message box names the channel |
| Interference | lines torn by short bursts (Wi-Fi) are replaced by the previous field's, for two fields at most |
| Recording | the Record button and the shortcut bar, with the goggles' own recorder: every field, 59.94 fps with NTSC and 50 with PAL (29.97 and 25 where DJI's capture is not the one we know), the goggles' UI is in it. The file lasts as long as the flight: the recorder's frame rate is set to the camera's for each recording and given back after, and the frame times of a finished recording are made even |
| Album | the picture pauses while a video plays and comes back by itself |
| Flying O4 | ANALOG, a search and a new channel are refused while a connected O4 aircraft is armed, and for 10 s after its link is lost |
| Sleep | no screensaver and no sleep while analog is on, with a signal or without: switch the goggles off after flying |
| Camera view | a double tap on the goggles does nothing while analog is on: DJI's camera view cannot show beside the picture, and switching it off crashed DJI's media service again and again. Analog chosen while the camera view is on closes it first; if it does not close, analog is refused with a message |

O4's link, battery and connection displays are hidden while analog is on.

### Settings

In More > tinkerglass > Mods > Analog FPV (or `tg config analog key=value`):

| Setting | Default | What it does |
|---|---|---|
| `bandwidth` | 20 MHz | 20 MHz has less grain and stronger colour on a weak link; 10 MHz leaves the radio more spare time. The picture starts again within a second when it changes. |
| `antennas` | All four | All four antennas combined on the goggles, the best two, or the best one alone. The picture starts again within a second when it changes. |
| `block_others` | off | Tangzlol-FPV Mod: all four antennas: another transmitter on the channel is nulled ([below](#another-transmitter-on-the-channel-tangzlol-fpv-mod)). The goggles combine the antennas then, whatever `cp_offload` says. The picture starts again within a second when that changes, else it applies at once. **Simulated only.** |
| `picture_shape` | 4:3 | `16:9` fills the whole panel (1920x1080), for a camera that sends 16:9: in an analog signal it looks squeezed in 4:3 (1440x1080). `Native 2x` centres 1280x960 with doubled pixels across and exact 2x NTSC height (4:3 on PAL), keeping the OSD crisp. The signal does not say which it is. The picture starts again a second or two after it changes. |
| `signal_alarm` | Soft | Tangzlol-FPV Mod: beeps when the picture gets weak (below): `Off`, `Soft`, `Loud`. Applies within a second. |
| `click_filter` | Phase impulses | White and black dots of a weak signal. `Single samples`: a sample of frequency far outside both neighbours is replaced by their mean. `Phase impulses`: a sample of phase thrown off and back goes midway (about 2.5 dB better on recordings, see [FM-CLICKS.md](FM-CLICKS.md)). `Off`. A `1` or `0` saved before these choices counts as the default. Applies at once. |
| `channel_filter` | on | All four antennas: a 6 MHz low-pass on the combined signal before its phase is taken. Applies at once. |
| `steady_black` | on | Each line takes the black level and the sync height learnt from clean lines instead of its own back porch's: fewer bright and dark stripes on a weak link and no dark band after a Wi-Fi burst. Applies at once. |
| `weak_picture` | on | On a weak link the decoder narrows its bandwidth as the noise grows (below): much less grain and colour confetti, softer detail and paler colour on small things. A strong picture is decoded exactly as with it off. Applies at once. |
| `sync_flywheel` | on | Line and field syncs are taken only near where the camera's timing puts them, and missed ones are replaced by that prediction: at the edge of range the picture stays noisy but tears and jumps by rows or fields far less often (none in the bench test at -86 dB). Another timing (a camera or transmitter restarted) is taken after a few pulses agree on it. Off: any sync pulse is taken, as before. Measurements in [SYNC.md](SYNC.md). Applies at once. |
| `hold_lost_lines` | on | Lines with nothing of the picture left (the signal gone for a moment) show the frame before's, up to two frames in a row; a weak picture is still shown as it is. Applies at once. |
| `temporal_filter` | on | Mixes still parts of the picture with the frame before, for less grain; how much follows the noise the decoder measures on the sync pulses, and on a weak link it also mends the dots that clicks leave. Applies at once. |
| `search_on_open` | off | Off by default: opening the channel picker goes straight to the matrix on your last channel without scanning. When on, opening in analog mode searches automatically if the last search is older than 10 minutes or found no video (never while a picture is on air or an O4 aircraft is armed). |
| `cp_offload` | on | All four antennas: the radio's idle second core (CP, `hook/cp_hook.c`) combines them instead of the goggles, and sends the combined I/Q (31 MB/s instead of 123 MB/s). The goggles still run `channel_filter` and take the phase. Without that core the goggles combine as before. The picture starts again within a second when it changes. |

Every picture also writes `radio.log` beside `analog.status`: every 10 s the fields, sync, noise, the weak-picture level (`weak`, 0 off), signal, gain and
the samples lost to the ring and to pauses, the fields with rows that came too late for the panel (clear and noisy
ones apart), and each break of the stream with how long it was silent.
The 10 s line also has the viewer's own latency figures (Tangzlol-FPV Mod): `panel` is, while the panel follows the
camera ([view/pace.h](view/pace.h)), the mean and largest time from a row being complete on the air to the panel showing it,
then how far ahead of the panel the rows are written, the share of rows that came too late for their refresh, and
`whole fields` once the panel has given up following; without it, `field` is from a field's end to its buffer going to
the display. Neither counts the radio's constant delay before the samples reach the viewer, the camera, nor the panel's
own light: they are a part of camera-to-eye, to be measured beside it, not instead of it. `field` leaves out the field's
own 16.7 or 20 ms and the wait for the panel, so it is not comparable with `panel`; read `panel` together with `ahead`,
which moves by a ms or more between pictures by itself.
A line with `panel set` says how the panel was just set: its timing, the starts it took, how far off the last one was, and
how much the camera was still expected to slow down. (Tangzlol-FPV Mod 0.3.8 takes upstream's pacer as it is: the two
changes to [view/pace.h](view/pace.h) of 0.3.4 to 0.3.7, both for a panel whose clock does not follow, are gone.)

### Gain

The hook looks at each frame (0.26 ms with all four antennas, else 0.53) and writes the gain register of the radio chips itself
([view/fastgain.h](view/fastgain.h)): 6 or 12 dB down as soon as samples come within 2.5 dB of full scale, 2 to 4 dB up
every 2 ms once the signal has been low for 16 ms, which is longer than most fades. It does so whatever `antennas` is. The
external amplifiers stay on, as switching them takes a new receive window. The hook reports the gain in each frame's header.

If it finds a window it cannot work in, or a chip does not answer, it leaves the gain alone, and within half a second the
goggles choose it ([view/gain.h](view/gain.h)), as they always did before: from the levels of the last second, with a new
window for each change. Samples that clip were then cut after 30 to 200 ms, a change cost a few lines, and at 20 MHz one in
500 to 1000 stalled the radio.

With one or two antennas received, one that clips counts too, although it is not the one chosen: it would otherwise stay shut
out at the gain a weaker one needs.

Measured on the goggles on 2026-12-12, on the desk:

- A transmitter switched on next to them, all four antennas at 20 MHz, twice each: the samples clipped for 2 ms, with the
  goggles choosing the gain for 51 and 202 ms.
- The gain thrown up by about 25 dB behind the hook's back, four times a second, in each `antennas` setting at 10 and 20 MHz: the
  samples were loud for 0.8 to 1.7 ms on average, 2.1 at most. No restart of the radio; no sample lost, except 0.03 % with
  all four at 20 MHz.
- A chip made to seem dead: the goggles took over within half a second, at 10 and 20 MHz.
- In flight, all four antennas at 20 MHz, about 9 minutes with a signal from -22 to -90 dB: some 5800 changes, no restart of
  the radio, at most 0.04 % of the samples lost in 10 s; the goggles never had to take over.
- O4 after it, without a restart of the goggles: the aircraft linked, and analog came back (tried once).

Not tried: several transmitters on the air (with the amplifiers always on, a strong one nearby may disturb more).

## Limits

- Analog that was on when the goggles were switched off comes back by itself: 5 s after the UI's program started, and not before DJI's UI has come up (its focus
  on the OSD view for a second without a break), at 30 s in any case (Tangzlol-FPV Mod 0.3.9-b4; until then always at 5 s). The logs of one pair of goggles have 42 such starts
  (2026-12-11 to 22), 13 of them power-ups. The layers of DJI's UI were there after 3.3 to 6.1 s, on three occasions later than analog had started, all three
  power-ups. In the last of the three DJI's UI never put its focus on the OSD view: no button but the joystick's up did anything until the next power cycle, and
  from the first closed quick bar on they went to its unseen dialog layer. How the buttons were in the other two is not known. That analog's early start is the cause is likely, not
  proven: a start that is slow for another reason might look the same. `tinkerglass.log` says at every such start when analog came back, and when the UI had not come up.
- At 10 MHz the sharpest edges, those of the OSD, get a faint echo.
- A change of gain costs no picture. Only while the goggles choose the gain (the fallback) and at 20 MHz, about one change in
  500 to 1000 stalls the radio, which restarts: a few seconds without a picture.
- The picture starts about a second after a channel change, up to about 10 s when the radio has to start first. The first
  picture after that takes some 0.3 s more: changes of bandwidth, receivers and antenna modes count from the second receive
  window on, and the hook waits for it. Before 2026-12-12 it did not, and a first picture could run on two antennas only.
- PAL is tested with synthetic signals only.
- From the camera to the eye it took about 27 ms, about 6 ms more than a Skyzone 04X Pro with the same camera (NTSC; filmed
  at 240 fps before 2026-12-18; the goggles' own part has become about a millisecond shorter since, by its own clocks).
- Three to four seconds after a picture begins the panel blinks, sometimes a few times: it is set to the camera's rate.

## How it works

**The radio.** The goggles' O4 radio is a chip of its own (Sparrow2) with several cores, loaded by a DJI service at
every boot. `view/load.c` restarts it the way that service does and adds a small program, the receive hook
([hook/hook.c](hook/hook.c)), to free RAM of its application core. O4's search for an aircraft then runs as always;
the hook has it listen on our channel, holds it there and sends the samples' phase over a USB channel the firmware
leaves unused, 15.36 million a second. One table in the radio's RAM is changed so that the search accepts all analog
channels. The search is moved off O4's channels before it starts, or the radio would link with an O4 aircraft that is on.
The radio always gets the O4 Air Unit Pro's images with a blank pairing, whatever aircraft was chosen last (DJI keeps a
set and a pairing per aircraft type), and DJI's service stays off while analog is on: it would write the radio's
pairing back over the chosen aircraft's. Leaving analog starts the radio and the service as DJI does.

**The antennas.** The search listens with all four receivers at once, and each has a power meter. The hook looks at them
every millisecond and picks the strongest one that does not clip ([view/antenna.h](view/antenna.h)). A change takes effect at a
millisecond's boundary; the samples before and after it are joined in phase, so it does not show. With two antennas
combined the hook sends the phase of the best one and of the strongest other one, and the goggles add them
([view/pair.c](view/pair.c)): the second is turned onto the first by their mean phase difference, and each weighed by its
phase noise. A pair stays at least 40 ms. Two antennas share the radio's buffer cleanly only in the same path mode, which
the radio's start-up calibration sets per antenna (the whole part of a delay of about 4 samples); the hook moves every
antenna to the same mode, with its filter shifted to keep the delay, before it combines.

With all four (the default) the radio's dump engine itself writes 8-bit I/Q of all four antennas into the bytes a pair
of 16-bit ones takes (it does so for a mask of three or four antennas). When `cp_offload` is on (default), `view/load.c`
also loads a volatile companion image ([hook/cp_hook.c](hook/cp_hook.c)) into free ITCM of the radio's idle 624 MHz CP
Cortex-M7 core (after verifying the stock FreeRTOS Idle instruction word). CP computes the 4-antenna MRC weights and DC
bias and combines in a Thumb-2 DSP loop ([hook/cp_mrc4.h](hook/cp_mrc4.h)). It sends the combined I/Q, 8 bits each, and not
its phase: `channel_filter` only helps before the phase is taken, and its 7 taps fit on the goggles but not in the CP's
budget. A weak signal is a step or two of those 8 bits, so the sum is sent up to 8 times finer, by the last frame's peak
(`cp_up`): whole steps would cost it 1 to 2 dB (simulated).

It goes out in small pieces (`IQP_FMT_IQ8_MRC4`: the four antennas' powers, then 2016 samples, 2 camera lines, 4 KiB). The CP
polls the ring's write pointer and combines each piece as soon as its last sample is in (0.10 of the 0.13 ms a piece takes);
the radio's other core only puts the header on and hands the buffer to the USB controller as it is, without the firmware's copy
and without the empty packet that ends a transfer. So eight pieces run into one transfer of the goggles, which
[view/radio.c](view/radio.c) does not wait for: it sees each piece's last word arrive in the transfer's memory. The kernel maps
that memory uncached, so it is read through a second, cached mapping, found once at the start by signing the pages and looking for
the signatures in the RAM the kernel does not call reserved ([view/ram_free.h](view/ram_free.h)); where `/dev/mem` refuses,
through the slow one. The piece is cleaned in the thread that received it. The radio's core sleeps at
nearly every tick of its clock, between two pieces: the radio's other tasks need that time, or it goes down. A piece waits
under 0.04 ms for it (simulated).

Measured on a G3 at 20 MHz, all four antennas, a picture on the bench (2026-12-19; the CPU at another time than in older tables):

| | whole frames from the CP, 0.75 ms ahead | small pieces, 0.4 ms ahead |
|---|---|---|
| a sample from the goggles' USB to the panel, mean | 2.10 ms | 1.21 to 1.23 ms |
| the radio's own delay, ring to USB, mean | 0.29 ms | 0.12 ms |
| fields with rows too late for the panel | 0.04 % | 0.06 to 0.08 % |
| samples lost | 0 % | 0 % |
| goggles idle | 33.5 % | 32.4 to 32.6 % |

With `cp_offload` off, or when the CP does not answer, the hook passes `IQ8X4` on in whole frames and the goggles
combine all four antennas on Linux NEON ([view/mrc4.c](view/mrc4.c)).
The 8-bit rounding is about 16 times coarser than the 16-bit samples', so the gain goes up to +35 dB instead of +20 in this mode.

**The headband's antennas.** The goggles have six antennas for the radio's four receivers. The crossed pair in the middle
has two of its own; the left and the right receiver each have a switch between a fold-out antenna and one in the headband.
DJI's firmware picks among them for O4, on reference signals of the aircraft. For analog it names the fold-outs, so until
now the headband's were never in use. Both switches are pins of the radio (0x5200c818, bits 0 and 1), and a switch goes over
in about 1 us without losing a sample.

With `cp_offload` the hook looks at the antenna not in use inside the vertical blanking, the left side in one field and
the right in the next ([view/headband.h](view/headband.h)): 50 us of samples, counted only as far as they have the
transmitter in common with another receiver, so that a noisy antenna does not pass for a good one. What decides is the
sum of all four receivers, averaged over 8 looks (a quarter of a second; at first from the 4th on): from 5 % more on,
the antennas change places, also in the blanking. The combining leaves its weights alone during a look and takes fresh
ones after a change. The goggles tell the radio with each request where the fields are. With no picture for a second
there is nothing to spoil, and the looks go on at any time. With `sync_flywheel` off, or a picture it has not locked
onto for a second, the fold-outs are in use. Simulated with fading at 10 m/s and antennas 6 dB apart: 1.2 to 1.3 dB more
in the weakest tenth of the time. In flight (2026-12-14, some 8 minutes) it was 0.14 dB on average: the fold-outs were
mostly the better ones. The headband's help where a fold-out is covered, folded or badly turned. radio.log has a line
every 10 s: the share of the looks with the headband's antenna in use (left/right), looks a second, changes, and the sum
in dB against the same looks with the fold-outs.

**The picture.** `analog_view` ([view/view.c](view/view.c) has the map of its threads) takes out the receiver's DC offset,
demodulates, decodes line by line and scales every line as it comes in. It is shown on the video plane below the stock UI.
A single-sample spike in the demodulated video, which is what a click of the receiver is, is replaced by the mean of its two
neighbours (and only if it lies outside their range by more than 1.3 rad: edges are left as they are).

**The panel.** The lines are written into the picture that is on the panel, 0.4 ms before it draws them (0.75 ms without the small
pieces: whole frames come late more often), instead of
collecting a field first. For that the panel has to run exactly as fast as the camera: its timing is set once per picture,
to the camera's field rate (NTSC 59.94 Hz, PAL 50 Hz) within 20 millionths, and from then on its pixel clock follows the
camera: the fraction of the PLL it comes from is moved by some millionths (in Tangzlol-FPV Mod from 0.3.5: see below), up to 250 while the lines are far from where they
should be (there some 3 s after the picture begins), so that they stay that far ahead for the whole
flight ([view/pace.h](view/pace.h), [view/trim.c](view/trim.c)). One to three fields in a thousand have a strip of rows
that comes too late for that and is shown one refresh later. Where the PLL is not the one known, the timing alone is set,
within a few millionths, and the lines are 1 to 6 ms ahead. Every field goes to the panel this way, also in noise: only the
pacer's measurements wait for a clear picture. Before the timing is set, and if setting it fails three times, whole fields are
shown instead.

**The service.** `analog_view serve` owns the radio from the moment it leaves O4 until it is back there. It runs the
picture or a search as a child process; one that dies or hangs is started again, the second time with a freshly loaded
radio. After four failures, and on every way out, the radio is restarted with the stock firmware.

**The stock UI.** The preload adds the ANALOG row (below), hides what belongs to O4, and passes the Record button to
DJI's recorder.

**A question of DJI's, asked once.** While O4's background recorder is idle, DJI's UI keeps asking the media service for
the last background clip, and the service decodes part of every stored clip each time. In analog that went on for the whole
flight. The preload keeps the first answer while analog runs ([clip_poll.c](clip_poll.c)); measured on the bench with eight
clips stored: the four cores' idle 15.5 % -> 23 %.

A weak burst can still carry reliable colour: the decoder checks whether its phase agrees across lines (PAL: every second line).

**A weak picture gets less bandwidth.** FM noise grows with frequency, so at full bandwidth a weak picture is mostly grain
and colour confetti. The decoder measures the noise on every sync pulse; once a field's median passes about CNR 16 the
detail lift after the line comb turns into a gentle low-pass, colour is smoothed across and down the lines and faint
colour (noise on grey) is taken out, more as the noise grows. NTSC colour then switches on and off from the burst averaged
over lines instead of line by line, which removes grey bands. A strong picture is decoded bit for bit as before. The cost
is softer detail, paler and slightly spread colour on small things, and a few lines of colour shift downwards, all only on
a weak link. Measured offline on flight footage through a simulated link and on captures at the edge of range: luma error
-2 to -5 dB, colour noise -5 to -12 dB from CNR 12 down to 2; not yet in flight, not with a PAL camera, not at the
10 MHz bandwidth. `weak_picture` off keeps the full bandwidth at any noise.

## Files

In the mod's data folder (`analog_dir` in [contract/device.json](../../contract/device.json)):

| File | Who writes | What |
|---|---|---|
| `analog.cmd` | UI, channel list | appended commands: `set-mode analog band R ch 5 freq 5806`, `set-mode digital`, `search [live] all\|common [id]` |
| `analog.conf` | UI, channel list, service | `key=value`, atomic: `mode`, the remembered channel, `scan_bands` (1: a first search only of the common bands) |
| `analog.status` | service, picture | `state`, `link`, `video`, `noise`, `sync`, `lines` (% of lines whose sync came on time; from 50 there is a `link`, and after two seconds `video`, also where the transmitter measures as noisy), `signal_db`, `channel`, `freq_mhz`, `standard` |
| `scan-results.txt` | search | `band ch freq nf level est_dbm hit` |
| `radio-clock` | picture | how far the radio's clock is off the goggles', in ppm |
| `radio` | service | the boot in which the radio is ours; without a running service the UI starts one to clean up |
| `analog-enter`, `menu.cmd`, `analog-leave` | the preload | a press in Select Aircraft, on its way to the entry worker |
| `service.lock`, `list.lock` | service; list, playback | one service; the picture pauses while the second one is held |
| `flying` | the preload | there while an O4 aircraft is armed: the list and the service leave the radio alone |
| `files.lock` | whoever changes `analog.cmd` or `analog.conf` | held for the change ([files_lock.h](files_lock.h)) |

In the mod's run folder (`run/analog/`):

| File | Who writes | What |
|---|---|---|
| `status` | the preload's entry worker | Home's row, card, LIVE line and pill ([docs/mods.md](../../docs/mods.md), Home): off (grey, the remembered channel), starting or searching (amber), a search done or the list open (blue), a picture (green: channel, standard, signal), no video (amber), the service gave up (red) |
| `service.log` | service and its children | what they print, emptied at 256 KiB; the console's Logs shows it as Analog |

Live Spectrum snapshots travel over a RAM-only abstract-namespace `AF_UNIX` `SOCK_DGRAM` socket bound by `channels` (no files written in `run/analog/` during continuous sweeps).

## The ANALOG row

The class map is in [RE-aircraft-switch.md](RE-aircraft-switch.md). Three pointers in `libew_gls.so` are replaced from
a late thread:

| Pointer | Replacement |
|---|---|
| `DuStatusMenuUavSwitchItemMenuDataSource` vtable slot 11, `Size` | stock count + 1 |
| same vtable, slot 12, `At` | the extra index returns a copy of a stock tile with our title and picture |
| GOT entry of `DuStatusMenuUavSwitchDataSource_OnSetToSetUavType` | the ANALOG index runs our action, the rest goes to the stock setter |

Each pointer must hold what the dynamic linker bound it to, or nothing is replaced. Another mod may wrap these
functions (`aircraft_list` wraps `At` to leave rows out); the replacements then call through its wrapper, and the
ANALOG row stays after DJI's rows, with a copy of the first aircraft tile that is listed.

## Safety

- **The mod only receives.** The hook has no command to transmit and refuses writes to the transmitter's registers.
  Whether DJI's firmware sends anything by itself while it searches for an aircraft was not measured.
- **The 2.4 GHz link to DJI's remotes is off while analog is on** ([view/gfsk.c](view/gfsk.c)). It is a module of its
  own that hops over its channels without a remote too. Its DJI service is stopped and the module put to sleep the way
  DJI leaves it with the goggles off: its radio off, its clock on. The goggles have no clock of their own and take the
  time from this one at the next start. A module that does not answer is held in reset instead; its clock then stands
  still, and goggles switched off in analog start with the time they had when analog started. Leaving analog starts the
  service, which wakes the module and sets it up again. After a killed service the next one does; if the modded UI is
  gone as well, a power cycle does. Held in reset, the module was measured silent; asleep, not yet. In the first minute
  after the goggles' start it stays on, as DJI's updater asks it for its version then. During analog a remote has no
  link over it and cannot be paired. Goggles in ham mode have the country's 2.4 GHz channels after analog until an O4
  aircraft links.
- **O4 gets its own radio back.** The channel table is changed only while analog is on: every way out of analog restarts
  the radio with DJI's firmware and tables. If the service and the modded UI are both killed at once, a power cycle does.
- **DJI's radio firmware stays as it is.** The hook is only ever in the radio's RAM and is loaded anew each time analog
  starts. With the mod installed and boot start on, the goggles come back in the mode used last, analog included.
- **Known firmware only.** The UI's build number, every pointer that is replaced, and the radio firmware's words that
  are about to change are compared first. If one differs, it is left alone.
- **The panel gets its timing back.** Analog changes its blanking only, for 59.94 or 50 Hz, with DJI's own calls, and goes back to
  the mode it found when the picture ends. A timing of one's own must not stay: DJI's player would bring the panel to a standstill after a
  video. After a crash it stays until the picture begins and ends again, or a power cycle.
- **Tangzlol-FPV Mod 0.3.5 to 0.3.8 are built with three flags of this fork** (`mod.json`), after RAM test flights of
  0.3.4 and its test builds on 2026-12-18 (0.3.8 on upstream's v0.7.0: one NTSC flight on goggles, 2026-12-21):
  - `TZ_CLOCK_FOLLOW=1` ([view/trim.c](view/trim.c)): the panel's clock follows the camera as in upstream (next bullet).
    0.3.4 was made without it.
  - `TZ_HOLD_NOISY_LINES=1` ([view/fm_cvbs_demod.c](view/fm_cvbs_demod.c)): every line with noise counts as torn, as in
    0.3.3, and [view/picture.c](view/picture.c) shows the line from the frame before in its place for up to two frames, also
    where the line's blanking is clean (Hold lost lines adds the lines lost from end to end). A bright sky from a
    transmitter that deviates far may then show strips a frame old again (why upstream changed it). `test/torn_test.c`
    checks upstream's rule, the default, and fails with this flag.
  - `TZ_NO_HEADBAND=1` ([view/view.c](view/view.c)): the radio is always told to keep both switches on the fold-out
    antennas, as in 0.3.3, so it takes no looks at the headband's. What this README says of the headband elsewhere is
    upstream's.
- **The panel's clock gets its rate back.** While a picture is shown, the fraction of the PLL behind the panel's pixel clock
  is written directly, by at most 250 millionths (100 before 0.3.8): the kernel has no call for it and never changes it after boot. The DSI
  link's reference, the front camera's clock and the second display path come from the same PLL and move with it. It is
  written only where the device tree names the known PLL, marks its rate as one the kernel leaves alone, and its
  registers read as its own rate, or as what a run that was killed may have left of it. While it follows, it moves by
  10 millionths a refresh at most (one before 0.3.8); it is put back in one step: by the picture when it ends, by the service after a
  picture that died or was killed and on every way back to digital. After a killed service it stays, within those 250
  millionths, until the next picture starts, or a power cycle; so it does where the service cannot reach it, which it says
  in its log.
- **The goggles' date comes back after analog where the 2.4 GHz module had to be held in reset (Tangzlol-FPV Mod 0.3.7,
  narrowed in 0.3.8).** The Goggles 3 have no RTC: `dji_sys` keeps the time in the 2.4 GHz module and reads it back at
  boot. Since upstream's v0.7.0 the module is put to sleep for analog, and its clock runs on (measured upstream, PR #26);
  only where it is not heard or does not go to sleep is it held in reset as before, and its time lost. Then, and only
  then, the service marks the date as lost before the reset (`date.pending` in the mod's data folder, a new token each
  time, kept across boots); after leaving analog a detached `analog_view set-date --wait` waits for DJI's agent, sends
  DJI's own set-date message (`sys_event_set_date`, 00/4a, through `duss_shell` and the agent's channel 0x0e03) with the
  system's time and zone (whole hours: the goggles drop the rest), reads the clock back, and clears the mark if it is
  still the one it found ([view/dclock.c](view/dclock.c), ported from dmitrii-galantsev's
  [tinkerglass-mod-clock](https://github.com/dmitrii-galantsev/tinkerglass-mod-clock); the outcome in `date.status`).
  A mark left by 0.3.7 is set the same way at the next way out of analog. One set runs at a time (`date.lock`);
  `duss_shell`'s shared config is put back and its new flock files removed, also when tgd stops it. A session that stops
  while analog is on (tgd stop, uninstall, power-off) sets nothing: the mark waits for the next way out of analog or the
  web. A power cut in the middle of a set can leave `duss_shell`'s config as the set wrote it. The reset path and the set
  are **not yet tested on the goggles**.
- No writes to `/system`, `/vendor` or any partition.

## Build and test

```sh
./tg dev build --only=analog
npx tsx --test mods/analog/test/*.test.ts      # rows, list, entry, service, picture, panel, antennas, gain
./tg dev push --mods=analog                    # RAM install; a reboot undoes it
./tg logs --mod=analog                         # expect "installed: ANALOG added to Select Aircraft"
```

On the goggles `bin/analog_view -f 5843` shows a channel and prints its statistics every 2 s (leave analog first);
`analog_view load <hook>` and `analog_view stock` restart the radio with the hook or without.

### Recording the radio's frames (Tangzlol-FPV Mod)

For work on the reception on a PC: the frames as the radio sends them, one after another in a file
([view/iqrec.h](view/iqrec.h)), which `analog_view -r <file>` plays through the same code. Not a setting: it is asked
for once, by a file.

```sh
adb shell "echo 20 > /data/tinkerglass/data/analog/record_iq"      # the next picture records its first 20 s onto the SD card
adb shell "echo 20 /some/folder > /data/tinkerglass/data/analog/record_iq"   # into another folder, not one in /data
```

The request is taken away when the picture starts, so one request gives one file, `iq-<date>-<time>-<MHz>.iqp` (1 to
600 s). `radio.log` says where it went and, at its end, how long it is and how many frames were left out. By hand:
`bin/analog_view -f 5843 -t 20 -o <file>`.

- About 31 MB a second with all four antennas and `cp_offload` (123 MB/s without it, 15 MB/s with one antenna). The
  folder keeps 200 MB free; the file ends when that is reached. It goes to the SD card (`/mnt/media_rw/sdcard0`)
  and stays there until it is deleted (`adb pull` it, then `adb shell rm`). Nothing deletes a recording by itself.
- Not into `/data` (488 MB on the goggles tried), nor any folder in the filesystem the status file is in: a 5 s
  recording there was whole, but right after it the service took the picture for hung and killed it (the status was
  not written for 6 s; why is not proven). Such a request is refused, with a line in `radio.log`, and so is a folder
  that is memory (tmpfs), which the card's folder may be with no card in. Only the filesystem is compared: another
  partition of the goggles' own flash, or a folder that leads back into `/data`, is not caught, so name only the card.
- The radio's thread only copies a frame into 32 MB of memory, which the viewer keeps until it ends (the next
  channel change, or leaving analog); another thread writes the file. A card slower than
  the radio leaves frames out: their samples are in the next frame's `lost`, so a replay keeps its timing.
- The file has no gain for frames whose gain the radio did not choose itself, and no settings: `radio.log` has both.
- When the viewer is told to end while a recording runs, the screen and the radio are given back first and the
  file is finished after that; the service kills a viewer that takes 0.9 s, so such a file can be cut short.
- Tried on one pair of goggles (01.00.1600, 20 MHz, four antennas, no signal): 5 s onto the SD card, 146 MB, no
  frame left out, every frame in order; and 60 s of a good NTSC signal, 1761 MB, no frame left out, 100 % of
  the fields clear in `radio.log` while it ran. Not tried yet: a weak signal, PAL, and the goggles without a card.

On a PC, [test/iqreplay.c](test/iqreplay.c) plays such a file through the reception code as fast as it goes and prints,
second by second and in all, the fields, how many were clear, the noise and the lines on time, hashes of every
field's luma, chroma and line noise (the same file and settings give the same hashes, so a change that alters the
picture shows), and what the steps cost on that machine. It plays `IQ8_MRC4`, `IQ8X4`, `PHASE8` and `IQ44` frames. `-d <field> -o out.pgm` writes one field as a picture. It is not `analog_view`: the steps
from a frame to a field are written again there in one thread, over the viewer's own `iqlp.c`, `offset.c` and
`fm_cvbs_demod.c`; its times are the PC's and say nothing about the goggles' latency.

```sh
cc -O3 -std=gnu11 test/iqreplay.c view/iqlp.c view/offset.c view/mrc4.c view/null4.c -lm -o iqreplay && ./iqreplay file.iqp
```

`analog_view -r` read as many bytes as a frame has samples, which is right only for the one-byte formats; it takes the
payload's length from the format now.

## Signal alarm and finder (Tangzlol-FPV Mod)

Tried on the goggles on the bench by the Owner, who found both working (2026-12-22, no log read); **not flown**. Host-tested, the
sockets on Linux too.

The alarm goes by what the reception HUD shows, whether it is on the screen or not ([view/alarm.h](view/alarm.h)). It is armed by
three seconds of a good picture, so an empty channel is silent.

| | When | Beeps |
|---|---|---|
| weak | the HUD's amber for a second: the strongest antenna down to one bar for two seconds, or under 80 % of the lines on time | two short, again every 10 s |
| bad | the HUD's red for 0.6 s: under 60 % of the lines on time | three quick high ones, every 1.6 s, after 16 s every 5 s |
| lost | "No video signal"; with `block_others`, another pilot's picture too, as it is not ours (0.4.0-b3) | two long low ones, every 1.6 s for 5 s, then silence until the next good picture |

A better level counts after two seconds, so fading does not start an alarm anew each time. `radio.log`'s 10 s line counts the
alarms that sounded. Switching a transmitter off sounds like a lost picture:
bad for a moment, then lost. It is a help, not a guarantee.

The finder ([finder.c](finder.c)) is for a drone that is down with its battery connected: the quick bar's **Lost drone**. A card
shows the level of the tuned channel (smoothed over about half a second), the strongest so far, whether it is stronger or weaker than 2.4 s
ago, and the headset's left, middle and right antennas; a beep comes every 1.5 s at -88 dB and every 0.13 s at -28. OK
switches the sound, Left starts the strongest anew, Back closes. The alarm is silent meanwhile.

- It hears the channel, not the drone: another transmitter on it, or a strong one beside it, sounds the same. Without lines on time the
  beep is lower and the card says "A signal without a picture"; that needs -76 dB, as Wi-Fi and others came up to -60 dB
  without a picture in our logs. An empty channel measures -83 to -92 dB there.
- Many flight controllers can lower the transmitter's power when disarmed: then it is heard from less far.
- How much the sides tell about the direction is not measured. A body between the goggles and the drone takes more.

The programs send their beeps as datagrams (`run/analog/beep.sock`, [beep.h](beep.h)) to the UI process, where
[beeper.c](beeper.c) plays them with DJI's `BuzzerManager::playBack` as the Sounds mod does; its volume and Off apply where it is
on for all sounds. The finder gets the viewer's numbers through `run/analog/finder.sock`, five times a second.

## Another transmitter on the channel (Tangzlol-FPV Mod)

**Worked out in simulation. Not tried on goggles, not flown; off by default** (`block_others`, since 0.4.0-b1; the numbers are 0.4.0-b3's, whose code nobody from outside
has reviewed).

Four antennas combined by strength ([view/mrc4.c](view/mrc4.c)) give the picture of whoever is loudest, and with two about as
loud, nobody's. The same four weights can be chosen so that what the other transmitter puts on the four antennas adds up to
nothing. [view/null4.c](view/null4.c) finds them, 2048 samples (0.13 ms) at a time; [null4.h](view/null4.h) says how. The sum over the
samples stays mrc4.c's. The radio's hook, its loader and its second core are as they were: with the setting on, the viewer asks for the
four antennas' own samples, as with `cp_offload` off.

**How it knows which one is ours**: by where it was a moment ago, and by the lines of both cameras, which null4.c sees in the samples themselves. The decoder is not asked, and
`sync_flywheel` does not matter. Sixteen line syncs that follow each other, a line apart, are a camera. Its lines are then followed to a sample or two, as they come as evenly as its crystal
swings: on the one recording there is one can tell where they fall to 1.7 samples (0.1 us, rms; 99 % within 6) after 2.5 s without them, and to 18 (45) after 10 s
([lines.c, drift.py](../../docs/tangzlol/evidence/null4/)); null4.c counts on twice that. Where its fields begin tells two cameras apart whose lines fall together. A camera that is gone
is remembered for 40 s and known again by its lines and fields.

**What is nobody**: a burst, as it has no camera. A camera is known within some 3 ms in a picture, and within 11 ms at 3 dB over the noise (all four antennas together), where there is hardly one;
noise never was one. What has no such lines is nulled beside ours like anybody else, and is never taken for another pilot. Heard alone for 20 ms it counts as ours, until a camera comes.

| Which picture | |
|---|---|
| two on at the start, that is until our camera was seen for 60 ms in all | the stronger one is ours: so switch the setting on while your picture is clear |
| another one comes on | ours stays, up to it being 20 dB stronger in the simulation |
| ours gone, for less than a quarter of a second | snow, not the other one's picture; ours again within some 10 ms when it is back |
| ours gone for longer | the other one's from a quarter of a second on, and as it is not ours the reception HUD says NO SIG and the signal alarm sounds. Ours again within some 10 ms when it is back, however long that took (tried to 30 s) and also when it was switched on anew. With the other one 15 dB stronger or more, now and then only when that one is gone |
| the other one came on only while ours was gone | nobody can tell whose picture that is, and it counts as ours. Ours is known again when its camera ran on, for up to 40 s, after some 60 ms. **Switched on anew, as after a battery change, it is not: the other one's picture stays**, or comes back when the other one was off meanwhile and is on again within 40 s. Then choose again |
| to choose again | the setting off for two seconds and on again with our drone near the goggles, or the channel chosen again. On the ground: with `cp_offload` on, as it is by default, the picture starts again each time and is gone for about a second |
| something blocks ours, and only an echo is left | the echo's picture at once; when it came 2 km further or more, after a quarter of a second at the most. When that happens within some 15 ms after another one came on, it can be the other one's until the direct path is free again |

**Before every take-off with somebody else on the channel: choose again**, also when the right picture came by itself. When the other pilot switched on while ours was off, null4.c has the two names mixed up. Ours
may still show, as whenever the other one is silent (then with NO SIG over a clear picture), and is gone as soon as the other one is on the air again.

**The simulation** has two stretches of a real NTSC signal (60 s from the goggles on 2026-12-15, with the Wi-Fi of the room in it) as
the two transmitters, four antennas with places of their own, movement, noise and 8 bits, and then the mod's own null4.c, mrc4.c, iqlp.c and decoder. Fields
that are ours, over 16 runs of 0.9 s or more each with random places (criteria, all tables and seeds in `docs/tangzlol/evidence/null4/`):

| ours against the other one | by strength | nulled (worst run) | dB of ours over all else (median), before and after |
|---|---|---|---|
| nobody else there | 100 % | 100 % (100) | 25.0, 25.1 |
| 10 dB stronger, 10 m/s, some reflections | 99.4 % | 100 % (100) | 16.5, 23.0 |
| as strong, standing still | 37 % | 100 % (100) | 2.3, 23.6 |
| as strong, 10 m/s among many reflections | 2.7 % | 100 % (100) | 2.1, 22.9 |
| as strong, 26 m/s among many reflections | 0.5 % | 100 % (100) | 2.0, 20.1 |
| 10 dB weaker, 10 m/s among many reflections | 0 % | 100 % (100) | -14.4, 21.6 |
| 20 dB weaker, some reflections | 0 % | 99.4 % (94) | -23.6, 17.9 |
| as strong, both weak: 6 dB an antenna | 9.9 % | 99.6 % (96) | 1.7, 10.4 |
| as strong, and a third one 6 dB weaker | 6.5 % | 98.6 % (91) | 1.5, 21.0 |
| 6 dB stronger, both on at the start | 83.7 % | 98.7 % (99) | 11.0, 22.6 |
| as strong, its lines and fields run past ours, among many reflections | 5.6 % | 98.9 % (96) | 0.5, 22.6 |
| ours gone for 0.5 s, after that | 3.3 % | 100 % (100) | 0.7, 22.3 |
| gone for 5 s, among many reflections, after that | 3.2 % | 100 % (100) | 1.4, 22.7 |
| gone for 0.5 s and switched on anew, the same | 0.2 % | 99.9 % (98) | 0.5, 22.1 |
| gone for 2.5 s and switched on anew, the same | 0 % | 98.5 % (94) | -0.3, 19.2 |
| gone for 5 s and switched on anew, the same | 2.1 % | 100 % (100) | 1.4, 22.7 |
| gone for 12 s and switched on anew, with bursts | 0 % | 100 % (100) | -2.1, 22.0 |
| nobody, weak: -3 dB an antenna | 73 % | 94.5 % (89) | 2.5, 3.1 |
| nobody, but bursts 10 dB stronger, a fifth of the time | 1.4 % | 99.9 % (98) | 23.3, 24.4 |
| nobody, bursts as strong, ours gone for 3.8 s and switched on anew | 85.6 % | 98.9 % (99) | 23.9, 24.3 |
| the same, bursts 10 dB stronger | 0.7 % | 98.6 % (97) | 22.7, 24.0 |

**Harder than any flight**: two.c, solo.c and echo.c in the same folder make up flights of 3 to 30 s from random events every second or so: either one off and on, its camera switched on anew, bursts, samples missing,
gain steps, fades, echoes. How much of the time in which the best four weights would have had a picture it was not ours, on the same flights with the setting off, with 0.4.0-b2 and with this version:

| | setting off | 0.4.0-b2 | 0.4.0-b3 |
|---|---|---|---|
| another pilot comes and goes (192 flights) | 44.7 % | 18.7 % | 3.2 % |
| nobody else, echoes that are blocked and come back (198) | 5.6 % | 2.43 % | 0.14 % |
| the same with another pilot (202) | 22.6 % | 5.88 % | 1.06 % |
| nobody else but bursts (160) | 8.5 % | 0.91 % | 0.07 % |

90 % of what is left of the first row is of one kind: the other one had come on while ours was off, as in the table above. The code cannot do better there, but the pilot can.

**With nobody else there** an echo is another place too, and what nulls a transmitter nulls it. In the simulation an echo as strong as the direct path, 0.1 or 0.3 us
late, left the sum by strength 9.4 and 6.2 dB of the 25 there are without one, and the nulled one 21.2 and 21.8. In 18 cases of a pilot who is alone (`results_alone`: strong echoes, fast fades,
weak, clipped, receivers unlike each other, bursts, the drone gone for seconds and switched on anew) the setting cost none of the fields. Receivers 40 ns unlike each other
cost 1.2 dB in the worst tenth of the time.

What the simulation cannot say: how alike the goggles' four receivers are (their differences limit how deep a null gets), how they bear a strong transmitter close by, the load, and a flight. PAL cameras were tried in made-up
signals only, and behaved as NTSC's.
Two transmitters in one direction with no reflections cannot be told apart by any weights.

**The cost** on the goggles, estimated from the machine code and from run times on a PC, not measured there: about 2 % of the four cores alone and 4 to 5 % with another one or with bursts, if they run at 1.8 GHz, which is a guess, on top of combining on the goggles at all, which left them 15 % idle instead
of 33 (upstream's measurement, see [How it works](#how-it-works)). Samples may be lost, and rows come late, when they do not keep up: `radio.log` has both.

`radio.log`'s 10 s line then says how much of the time something else was heard beside ours and how strong against it (another transmitter, but also a burst of Wi-Fi or a strong echo of ours), how much of it ours was
silent, how often the names were changed, how much of it another pilot's picture was shown, and the longest stretch without ours. "Ours" is who null4.c takes for ours: when it has the wrong one, the line does not tell.

**Trying it out**, in this order:

1. The setting *off*: the picture, the HUD and `radio.log` (lost samples, late rows) as with the version before.
2. *One* strong transmitter on, the setting on, for more than five minutes (the sample counter comes round after 280 s). `radio.log`: nothing lost, no more rows late than with it off,
   "ours silent" and "the other shown" near 0 %; "another one" need not be, as Wi-Fi and echoes count. Then a recording of two seconds (`record_iq`, above): it holds the four antennas' own samples, 123 MB/s, so the
   card gets some hundred ms without a gap and pieces after that. `iqreplay` prints how strong the antennas are (well under 127, or it is clipped), how much lies beside the transmitter, and the noise. 20 dB or more under it is
   what the simulation counts on; near 10, nulls will be shallow, and the receivers are unlike each other. The setting off and on, `cp_offload` and
   `channel_filter` off and on.
3. Still one: walk away until the picture breaks up, once with the setting on and once with it off; next to a 5.8 GHz access point, the drone off for half a second,
   for four and for twelve, and on again; close to a wall or metal.
4. On the ground still: a second transmitter on the same channel, low power, some metres away and in another direction. The same recording played with `-x 0` and `-x 1` is the
   comparison, `radio.log` has the load. Ours first; both at the start; ours off for some seconds and on again: NO SIG and the alarm while the other one's picture is there; the other one switched on only while ours is off, then the
   setting off for two seconds and on.
5. Only then a flight, alone on the channel at first, low, close and over open ground, the reception HUD and the signal alarm on. The setting stays as it was at take-off: to change it is to be without a picture for about a
   second. `radio.log` after it, before anybody else is on the channel in the air.

## Brightness, contrast and colour (Tangzlol-FPV Mod)

Tried on the goggles on the bench (2026-12-22, `radio.log` and `picture.conf` read after it), **not flown**; host-tested
([test/tone_test.c](test/tone_test.c)). With the settings, the bar and DJI's recorder all in use, 13 of 3582 clear fields had rows late for the
panel, by 0.5 ms at most (0.15 % of the fields in the flight of 2026-12-21, without them); what the settings' own share is was not taken apart.

The quick bar's **Picture** opens a page in its place over the live picture ([adjust.c](adjust.c)): the camera (1 to 4, a set of values each; the goggles
cannot tell cameras apart, so it is chosen here), brightness, contrast and colour from -10 to +10, and Reset for the camera in use. The
values are the picture's, not DJI's: O4 is not touched.

- Brightness: 5 codes of 255 a step. Contrast: 5 % a step about the middle grey, 0.5 to 1.5. Colour: none at -10, about 1.9 times at +10.
- They are applied to the decoder's 640-pixel lines ([view/picture.c](view/picture.c), `field_tone`), after the filters, which go by the noise in
  the decoder's own levels, and before the picture is scaled. With all three at 0 nothing is done and the picture is the same bit for bit.
  Otherwise it is some 13 instructions for 8 pixels of luma by the compiled code; the time on the goggles is not measured.
- The flight controller's OSD is in the picture and changes with it. The levels its text is found by move along, so it is placed as before; where
  white is driven to its end, more of the picture can pass for text.
- A change goes to the viewer as a datagram (`run/analog/picture.sock`, taken by the HUD's thread) and holds from the next field on. `picture.conf`
  in the analog dir keeps all of it, written by a thread of its own 1.5 s after the last change, or, if that has not happened or has failed, once the bar is off the
  screen; the viewer reads it when a picture starts.
- DJI's recorder records the panel, so recordings have it too.

### The quick bar's speed

In 0.3.9-b2 the finder and the picture's settings were programs of their own: from OK in the bar to the next card it took 0.47 to 0.54 s, of which
0.27 to 0.37 s went by between a card's last key and its end, with the card still on the screen (the goggles' `tinkerglass.log`,
2026-12-22; that most of it is the kernel giving back the grabbed buttons is inferred). Since 0.3.9-b3 they are pages in the bar's own card
([pages.h](pages.h)), the toolkit takes a card off the screen before it closes the rest (`device/lib/ui/ui.c`), a key draws only the tiles that
change ([test/pages_test.c](test/pages_test.c): the same pixels), and the bar's program runs at nice -10. Not timed on the goggles yet.

## Reception HUD

Antennas with their bars, channel, signal level and goggles battery (`view/hud.c`, drawn by `view/g3_analog_hud.h`).
core.display shows it as its overlay card, so it takes no button and hides under DJI's menus, dialogs and the quick bar;
DJI's recorder records the UI, so it is in recordings. A thread of the viewer at normal priority looks five times a second,
redraws only when something shown changed and publishes only the changed pixels. It takes no lock of the picture's threads.
Settings > Analog FPV: Reception HUD (`Center`, `Right`, `Left`, `Off`), HUD position (`Top`, `Middle`, `Bottom`) and HUD
size; a change shows within a second.

- Place: `Center` (default) draws a slim single-row pill at the top, or at the bottom with `Bottom`; `Right` and `Left` sit in
  the black bar beside a 4:3 picture at Top, Middle, or Bottom, clear of the flight controller's OSD (over a 16:9 picture they
  draw a compact strip). In the right bar they keep clear of DJI's recording time and of "No video signal"; at the bottom a
  message of DJI's during a picture still covers the same place.
- Battery: the goggles' battery percentage and charging indicator are read from `dji_sys`'s blackbox log every 2 s (`--%`
  after about 14 s without a new report). DJI's own icon is hidden only while the HUD is on the screen and has a value
  (`hud_battery` in analog.status, core.display's `overlay_shown`).
- Antennas: those in use are lit. A2 and A3 become H2 and H3 while that receiver is on its antenna in the headband, and the
  icon lights that half of the band over the goggles instead of the fold-out antenna. With all four combined each has the bars of its own power; with two, both have the
  stronger one's, the only level known. 4/3/2/1 bars from -55/-65/-75/-85 dB.
- Colour: how well the picture holds, from the lines whose sync came on time in the last second: green (cyan with one
  antenna) from about 80 %, amber from about 60 %, red below and on NO SIG (`video` in analog.status, where the bars are
  hidden). Amber too when the strongest antenna has been down to one bar for about two seconds, before the picture fails.
  Not the measured noise.
- Level: `signal_db`, the frames' peak less the gain: dB, not an RSSI.
- The dump engine's mask bits 0..3 are R0 R1 A2 A3 (AnalG3N's names): R0 and R1 are the crossed pair in the middle of
  the headset, A2 the left and A3 the right of the antennas that fold out (covered by hand, 2026-12-13).

## Credits

The order does not mean roles; everyone here made the mod better.

- [MacieGx](https://github.com/MacieGx): the first version of the mod, combining the four antennas, gain control, picture sync, recording
- [yi5](https://github.com/0x796935) (0x796935): antenna combining on the radio's CP core, the reception HUD, the Native 2x picture, the click filter's threshold
- [LAP87](https://github.com/LAP87): [OpenDJI](https://github.com/LAP87/OpenDJI), where the receive hook, its loader, the sample format and the video decoder come from
- [dmitrii-galantsev](https://github.com/dmitrii-galantsev): weak NTSC colour, a faster scaler, the channel page in the console, leaving analog without DJI's dialog; in this fork, the way to set the goggles' date that `view/dclock.c` ports from his [tinkerglass-mod-clock](https://github.com/dmitrii-galantsev/tinkerglass-mod-clock) (AGPL-3.0-or-later)
- [IIIEBA](https://github.com/IIIEBA): the quick bar
- [FLORIANSV35](https://github.com/FLORIANSV35): button sounds on the quick bar, the smoothed antenna power behind the HUD's bars
- [Zuim](https://github.com/zuim): the display code, from PC Display; working together with Aircraft list; the channel list from the Status menu
- [stv0g](https://github.com/stv0g): key hints drawn as keycaps, safer file writing
- [FelipeCris](https://github.com/FelipeCris): proposed automatic colour control, PAL line averaging and the strided input in OpenDJI PR 6; written anew here

- [kalabayevaltair](https://github.com/kalabayevaltair): Live Spectrum, the continuous frequency sweep in Search

Tangzlol-FPV Mod 0.3.8 (our own version numbers) is upstream's [v0.7.0](https://github.com/tinkerglass-org/tinkerglass-mod-analog/releases/tag/v0.7.0)
with this fork's changes: Thai on the goggles, the raw I/Q recorder, the viewer's latency figures in `radio.log`, noisy
lines held, the headband's antennas left unused and the goggles' date set again where the 2.4 GHz module was held in reset.

Thank you also to everyone who tested the mod, reported problems and shared ideas.

The receive hook, the sample format and the video decoder (`hook/`, `view/iq_pack.h`, `view/fm_cvbs_demod.*`) and the
way to load the hook into the radio (`view/load.c`) come from [OpenDJI](https://github.com/LAP87/OpenDJI) by LAP87 and
contributors, under the MIT licence ([view/LICENSE.OpenDJI](view/LICENSE.OpenDJI)). Thank you!

The click filter's threshold comes from [OpenDJI PR 15](https://github.com/LAP87/OpenDJI/pull/15) by 0x796935.

The reception HUD's renderer (`view/g3_analog_hud.h`) is from [AnalG3N](https://codeberg.org/yi5/AnalG3N) by yi5, here
under this repository's AGPL-3.0-or-later with the author's permission; its changes are listed in its header.

The display code (`view/screen.c`) is a reduced version of [PC Display](../pcdisplay)'s.
