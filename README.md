![Fatal Error](docs/img/banner.png)

# Fatal Error — by ECHOSCAPE

**16 one-knob distortions, from soft clip to total destruction, for MPC standalone, Windows and Linux.** Tap an
effect, turn up Mix, done. Or switch to **Link** and chain any of the 16. Every distortion is loudness-matched, so
turning it up adds dirt, not just volume. 32 factory presets.

Built with the Akai MPC Plugin SDK: original DSP and an original glitchy, vaporwave-style touchscreen.

## Download

**[Fatal Error 1.2.0 (zip)](releases/Fatal_Error_1.2.0.zip)**: all three formats, the artwork and the preset list.

| Format | File | For |
|---|---|---|
| MPC standalone | `MPC/ECHOSCAPE - VST - Fatal Error/` | MPC Live III, Live II, One, X, Key 37/61, Force… (arm32 + arm64) |
| Windows VST2 | `Windows VST2/Fatal Error.dll` | 64-bit Windows 10/11 hosts (Ableton Live, FL Studio, Reaper, MPC software…) |
| Linux CLAP | `Linux CLAP/Fatal Error.clap` | 64-bit Linux CLAP hosts (Bitwig, Reaper…) |

The MPC version has the touchscreen shown below. The Windows and Linux versions run the same sound engine and presets, but have
**no custom window**: your host shows its own controls for the parameters.

![The PICK page: 16 distortion tiles and the Mix dial](docs/img/fatal-error.png)

![The CHAIN page: all 16 amounts at once, laid out like the Q-Links](docs/img/fatal-error-chain.png)

🔊 **Listen:** [demo (MP3)](docs/audio/fatal-error-demo.mp3)

## How it works

- **PICK page:** tap an effect tile, then turn up **Mix** (the big dial).
- **Link mode:** tap **LINK** and every effect whose own amount is above 0% runs, chained in tile order (01 → 16). In
  Link mode the big dial edits the amount of whichever tile you tap, and a small LINK badge marks each tile in the chain.
- **CHAIN page** (second function key): all 16 amounts at once, laid out like the 4 × 4 Q-Links.
- **Q-Links:** on PICK, the top row is Effect, Mix, Mode and Output. On CHAIN, each Q-Link turns the effect tile next to it.
- Every effect is completely dry at 0%. Chaining several distortions stacks their level; trim with **Output**.

## Effects

| # | Effect | What it does |
|---|---|---|
| 01 | Soft Clip | smooth, rounded clipping |
| 02 | Hard Clip | flat-topped digital clipping |
| 03 | Tube | asymmetric tube drive with a mid push |
| 04 | Tape | tape saturation with low thump and soft top |
| 05 | Fuzz | high-gain fuzz, tone-filtered |
| 06 | Fold | wavefolder: metallic, synthy overtones |
| 07 | Rectify | full-wave rectify: octave-up grit |
| 08 | Bitcrush | bit-depth reduction |
| 09 | Downsample | sample-rate reduction (aliasing crunch) |
| 10 | 808 Purr | drives only the low band so an 808 is heard on small speakers |
| 11 | Crunch | parallel smash for drums |
| 12 | Destroy | drive + fold + crush + downsample, all at once |
| 13 | Demon Vox | octave-down distorted double underneath |
| 14 | Stutter Drive | heavy drive with a 1/32 chop that opens at the end of the bar |
| 15 | Radio Fry | narrow band, clipped hard, with noise |
| 16 | Blown Speaker | asymmetric clipping, cone resonance and rattle |
## Presets

32 built-in presets, the same in every format: 19 single-effect starting points and 13 Link chains (Hyperpop Vocal Fry,
Digicore Blown 808, PlugnB Warm Keys, Future R&B Velvet, K-pop Punch Drums, Slushwave Tape Rot, Chiptune Crush,
Game Boy Lead, Rage Synth Fuzz, Lo-fi Phone Vocal, Demon Hook, Glitch Riot, Speaker Blowout Bass). Full list:
[PRESETS.md](PRESETS.md).

- **MPC:** the plugin's preset selector.
- **Windows VST2:** the host's program / preset list.
- **Linux CLAP:** the **Preset** parameter, and the host's preset browser where it supports CLAP preset discovery (e.g. Bitwig).

## Install

**MPC standalone**
1. Copy the folder `ECHOSCAPE - VST - Fatal Error` into a folder called `VST2 Plugins` on your MPC's SD card or USB drive.
2. Needs **MPC OS 3.10.1 or later** with external plugins on: Preferences → Enhancements (Beta) → Enable Enhancements
   and External Plugin Support. Then restart the MPC.

**Windows (VST2)**: copy `Fatal Error.dll` into your VST2 plugin folder (for example `C:\Program Files\VSTPlugins`, or
whichever folder your host scans) and rescan plugins in your host. 64-bit hosts only.

**Linux (CLAP)**: copy `Fatal Error.clap` into `~/.clap/` (or `/usr/lib/clap/` for all users) and rescan plugins.

## Build

**MPC**: copy this repo's folder into the SDK's `plugins/` as `plugins/Fatal Error`, then in the SDK folder run
`python tools/build.py "plugins/Fatal Error"` (the default zig toolchain downloads itself). The output folder
`ECHOSCAPE - VST - Fatal Error` appears in `plugins/Fatal Error/build/`.

**Windows VST2 and Linux CLAP**: `ports/build_ports.sh <SDK folder> <CLAP headers folder>` builds both with zig into
`dist/` (CLAP headers: `git clone https://github.com/free-audio/clap`). The CLAP port is `ports/clap/mpc_clap.h`, a small
MIT-licensed wrapper that runs any MPC SDK plugin as a CLAP; the VST2 build is the SDK's own code compiled for Windows.

### Browser tile

![Instruments-browser tile](art/tile.png)

The 270 × 110 tile for the MPC's browser is `skins/browser_images/soundsmode.png`; the build copies `skins/` into
`Plugin Skins/`, so it ships as `Plugin Skins/browser_images/soundsmode.png` in the MPC folder.

## Files

- `src/` – plugin code (`FatalError.cpp`; `FatalErrorPresets.h` the factory presets; `FxGrid.h` is the shared one-knob engine, `FxKit.h` the shared DSP blocks).
- `skins/` – the touchscreen (TUI.json, Q-Links.json, PNGs), copied as-is by build.py.
- `ports/` – the Windows / Linux build script and the CLAP wrapper.
- `docs/img/` – screenshots (`fatal-error.png` is the 1280 × 628 catalog screenshot), the banner and the GitHub
  social-preview card. `art/tile.png` is the browser tile.
- `tools/art/` – `vapor.py` draws the touchscreen; `gen_art.py` draws the tile, banner and social card:
  `python3 tools/art/gen_art.py out docs/img/fatal-error.png "Fatal Error" "16 ONE-KNOB DISTORTIONS"`.
- `tools/tests/` – a CLAP host test for the Linux build.
- `catalog/fatal-error.json` – a draft entry for the [Open MPC catalog](https://open-mpc.github.io).
- `releases/` – the release zips.

## Changes

**1.2.0**
- 32 factory presets.
- Fix: **Fold** and **Destroy** got about 12 dB quieter between 0 and 50 % Mix, because the wavefolder flipped the
  signal's polarity and the wet half cancelled the dry half. They now blend smoothly and stay loudness-matched at every
  setting (above 50 % Mix nothing changes).

**1.1.0**
- Windows VST2 and Linux CLAP versions.
- Follows the host's sample rate (48 / 96 kHz on desktop) instead of assuming the MPC's 44.1 kHz; on the MPC it sounds
  exactly as before.
- MPC browser tile.

**1.0.0** – first release (ECHOSCAPE Vapor Pack).

## Support ECHOSCAPE

If you enjoy this, you can support ECHOSCAPE and find more music and plugins here:

- **Bandcamp:** [thumper1.bandcamp.com](https://thumper1.bandcamp.com/)
- **Ko-fi:** [ko-fi.com/jamiestarrmusic](https://ko-fi.com/jamiestarrmusic)

## License

MIT, see [LICENSE](LICENSE). © 2026 ECHOSCAPE.
