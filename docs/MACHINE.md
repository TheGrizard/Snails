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

**The picture.** Seven small worlds, one to a shell, never the same twice running; each a thing that behaves, drawn in two flat inks.
*Fur*: 1,156 hairs, each an oscillator leaning towards its neighbours, so as the drone falls into step the nap settles; something goes
about underneath and combs it. *Trails*: seven snails, each a stretch of the drone's pitch; a trail is as wide as its voice was
loud, round, wet and lit low from one side, and they follow one another's trails until they tire of it. *Sand*: 10,900 grains, heaped and lit, on a plate shaken by the
six loudest notes, creeping to where it is still. *Lids*: murk made of grain, and in it a shape
of 22 soft hills and hollows under one low light. They lean towards the places a face's would have and mostly don't reach them: some are
missing, one side is hardly there, and one shape in four is nothing like a face. Each part comes into focus, and goes out of it, in its
own time; it is seen twice, the two drawing apart as it goes; two may pass through each other. An eye tires of it, and its ghost stays. *Script*: 54 letters, each one stroke of 13 joints whose
bends spell a consonant, with its vowel riding on it. Called, a letter crawls to its place and straightens into itself; after a quarter of a
minute it gets up, leaves its mark on the page, and goes about with others of its kind. Said again, a letter is misread a little more each
time. When a word becomes a chord they all join end to end into its four strings. *Slab*: the
screen is a height, 240 x 240, and each pluck a letter pressed into it over a third of a second, with a scratch from the one before in the same
line; it heals by its own depth and wears smooth; only slopes are drawn, those facing a slowly turning light in one ink, those facing away in the
other. As a knot tightens every point shows what lay further out, so the lot is dragged in. *Maze*: 16 x 16 rooms grown as one root and then
opened in 44 places, round which there is no edge; seen by casting a ray for each of the 240 columns, at the screen's full size. The walls are two
128 x 128 slabs like the one above, used eight ways, cut by what is playing. The walk turns in quarter circles, the eyes a little behind the
feet, and at a fork goes to the side the last notes were on. In a turn the carvings go soft, so nothing flickers by. REC deals lids (most often),
the maze, trails, sand or script (BABEL always script, RUNES always the slab); GLO, PICTURE holds one, the fur too.

**Things in the maze** (snail.c, places). Six, each a hum and a soft stroke every 2.3 to 4.3 s at a pitch of the shell's. The picture says where each
is (side, ahead, how many steps); the sound gives each ear its own delay (up to 0.66 ms) and shade, loudness by distance, less of its upper part when
it is behind, and an echo that hardly falls with distance, so that far things are mostly echo. Out of sight counts as further. One left more than 8.5 steps
behind goes silent and stands somewhere ahead instead. With any other picture they aren't there at all.

**The inverse** (GLO, SOUND). No drone: events, and the time between them. Each ear gets its own line in its own voice (a pitch-modulated
bead, let in over 10 ms or more), dealt out in one of four ways for a minute or two at a time: a rising and a falling scale split between
the ears; two lengths that drift, left on the even beats, right on the odd; one note an octave apart changing ears; and single notes far
apart. Either ear has half the pulse; the whole is only in the head. Round them: flocks of small drops circling, a low soft pair in
the middle, things that pass from one side to the other, and a snail eating, close to one ear.

**Eden** (GLO, SOUND; eden.h). An orchestra, made at 22 kHz. Six string parts of five players, each player with an error of pitch and a
vibrato of their own; a choir of four parts through one pair of mouths (three resonances, from a hum to "ah"); a horn; a harp; bells; three
angels, each with a mouth, a path past the head, and a far ear that hears late and duller. No tune is written: nine kinds of chord, how
gladly each goes to each, every one tuned pure on its own root, every part taking the nearest note in its own time, and now and then the
ground moving by a third. Over it all one slow arc, about three minutes: under, surfacing, out in the light, a little way back.

**Babel** (GLO, SOUND; babel.h). Six beings, each a throat (a buzz of 6 to 48 overtones) and a mouth of four resonances of its own size, gliding
from sound to sound; the shell's dice choose the sounds of their language and two dozen words. Heard close it was uncanny, so it starts with
SPACE at 100 and TAPE at 72 or more (shell_fx).

**Runes** (GLO, SOUND; runes.h). Twelve runes, each one to three of the shell's letters (shell_letters, shared with the pictures) in one line. A draw_t
walks a line with 7 to 60 plucks: x is the side, y the step over four octaves; its time is a hand's, slower with the square root of the bend,
or rushes in, or slows out. Turned by quarters or mirrored each time. *Pluck*: 32 weights on a ring of springs pushed into a letter's outline
and let go, moved 172 times a second, read round at the note's pitch, one pitch from start to end; 26 at once. *Stone*: three partials, low.
*Strings*: fourteen resonators on the shell's steps, five and a half seconds each, driven only by the rest. *Slide*: forty nodes; one struck may
strike its neighbours a moment later, with odds held just under where that would never end. A knot is planned backwards: its end is fixed, and
each rune sets out when it must. What comes next is drawn from a table, likelier the longer it hasn't been heard. (Two earlier versions were thrown away:
one had notes that slid, one was interlocking loops.)

**SPEED, DRIFT** (GLO). SPEED: every wander, wait and chapter by 1/4 to 4, pulse and breath by 1/2 to 2. DRIFT: fourteen slow wanders with
dice of their own, on each part's level, the near and far sounds' sides, how crowded it is, pitch (up to about half a semitone) and time. At 50
and 0 the sound is bit for bit what it was without them.

**MIDI** (ARP, twice). A pulse is a sixteenth, 6 clocks. OUT is sent from a 1 kHz tick, even to 2 ms. IN times the last 24 clocks and leans
its pulse into step, never jumping. Notes are told by the sound as it plays them (snail_note), sent once a block.

**The effects** (FX). REC rolls them from the shell's seed (shell_fx). SPACE: what the room gives back goes on into four mirrors of 0.2 to 0.4 s, all moving, so it swells up after the sound;
SIZE takes it from 8 s to most of a minute. TAPE: heads 2, 3, 5 and 8 beats behind, each duller than the last, on alternate sides, the motor
never steady. Past 60 SPACE and TAPE take the plain sound away, all of it at 100 (REC rolls neither past 70). GRAIN: a head lets go of its place sooner and takes another near it, sometimes at half speed, double or backwards.

**The head.** Well, blooms and drops circle you: the far ear hears them up to 0.66 ms late and duller, as a real head does it.

**Tunings.** Six families of whole-number ratios (harmonics 8-15, sevens, an undertone ladder, fifths, elevens, fives); a shell
keeps five to eight steps.

## Numbers

- Tones made at 11.025 kHz, air at 22.05, both brought up to 44.1. Blocks of 5.8 ms.
- **Measured on the owner's FM-1 (v0.4, 27 December 2026): 19% of the processor, 21% at most, no drops, 23 frames a second** (held there by a
  timer that asked every third tick; since then every second one, 31 at most).
- On a computer the drone takes about 44 million x86 instructions a second, the inverse 27, Eden about twice the drone: so perhaps 35 to 40%
  of the FM-1; Babel less than the drone. These are estimates: HOME shows the real figure.
- Runes now costs about a third more than the drone. Notes that had died away went on being worked out in numbers too small to matter, which
  cost the inverse and Eden about half their time on a computer; stopped in v0.7, the sound the same bit for bit.
- The picture: 0.5 to 3 million x86 instructions a frame (trails least, script 1.5, sand and lids most; slab and maze 1 to 2 times script).
- Memory, from v0.6's FM-1 build (refused: it left 7,948 bytes of the pool, and 8,192 must be spare): 328 of 336 KB of pool, 77 of 96 KB of
  RAM, the program 186 KB. Since then the word that goes round is 2 KB
  shorter, and EDEN, BABEL and RUNES share their RAM; tests/run_tests.sh now counts.
- 300 shells checked: -21 to -14 dB RMS, peaks under 0.95, no clicks on REC or PLAY; two hours without the level moving 1 dB.
