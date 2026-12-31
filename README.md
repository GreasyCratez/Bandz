# Bandz

![Bandz](docs/screenshots/bandz.png)

A **steep band filter** for sound design on Akai MPC standalones, by GreasyCratez. A high-pass and a low-pass in
series keep one band of the sound, or side by side cut it out, with edges up to 48 dB per octave, an XY pad, a left /
right spread and an LFO.

One of the eight tools of the **Lab set** (Bandz, Combz, Swarmz, Orbitz, Frostz, Spiralz, Resonz, Shufflez): our own
takes on classic tape-studio sound-design techniques, asked for by a member of our Discord. The ideas are
classic; the code, numbers and drawings are our own (see [docs/DESIGN.md](docs/DESIGN.md)).

## Controls

Everything is on **one page**: sixteen controls in four Q-Link columns, and an XY pad.

| Column | Controls |
|---|---|
| **1. The band** | Center, Width, Slope, Mode |
| **2. Shape** | Spread, Reso, Drive, Smooth |
| **3. Movement** | LFO Rate, LFO Depth, LFO Shape, Flip |
| **4. The same on every Lab tool** | Wander, Glide, Mix, Level |

- **The XY pad** moves Center (left / right) and Width (up / down). The two knobs and the pad always agree.
- **Center** is the middle of the band (23 Hz to 20 kHz), **Width** how wide it is (0.1 to 10 octaves). Very narrow
  bands on the steeper slopes are also quieter at their middle, because the two edges overlap.
- **Slope** is 12, 24 or 48 dB per octave.
- **Mode**: Pass keeps the band, Reject removes it.
- **Spread** moves the left band down and the right band up (negative values the other way), up to 2 octaves apart.
- **Reso** puts a peak on each edge; the overall level is turned down as it rises.
- **Drive** runs the input into a soft clip before the filter and pulls the level back.
- **Smooth** is a lag on the movement of Center and Width: the band swims to where you point.
- **LFO Rate / Depth / Shape** move Center. Depth is the whole sweep, bottom to top (0 to 4 octaves). Shapes: Sine,
  Triangle, Ramp, Steps, Drift.
- **Flip** swaps the left and right outputs.
- **Glide** (0 to 30 s): pick another preset and the continuous controls morph to it in the new preset's Glide time.
- **Wander** lets the pad's two controls drift slowly at random.
- **Mix** at 0 % gives back the input untouched. **Level** is the plugin's output.

**Level.** A band filter throws away much of the sound, so the wet is raised by a fixed amount that depends only on
where the band is (up to +10 dB). On a kick-heavy loop a band that leaves the kick out is still far quieter than the
input, because the kick was most of the level.

## Programs

12: Open Band, Telephone Wire, Warm Window, Hollow Middle, Slow Tide, Split Horizon, Rising Stairs, Sawtooth Sweep,
Twin Notches, Singing Edges, Burnt Speaker, Wandering Lens.

**MPC Sample (Knob FX)**: Center / Width / Mix, SHIFT: Reso / LFO Depth / LFO Rate.

## Install

Copy the folder `GreasyCratez - VST - Bandz` into a `VST2 Plugins` folder on a drive of the MPC. Needs **MPC OS 3.10.1
or later** with **Preferences -> Enhancements (Beta) -> Enable Enhancements and External Plugin Support** on. It is an
effect, so it also runs on the **MPC Sample** as Knob FX (firmware 1.4.0 or later; MIDI Config -> Dev Enhancements
(Beta) -> Custom Plug-In Support), installed through the microSD card in SD Card Access mode.

## Status

0.2.1 is the first public release, tested on an MPC Key 61 (MPC OS 3.11). It has not been tried on an MPC Sample or a
64-bit MPC. Passed on the PC: DSP tests (filter
response at all three slopes and both modes, Reso, Spread, Flip, LFO, switching without clicks, bounded at full
resonance, every program rendered), stress test, host simulator, 32-bit and 64-bit MPC builds validated, `logo_check`,
`preset_report_check`, `level_check` (programs -4.6 to +2.1 dB), `wet_check` (0 FAIL; 5 rows WARN, up to +2.3 dB on a
sustained pad), `knobfx_check`, `preview_ui`.
CPU: about 0.4 % of one PC core at 48 dB with the LFO running; the cost on an MPC has not been measured.

Not implemented: a BENT page, tempo sync of the LFO, a link mode with separate left and right controls (Spread and
Flip only).

Build: `python tools/build_all.py`. Tests: `python tools/run_tests.py`.

## Changes

- **0.2.1**: first public release.

## Contact

Found a bug? Open an issue here with the plugin version, your MPC model and MPC OS version.
Anything else: [support@greasy.wtf](mailto:support@greasy.wtf). New releases and announcements:
[Discord](https://greasy.wtf/discord). Made something with it? We love being tagged:
[X @GreasyCratez](https://x.com/GreasyCratez) · [Instagram @greasy.wtf](https://instagram.com/greasy.wtf) ·
[Reddit u/GreasyCratez](https://www.reddit.com/user/GreasyCratez/),
or post it in #show-and-tell on [Discord](https://greasy.wtf/discord).
All GreasyCratez plugins: [greasy.wtf/cratez](https://greasy.wtf/cratez) and [mpcplug.com](https://mpcplug.com).
The plugins are free. [Leave a tip](https://ko-fi.com/greazy).

## Licence

MIT, (c) 2026 GreasyCratez. Fonts in `tools/fonts/` are under their own free licences, files beside them.
