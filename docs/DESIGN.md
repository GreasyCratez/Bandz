# Bandz: design notes

## Where the idea comes from

A Discord member asked (2026-12-21) for a set of classic tape-studio sound-design tools.
Bandz is our take on one idea: a very steep band pass or band reject, a high-pass and a low-pass in series, with an XY pad for centre and width.
The code, numbers, programs and drawings are our own.

## Ours

- Per channel, cascades of 1, 2 or 4 Butterworth biquads at each edge (RBJ cookbook formulas, public domain maths),
  so 12 / 24 / 48 dB per octave. Pass = high-pass then low-pass. Reject = low-pass at the low edge plus high-pass at
  the high edge. Edges = centre x 2^(-width/2) and 2^(+width/2), kept inside 20 Hz .. 0.45 x sample rate.
- Added: Spread, Reso, Drive, Smooth, an LFO with five shapes.

## Numbers that are our own choice

- Ranges: Center 23 Hz .. 20 kHz, Width 0.1 .. 10 oct, Spread +-2 oct, Drive 0 .. 24 dB, Smooth 0 .. 2 s,
  LFO 0.02 .. 20 Hz, LFO Depth 0 .. 4 oct (total sweep, so +- half of it).
- Reso multiplies the Q of the sharpest biquad of each cascade by 2^(3.5 x reso) (up to about 11), and takes up to
  10 dB off the wet.
- Drive: gain, soft clip, then a compensation that returns a level of 0.18 to where it was.
- **Level makeup.** An assumed programme spectrum (flat per octave from 30 to 300 Hz, then -3 dB per octave to
  16 kHz) gives the share of energy the filter keeps; the wet is raised by 0.8 of the loss in dB, at most 10 dB (Pass)
  or 6 dB (Reject). It depends on the settings only, never on the input, so it does not pump and does not change the
  filter's shape. It does mean the centre of the default band reads +6.9 dB against the input on a sine: the response
  tests measure the filter with the makeup taken out (`Engine::makeupDb`), and check the 48 dB stopbands with it left
  in as well.
- Output ceiling inside the engine: straight below 0.63, never above 0.89.
- Smoothing: Center and Width lag with a time constant of a third of Smooth (at least 5 ms); Spread, Reso and LFO
  Depth 12 ms; the LFO 3 ms. Filter coefficients are computed once per block of at most 32 samples and ramped across
  it. A Slope or Mode change fades the wet out and in over about 4 ms each way.

## The Lab shell (shared by the eight tools)

`src/lab_shell.h`: Level, the tool's twelve controls, Mix, Glide, Wander.

## Threads

None of our own. `prepare()` / `reset()` raise flags; `process()` does the work. The only host call from the audio
thread is the short report after a preset pick (`gc_preset_report.h`).

## The panel (0.2.0)

The owner asked for Strataz's white panel and its knobs, with colour coding (2026-12-22). `tools/lab_geom.py` places
everything, `lab_paint.py` prints the panel, `lab_plates.py` renders it in Blender (`tools/chassis/`), `lab_skin.py` adds
what moves. Columns A, B and C each have a colour: title tab, read-outs and lit key; column D is neutral on every tool.
A switch is a key cap that lights in its column's colour, with a lamp beside the word. The pad's picture is a drawing of
what the two pad controls do, not a meter; only the puck moves. The pad is 332 x 508 pixels (640 x 500 in 0.1.0).
