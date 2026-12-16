# Bass Prism Pro (desktop)

<p align="center">
  <img src="docs/bass-prism-pro-desktop.png" alt="The Bass Prism Pro plugin window: a worn, rusty black pedal with INPUT and GATE knobs, LOW, MID and HIGH bands, crossover knobs, a 6-band EQ with sliders, EQ, CAB and LOW THRU buttons, a CAB IR SELECT button, an OUTPUT knob and a footswitch" width="720">
</p>

**Bass Prism Pro** by HLG Audio Labs: a three-band parallel distortion for bass, with an input stage,
noise gate, 6-band EQ and speaker cabinet loader, all in one pedal with its own hand-painted face.
A clean, compressed low band keeps the bottom end big and tight, while the mid and high bands are
driven into a smooth clipper for body and bite.

This repo holds the **desktop** versions of Bass Prism Pro:

| Your computer | Formats | Download |
|---|---|---|
| Windows 10/11, 64-bit | VST3, CLAP | `Bass-Prism-Pro-2.7.1-Setup.exe` installer, or a zip |
| macOS 10.13 or newer (Intel and Apple Silicon) | VST3, CLAP | `Bass-Prism-Pro-2.7.1.pkg` installer, or a zip |
| Linux, 64-bit | VST3, CLAP | zip |
| Windows, for **older 32-bit music programs** | VST2, VST3 (single file) | zip |

Mono in, mono out. Free and open source (MIT licence).

<p align="center">
  <a href="https://www.tone3000.com"><img src="docs/tone3000-logo.png" alt="TONE3000" width="300"></a>
</p>

**Cabinet IRs from [TONE3000](https://www.tone3000.com), right inside the pedal.** Click **CAB IR SELECT**,
then **Browse TONE3000**, sign in on [tone3000.com](https://www.tone3000.com) (free), pick any cabinet IR from a huge
library shared by players around the world, and it loads straight into the CAB section. No downloading,
unzipping or hunting through folders. [How it works](#cabinet-irs-from-tone3000).

- The MOD version (Dwarf, Duo, Duo X) lives in its own repo:
  [danimourinho/Bass-Prism-Pro](https://github.com/danimourinho/Bass-Prism-Pro).
- The free Bass Prism (without the Pro extras) is here:
  [danimourinho/bass-prism-desktop](https://github.com/danimourinho/bass-prism-desktop).
  Bass Prism Pro has its own name and IDs, so **you can install both** side by side.

## Contents

- [Same sound as the MOD version](#same-sound-as-the-mod-version)
- [Signal flow](#signal-flow)
- [Controls](#controls)
- [The pedal face](#the-pedal-face)
- [The Pro extras](#the-pro-extras)
- [The CAB section](#the-cab-section)
- [Cabinet IRs from TONE3000](#cabinet-irs-from-tone3000)
- [Download and install](#download-and-install)
- [Quick-start tips](#quick-start-tips)
- [Build it yourself](#build-it-yourself)

## Same sound as the MOD version

The sound engine is copied from the MOD version (2.7), unchanged. The only desktop changes are in how the
cabinet file is opened, so file and folder names with accents work on every system.

Every build runs a sound check (`tests/check-sound.sh`): it builds the MOD version from its recipe on the same
computer, plays the same test audio with the same knob moves through the MOD version and the desktop version,
and compares the outputs **sample by sample**, at 44.1, 48 and 96 kHz. The build fails if a single sample is
different. The test has 26 scenes, covering every control: the three bands, the splits, Feed, the mutes, Input
at -48, -24, 0 and +12 dB, the gate at -96, -60, -20 and 0 dB, Output at -48, -12, 0 and +12 dB, the EQ (on, off, all up, all down, mixed), the cabinet
(loaded, switched off, Low through it, changed while playing), Bypass, and everything moving at once.
It runs on Windows (64 and 32-bit, including the VST2), macOS and Linux.

## Signal flow

1. **Input** gain
2. The three bands in parallel: **Low** (clean, compressed), **Mid** and **High** (distorted)
3. **Cabinet IR** on the Mid and High bands (and on Low too with LOW THRU CAB)
4. **EQ**
5. **Gate**
6. **Output** and the soft ceiling

The gate listens to your clean input after the Input knob, so it follows your playing, not the distortion.

## Controls

<p align="center">
  <img src="docs/bass-prism-pro-controls.png" alt="The pedal face with a numbered badge next to each control" width="720">
</p>

| # | Control | Range | Default | What it does |
|---|---|---|---|---|
| 1 | **Feed** | DI / PRE-DRIVEN | DI | The small slide switch under INPUT. DI is for a clean bass, PRE-DRIVEN for a signal that is already distorted. |
| 2 | **Input** | -48 to +12 dB | 0 dB | Level going into the whole pedal. |
| 3 | **Gate ON** | on / off | off | Turns the noise gate on (the button lights up). |
| 4 | **Gate** threshold | -96 to 0 dB | -60 dB | Below this input level the sound is faded out. |
| 5 | **Low Comp** | 0 to 100 % | 50 % | How much the clean low band is compressed. |
| 6 | **Low Mute** (M) | on / off | off | Mutes the low band (the M glows red). |
| 7 | **Low Level** | -48 to 0 dB | -12 dB | Volume of the low band. |
| 8 | **Mid Drive** | 0 to 100 % | 50 % | How hard the mid band is distorted. |
| 9 | **Mid Mute** (M) | on / off | off | Mutes the mid band (the M glows yellow). |
| 10 | **Mid Level** | -48 to 0 dB | -12 dB | Volume of the mid band. |
| 11 | **High Drive** | 0 to 100 % | 50 % | How hard the high band is distorted. |
| 12 | **High Mute** (M) | on / off | off | Mutes the high band (the M glows blue). |
| 13 | **High Level** | -48 to 0 dB | -12 dB | Volume of the high band. |
| 14 | **Low/Mid Split** | 70 to 400 Hz | 200 Hz | Where the low band ends and the mid band starts. |
| 15 | **Mid/High Split** | 100 to 2000 Hz | 800 Hz | Where the mid band ends and the high band starts. |
| 16 | **EQ ON** | on / off | off | Turns the 6-band EQ on (red light). |
| 17 | **EQ sliders** | -12 to +12 dB each | 0 dB | 100 Hz, 250 Hz, 500 Hz, 1 kHz, 1.5 kHz, 5 kHz. |
| 18 | **CAB ON** | on / off | on | Turns the cabinet IR on or off (yellow light). Does nothing until an IR is loaded. |
| 19 | **LOW THRU CAB** | on / off | off | Off: only Mid and High go through the cabinet. On: all three bands do (blue light). |
| 20 | **CAB IR SELECT** | a .wav file | none | Opens the menu of cabinet impulse responses (IRs). The name of the loaded one is shown under the button. |
| 21 | **Output** | -48 to +12 dB | 0 dB | Master volume. 0 dB is neutral. |
| 22 | **ON / OFF** footswitch | on / off | on | Bypass: passes your dry signal straight through. The blue light is on when the pedal is working. |

In your music program's automation list the controls have the same names (Input Gain, Gate, Gate Threshold,
Low Comp, ... EQ 100 Hz ... EQ 5 kHz, Cab, Low thru Cab, Output, Bypass). Projects and automation remember
them by number, and that order will never change in future versions.

## The pedal face

The plugin window shows the same hand-painted pedal as the MOD version.

<p align="center">
  <img src="docs/bass-prism-pro-desktop-in-use.png" alt="The pedal in use: EQ and gate switched on, sliders moved, and the mouse on the Mid Drive knob showing 64 %" width="720">
</p>

- **Knobs:** drag up or down to turn. Hold **Shift** (or Ctrl) for fine moves. The mouse wheel works too.
  The split knobs move on a musical (logarithmic) scale.
- **EQ sliders:** drag up or down; the slider follows the mouse. Shift, the wheel and double-click work too.
- **See the number:** put the mouse on a knob or slider and its value appears in a small box under it
  (for example `64 %`, `-12.0 dB`, `+3.0 dB`, `250 Hz`). It stays while you move it.
- **Type a number:** click a knob or slider without moving the mouse, type, and press **Enter**
  (or click anywhere else). **Esc** cancels. Numbers outside the range are kept inside it.
  For the Levels and the Gate, "6" means -6 dB. A comma works as a dot.
- **Back to the default:** double-click a knob or slider.
- **Buttons** (Feed, Gate ON, the three M buttons, EQ ON, CAB ON, LOW THRU CAB): click to switch.
  The Feed switch also reacts to clicks on the words DI and PRE-DRIVEN.
- **Footswitch:** click to bypass. It looks pressed while you hold the mouse button.
- **Resize:** drag the window corner. The pedal keeps its shape and stays sharp on high-resolution screens.
  It opens at 864 x 608.

## The Pro extras

### Input

Sets the level going into the pedal, from -48 to +12 dB, before everything else.
The Mid and High bands are distortion, so they are already pushed as far as they go: more input makes them
sustain a little longer but hardly louder. The Low band is clean, so it follows the Input knob directly.
Turning Input up therefore mostly makes the low end bigger. Use **Output** to make the whole sound louder,
and **Mid/High Drive** for more grit.

### Noise gate

Press **ON** under the GATE knob, then turn the knob until the noise between notes disappears but your notes
still ring out.

- It listens to your clean input, so it follows your playing, not the distortion noise.
- It opens in about 1 ms, stays open 50 ms after you stop, then fades out smoothly. It closes 6 dB below
  where it opens, so it does not chatter on fading notes.
- With the gate off, it does not touch the sound at all.

### 6-band EQ

Shapes the final tone after the bands are mixed (and after the cabinet).

- **100 Hz** low shelf, **250 Hz, 500 Hz, 1 kHz, 1.5 kHz** bells, **5 kHz** high shelf. Each from -12 to +12 dB.
- **EQ ON** (red light) switches the whole EQ in and out, so you can compare quickly. Changes glide over about
  50 ms, so there are no clicks.
- With EQ off, or every slider at 0, the EQ is skipped completely.

## The CAB section

<p align="center">
  <img src="docs/cab-ir-menu.png" alt="The CAB IR SELECT menu open above the button: a list of IRs (an own file, and a TONE3000 IR with its tone's name on the right), then Browse your files and Browse TONE3000 with the T3K mark" width="720">
  <br><em>The CAB IR SELECT menu (example IRs).</em>
</p>

- Click **CAB IR SELECT** to open its menu (the mouse wheel scrolls a long list):
  - the **list of IRs you already have**: click one to load it;
  - **Browse your files**: pick a speaker cabinet impulse response (a `.wav` file) from your computer. Bass Prism
    Pro keeps a copy, so it stays in the list;
  - **Browse TONE3000**: pick one online, see [Cabinet IRs from TONE3000](#cabinet-irs-from-tone3000).
- The name of the loaded IR appears under the button ("no IR loaded" when there is none). **Right-click** the
  button, or the name, to take the cabinet out.
- Your own IRs are in this folder. Put `.wav` files there yourself to add many at once, or delete the ones you no
  longer want:
  - Windows: `%APPDATA%\HLG Audio Labs\Bass Prism Pro\IRs\`
  - macOS: `~/Library/Application Support/HLG Audio Labs/Bass Prism Pro/IRs/`
  - Linux: `~/.local/share/hlg-audio-labs/bass-prism-pro/IRs/`
- By default only the Mid and High bands go through the cabinet, so the low end stays clean and tight.
  Turn on **LOW THRU CAB** to send all three bands through it.
- Loudness is matched automatically, so changing files does not make the volume jump. No added latency,
  and switching or changing files while playing uses a short fade, so there are no clicks.
- Most WAV files work: 8, 16, 24 or 32-bit, 32 or 64-bit float, mono or stereo (the first channel is used),
  at any common sample rate. The first 2048 samples are used (about 43 ms at 48 kHz).
- With no file loaded, or with CAB ON off, the cabinet is skipped completely.
- Your project remembers *where* the IR is, not the file itself. Files you pick are copied to the folder above, so
  moving the original does no harm. If the IR is missing, the pedal shows "IR file not found" and plays without a
  cabinet. If the file is not a WAV file, it shows "IR not loaded".
  Folder and file names with accents (for example `C:\Users\José\IRs`) work on every system.

## Cabinet IRs from TONE3000

<p align="center">
  <a href="https://www.tone3000.com"><img src="docs/tone3000-logo.png" alt="TONE3000" width="260"></a>
</p>

[TONE3000](https://www.tone3000.com) is a free online library of tones made and shared by players: amps,
pedals and thousands of speaker cabinet IRs. Bass Prism Pro is connected to it, so you can try a new cabinet
in seconds without leaving your music program.

<p align="center">
  <img src="docs/tone3000-loaded.png" alt="The pedal with a cabinet IR from TONE3000 loaded: next to the footswitch a block with the tone's picture, its name, Cab and IR, the creator, and the T3K mark" width="720">
  <br><em>A cabinet IR from TONE3000 loaded in the pedal (example tone).</em>
</p>

1. Click **CAB IR SELECT**, then **Browse TONE3000**.
2. The first time, a welcome window explains the TONE3000 link. Click **Continue**.
3. Your web browser opens TONE3000, showing cabinet IRs only. Sign in (free: type your email and the
   6-digit code TONE3000 sends you), then browse, listen and pick a cabinet.
4. Your browser asks to open **Bass Prism Pro Link**: allow it (you can tick "always allow").
5. The IR downloads and loads into the CAB section. The block next to the footswitch shows the tone's picture,
   name, kind, creator and the T3K mark, and the IR joins the list in the menu. The block fades out 5 seconds after
   the mouse leaves it. Point at its place to see it again.

<p align="center">
  <img src="docs/tone3000-details.png" alt="The tone details window: TONE3000 logo, the tone picture, its name, Cab and IR, the creator, the licence, the description, a MODEL list of every IR in the tone, and the buttons View on TONE3000, Browse TONE3000 and Sign out" width="720">
  <br><em>The tone details window (example tone).</em>
</p>

- **Click the block** to see the tone's details: its creator, licence and description, and the **MODEL**
  list with every IR in that tone (many tones have several microphones or positions). Click one to switch.
  **View on TONE3000** opens the tone's page, **Browse TONE3000** picks another one, and **Sign out** forgets
  your TONE3000 sign-in on this computer.
- Your project remembers the IR, like any other cabinet file. The downloaded IRs are kept here:
  - Windows: `%APPDATA%\HLG Audio Labs\Bass Prism Pro\TONE3000\`
  - macOS: `~/Library/Application Support/HLG Audio Labs/Bass Prism Pro/TONE3000/`
  - Linux: `~/.local/share/hlg-audio-labs/bass-prism-pro/TONE3000/`
- Open the project on another computer and the block says **Not on this computer: click to get it**:
  one click (and a sign-in, if needed) downloads it again.
- **Bass Prism Pro Link** is the small helper that brings the sign-in back from your browser to the pedal.
  It comes inside the plugin, so it works with the installers and with the zip downloads: the pedal sets it up
  by itself the first time you click Browse TONE3000 (no administrator rights needed). Linux needs nothing.
- Only the IRs you pick are downloaded. Each IR stays the work of its creator, under the licence shown in the
  details window; please respect it. TONE3000 and the TONE3000 logo belong to TONE3000. Powered by TONE3000.

## The Feed switch: DI or PRE-DRIVEN

- **DI (default):** for a clean bass, or only clean effects before the pedal.
- **PRE-DRIVEN:** for a signal that is already distorted (a fuzz or drive pedal before Bass Prism Pro).
  The signal going into the Mid and High distortion is turned down by 12 dB and brought back up afterwards,
  so it doesn't get harsh and fizzy. The Low band is not affected.

## Download and install

Ready-made downloads are on the [**Releases**](https://github.com/danimourinho/Bass-Prism-Pro-Desktop/releases)
page. Every build is also on the [**Actions**](https://github.com/danimourinho/Bass-Prism-Pro-Desktop/actions)
page: open the newest green build and scroll down to **Artifacts** (you need to be signed in to GitHub).

**Windows (64-bit)**
1. Download `Bass-Prism-Pro-2.7.1-Setup.exe` (on the Actions page: **Bass-Prism-Pro-Windows-Installer**, then unzip it).
2. Close your music program and run the installer. It is not code-signed, so Windows may say
   "Windows protected your PC": click **More info**, then **Run anyway**.
3. It puts the VST3 (and, if you keep it ticked, the CLAP) in the standard plugin folders:
   `C:\Program Files\Common Files\VST3\` and `C:\Program Files\Common Files\CLAP\`, and sets up
   Bass Prism Pro Link for Browse TONE3000. On the **Plugin folders** page you can pick other folders, if your
   music program looks somewhere else. Updates remember your choice.
4. Open your music program, let it scan for new plugins, and put **Bass Prism Pro** (under HLG Audio Labs)
   on a mono bass track.
5. To remove it later, use Windows' *Add or remove programs*.

**macOS**
1. Download `Bass-Prism-Pro-2.7.1.pkg` (on the Actions page: **Bass-Prism-Pro-macOS-Installer**) and open it.
   It installs the VST3 (and, if you keep it ticked, the CLAP) into `/Library/Audio/Plug-Ins` for all users,
   and Bass Prism Pro Link (for Browse TONE3000) into `/Library/Application Support/HLG Audio Labs/Bass Prism Pro/`.
2. The installer is not notarised by Apple, so the first time macOS refuses to open it: click **Done**,
   open **System Settings > Privacy & Security**, scroll down and click **Open Anyway** next to the
   Bass Prism Pro message, then open the installer again. (On macOS 14 or older you can also right-click the
   installer and choose **Open**.)
3. To remove it later, delete `/Library/Audio/Plug-Ins/VST3/bass-prism-pro.vst3` and
   `/Library/Audio/Plug-Ins/CLAP/bass-prism-pro.clap` (and the folder
   `/Library/Application Support/HLG Audio Labs/Bass Prism Pro`).

**Linux (64-bit)**: download the Linux zip. Copy `bass-prism-pro.vst3` into `~/.vst3/` and, for CLAP hosts,
`bass-prism-pro.clap` into `~/.clap/`.

**Windows, 32-bit music programs** (older programs that cannot load 64-bit plugins): download the
**Windows-32bit** zip. It has a VST2 (`bass-prism-pro.dll`, the safest choice for older programs) and a
single-file VST3. Its `INSTALL.txt` has the steps. Note: 32-bit programs look for VST3 plugins in
`C:\Program Files (x86)\Common Files\VST3\`, not in the 64-bit folder.

## Quick-start tips

1. Start with the defaults, then bring the bands in one at a time by raising each Level.
2. Set the splits to match your bass: a lower Low/Mid split keeps more of the body in the clean low band.
3. Use Low Comp for weight and sustain, and Mid and High Drive for aggression.
4. Load a cabinet IR and keep LOW THRU CAB off for the tightest low end.
5. Turn the gate on and raise the threshold until the noise between notes is gone.
6. Finish with the EQ, then set the final volume with Output.

## Build it yourself

You need git, make, a C++ compiler and Python 3. On Linux also the OpenGL and X11 headers
(`sudo apt-get install libgl1-mesa-dev libx11-dev libxext-dev libxrandr-dev libxcursor-dev`).

```
git clone --recursive https://github.com/danimourinho/Bass-Prism-Pro-Desktop.git
cd Bass-Prism-Pro-Desktop
make                      # VST3 and CLAP appear in bin/
make check                # sound check against the MOD version (Linux: make check TEST_LIBS=-ldl)
make TARGETS="vst2 vst3"  # what the 32-bit Windows build makes
```

How it is put together:

| Folder | What is in it |
|---|---|
| `plugins/bass-prism-pro/` | The sound engine (`BassPrismPlugin.cpp`, from the MOD version), the pedal face (`BassPrismProUI.cpp`), the TONE3000 link (`T3KLink.cpp`) and the control list (`DistrhoPluginInfo.h`) |
| `tools/bass-prism-link/` | Bass Prism Pro Link, the small Windows and Mac helper that brings TONE3000 sign-ins back from the browser |
| `art/` | The MOD face pictures and the font (`scripts/make-art.py` packs them into the plugin), and the official TONE3000 logos in `art/tone3000/` (`scripts/make-t3k-art.py`) |
| `tests/` | The sound check |
| `scripts/` | Packaging, the Windows (Inno Setup) and Mac (.pkg) installers, and `unpack-mod-recipe.py`, which unpacks the MOD recipe into normal files |
| `.github/workflows/build.yml` | Builds, tests and packages every version on GitHub |
| `dpf/` | [DPF](https://github.com/DISTRHO/DPF), the plugin framework |

## Licence

MIT, see [LICENSE](LICENSE). Free for everyone.
Built with [DPF](https://github.com/DISTRHO/DPF) (ISC licence), which includes NanoVG and Pugl.
The file name under CAB IR SELECT uses the Barlow Semi Condensed font (SIL Open Font Licence).
The TONE3000 logo and T3K mark are TONE3000's, used as TONE3000 asks for apps connected to it; they are not
covered by the MIT licence. The TONE3000 link uses the curl program that comes with Windows 10/11, macOS and Linux.
All these notices are in [THIRD-PARTY.txt](THIRD-PARTY.txt), which comes with every download.
