# The machine

One seed grows one shell (`app/dsp/trip.c`): root (44-64 Hz, off any piano's grid), tuning, waves, which organ leads, when
each wakes, the rings, the room, the colours. The engine (`app/dsp/snail.c`) then plays it for as long as it's left. The
picture is `app/dsp/look.c`; the FM-1's buttons and lights `app/app.c`.

**Clocks.** The *breath* (8.6 to 5.3-6.3 a minute), the *beat* (8 to 4-5.3 Hz) and the *depth*, which sinks most of the way in
five minutes and then rolls in nine-minute waves. Every organ hangs on these three; each also comes and goes like weather.

**Swarm.** Seven places on the harmonic ladder, five oscillators each: three on the note, two a beat above it. Each has its
own error of pitch and leans towards the others (Kuramoto's model of fireflies and neurons). Loosely coupled they shimmer;
with depth they lock, and the pulse appears because they agree on it. Every half minute or more one upper place moves.

**Twin.** Two pairs of pure tones, one strictly in each ear, a beat apart, added after the reverb so they never mix.

**Thread, well, bloom.** A slow walk on the tuning, one step a breath; octaves sinking under a fixed hump of loudness, resting
on every step; swells of six parts, on the ladder or a golden ratio apart.

**Air.** Noise through two moving resonances, as in a mouth, about 29 dB under the rest as the ear weighs it. Louder and higher as you'd breathe in, falling as you'd breathe out.

**Foot, drops.** Low swells shaped t e^-t, so they have no click, landing where the drone's own pulse peaks. Three rings of 13 to 43
beats, prime lengths, each holding one pitch for minutes.

**Trail, space.** Three seconds of memory read by three heads at -1, -1/2, 1/2, 1 or 2 times speed; an eight-line reverb of 7-15 s.

**The picture.** Four small worlds, one to a shell, never the same twice running; each a thing that behaves, drawn in two flat inks.
*Fur*: 1,156 hairs, each an oscillator leaning towards its neighbours, so as the drone falls into step the nap settles; something goes
about underneath and combs it. *Trails*: seven snails, each a stretch of the drone's pitch; a trail is as wide as its voice was
loud, notched by the beat, and they follow one another's trails until they tire of it. *Sand*: 7,600 grains on a plate shaken by the
six loudest notes, creeping to where it is still. *Lids*: murk made of grain, and in it a face,
of 22 soft hills and hollows under one low light: no outline is drawn, so it is there only where the light catches it. Each part comes
into focus, and goes out of it, in its own time; it is seen twice, the two drawing apart as it goes; no two faces are alike, and two may
pass through each other. An eye tires of it, and its ghost stays. REC deals lids (most often), trails or sand; GLO, PICTURE holds one,
the fur too.

**The inverse** (GLO, SOUND). No drone: events, and the time between them. Each ear gets its own line in its own voice (a pitch-modulated
bead, let in over 10 ms or more), dealt out in one of four ways for a minute or two at a time: a rising and a falling scale split between
the ears; two lengths that drift, left on the even beats, right on the odd; one note an octave apart changing ears; and single notes far
apart. Either ear has half the pulse; the whole is only in the head. Round them: flocks of small drops circling, a low soft pair in
the middle, things that pass from one side to the other, and a snail eating, close to one ear.

**The effects** (FX). SPACE: what the room gives back goes on into four mirrors of 0.2 to 0.4 s, all moving, so it swells up after the sound;
SIZE takes it from 8 s to most of a minute. TAPE: heads 2, 3, 5 and 8 beats behind, each duller than the last, on alternate sides, the motor
never steady. GRAIN: a head lets go of its place sooner and takes another near it, sometimes at half speed, double or backwards.

**The head.** Well, blooms and drops circle you: the far ear hears them up to 0.66 ms late and duller, as a real head does it.

**Tunings.** Six families of whole-number ratios (harmonics 8-15, sevens, an undertone ladder, fifths, elevens, fives); a shell
keeps five to eight steps.

## Numbers

- Tones made at 11.025 kHz, air at 22.05, both brought up to 44.1. Blocks of 5.8 ms.
- About 42-52 million x86 instructions a second. By Expectation Reality's calibration that is roughly half of one FM-1 core.
  An estimate: not yet measured on an FM-1; HOME shows the real figure there. One core, no radio.
- The picture: 0.4 to 2 million x86 instructions a frame (lids 1.6 to 2), up to 30 frames a second.
- Memory, estimated for v0.4: about 305 KB of the 336 KB pool, 45 KB of the 96 KB of RAM; the program 112 KB.
- 300 shells checked: -21 to -14 dB RMS, peaks under 0.95, no clicks on REC or PLAY; two hours without the level moving 1 dB.
