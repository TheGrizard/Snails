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

**The picture.** Eight small worlds, one to a shell; each a thing that behaves. Four are drawn in two flat inks. *Trails*: seven snails, each a
stretch of the drone's pitch; a trail is as wide as its voice was loud, round, wet and lit low from one side, and they follow one another's
trails until they tire of it. *Lids*: murk made of grain, and in it a shape of 22 soft hills and hollows under one low light. They lean towards
the places a face's would have and mostly don't reach them; each part comes into focus, and goes out of it, in its own time. An eye tires of it,
and its ghost stays. *Sand*: a surface, lit low. Six bodies drift about, each as big as something that sounds is loud, two of them hollows; the sum of their pulls,
on a grid of 61 x 61, is cut into ridges of equal depth that move outward, so lines are born, join and leave. A ridge has a long rise and a short steep fall.
The wave of each ear (512 samples at 5.5 kHz, held still where it rises through nothing) bends the ridges round three of them. Each dot is a grain with a face of
its own, that has the light or hasn't, in ones and in clumps; on the falls they are dealt afresh seven times a second, so they slide. (A wind blew over it until v1.0.) *Maze*: 16 x 16 rooms grown as one root, opened in 34 places, with seven halls knocked through, and no edge to it; seen by casting a ray for each
of the 240 columns. In full colour, a band at a time. Light: six lamps; what each can see is worked out by casting back to it, for every column of
wall at five heights, for the floor and for the smoke every eight dots; the smoke along 31 lines of sight, ten places on each, thick where two
drifting noises agree. What comes round corners is let through from room to room, less with each, and where two colours meet the stronger has it.
Light also comes from
strip lights, one to a room where the shell's noise says they work, two blocks' reach, worked out once. Everything is drawn flat: light in seven steps,
a line where a wall ends, smooth walls with a skirting board, carpet damp in patches, ceiling tiles, and smoke over it all. Between rooms there may be a
doorway: each column keeps the two nearest it is seen through, and the wall over them. Three odd things at once (a chair to the corner, one on the ceiling, a
door alone, stairs into the ceiling, a telephone, chairs on chairs, a television left on, a box in the air) are up to nine boxes each, cast a ray at a column.
The next eight blocks of the walk are settled ahead (towards the side the last notes were on, and towards light), so whoever is in front
always goes round the corner that we will: put there while it is still out of sight, at least four blocks off, most of the way round already; a few soft
smudges and a longer one along the floor. A lamp on a wall is the last 7 to 24 rooms of our own walk. The whole screen fills with a colour in
0.45 s and fades over three, at EDEN's and RUNES' big moments or after 34 s, never twice in eight seconds. If frames come slower than 85 ms for a while, every
REC deals the drowned city one time in six, the flight one in seven; else lids (most often), rain, the wood, the maze, then trails and sand.

**Speed.** The screen takes about 21 ms to send. It is drawn in eight bands of thirty rows, in one half of the canvas while the other is still going out
(v0.9; before, that time was only waited for). MAZE works out every other column and the RAIN a colour to each cell of water, and what is between is
between; WOOD and SAND are drawn a band at a time. Measured on the owner's FM-1 with v0.9: maze 16 frames a second, wood 7 (13 and "very jerky" with v0.8;
25 to 30 had been reckoned by counting x86 instructions, which was wrong by up to three times). Since then (v0.10) the maze's colours are worked out every eighth dot
and only added on between, and the wood's cuts and strokes run on whole numbers, its sky kept in a strip and cut only where it is new; a page's words are only looked at in
their own band. Instructions a frame, x86, in millions: maze 8.5 to 5.9, wood 8.6 to 4.1. v1.0 on his FM-1: the maze 23 frames a second with HOME open; 9 ms to work it out, 28 to draw it, 7 for the page and the screen, at 32 % sound. So about 6 ms to a million x86 instructions,
and what is done before the bands is not overlapped with the 21 ms of sending: v1.1 moved SUNKEN's drawing into the bands (3.3 million before them, now 1.0), and took the maze's bands from 4.0 to 3.65. HOME shows where a picture's time goes
(DRAWING: thousandths of a second to work it out, to draw it, and for the page and the screen). 27 KB of its memory for code that runs from RAM (plat.h, PLAT_RAM_CODE) is unused,
and the second core (base/docs/SECOND-CORE.md): both kept for when those numbers are in. When the sound is stopped the picture stops within a second.

*Rain*: the wave equation on a grid of 120 x 120, thirty steps a second (SPEED moves it by a quarter either way), rings at about 36 dots a second, slow
enough to stay well under three flashes a second anywhere; it lets them out at the edges. A drop pushes the water down and up for three seconds, at 0.9
to 1.75 rings a second by how low its note is (snail_mark), at most one in 0.55 s but for EDEN's and RUNES' big moments. A heavy one throws up a small one. The water's
height, now and just before, lives where the other pictures keep their dots.
The paint is a picture of 116 x 116 in full colour, seen through the slope of the water. A drop spreads over some three seconds by the rule of marbling: to
make room for an area a at its middle, what was at a distance r goes to the square root of r^2 + a / pi, so nothing is painted over and shapes keep their area. Four long
waves of a stream function stir it, about twelve times a second, each dot fetched from where it came from (in place, eight rows kept aside). Yellow is left out, and green
and cyan held back, and the brighter the paint the less a ring shows in it: at full strength rings flickered there, up to 5.5 a second; now 2.5 at most in what was tried.

*Wood* (wood.h): the path is 52 steps of half a unit, each with its own bend, settled 26 units ahead (the side the last notes were on has a say); up to 72
trunks beside it, nearest drawn last. There is no shading, only cuts, and each belongs to a place: so many to a unit that they are 5.5 to 11 dots
apart; when we are twice as near there is room for another between two, which starts as a hair. More light is a wider cut. The sky's cuts are the
lines of a flow past a disc. Somebody is a patch where cuts are narrower: tall and straight, then a head and shoulders, then straight again, over
6.5 s, only where the path bends enough, with its shadow away from the moon; every 13 to 26 s at most. Trunks within three units close up, black, as they
pass: white cuts going by there flickered.

*Shore* (shore.h): how far the water is, how far it has been and how long ago, for every other column. It is painted in dots, about 4,500 of them, each with one colour worked out at its middle (sand, wet sand,
water by its depth, light, foam: the last two from one small world of cells, 64 x 64) and then pushed towards a purer one, so that neighbours come to the colour that was meant. Four brushes, ready made at sixteen
places within a dot of the screen, so that they move smoothly. The sand's dots lie still, the sea's are counted back from its edge; shells, footprints and shadow are dots too. With the sea at the bottom all of it is worked out as if it were at the top, and each band turned over. Its sound (surf.h) goes by the same breath.
*Rush, Tube, Mansion* (scenes.h): one set of sixteen touched notes, two bands of noise and the low pair, and three conductors. Rush is Risset's: four runs of notes a factor of two apart in speed, all of them speeding up by sixteen times in
a minute under a window that is nothing at both ends, so that it always gets faster and never is; each note is Shepard's, four octaves of itself under a hump at 480 Hz. Tube hears from the picture when its train comes (snail_leaf, 10 to 13).
*Book* (book.h, leaf.h, plates.h): the book that lies still is painted once, a byte a dot. A leaf that turns is, on every row of the screen, a line of eighteen short pieces, each at its own angle: the free
edge goes first and the root is late, so it bends; the lower corner leads; light comes from the left, and a little of it through the paper. Up to five at once. The prints are in the program: sixteen, 80 x 80,
four colours each, 26 KB, made by app/tools/plates.py from the pictures themselves (make them again if a picture changes much). The same leaf turns a whole picture over (BY_PAGE in film.h). Its sound (paper.h): a page
is noise and creases, placed by how much later and duller the far ear has it, and led by the picture (snail_leaf); an echo of a second and a half at 5.5 kHz with three heads; and ten tuned strings to a chord,
that only the pages' own noise ever moves.

*Lift* (lift.h): the lift is drawn once, light and dark only, a byte a dot; then only the number, the doors and what is behind them are worked out, each floor asked for a dot at a time. The sound
(muzak.h) leads: going, stopping, its doors opening, open, shutting.

*Rush* (rush.h) works out one dot in four, and the rest are between them; the lights that go by are lines, over that. *What stands in MANSION* (round.h) is some twenty pieces a thing, each two balls
and what is stretched over them, drawn in the order they are away from us, each dot lit by which way it faces.

*Sunken* (sunken.h): a town on a plan of 64 x 64 squares, each with a height at its four corners, so that roofs slope: houses, a few towers, churches with a
spire, domes, squares; three in ten have a corner down. For every other column one line is walked outward from the eye, and only what stands higher than all
before it is drawn, so no dot is drawn twice. Colour is worked out at each end of a stretch and added on between, in full colour, at half the screen's
width, which fills fb exactly. We drift: every 1.3 s the most open of eleven ways is chosen, the turn is never over 0.026 of a circle a second, and the
depth goes between the street and the roofs, up in time for whatever is ahead. A blow starts at a tall building 5 to 12 squares off and spreads at about 2 squares a second as a ball of light with nothing in it, brightest at its
edge, fading over 30; what it has passed is lit by it for two and a half squares, and two windows in five come on behind it, each in its own
moment, and go. Something 11 squares long goes by every 35 to 80 s, only ever a darkening. Weed, and 110 flecks always coming down. x86, millions a frame: 4.2; flashes at most 2 a second in what was tried.

*Aloft* (aloft.h): fb is 240 rows of country, one byte a dot, material and light, and it is a ring: a row is made in the time it takes to move down one dot
(some 8 a second), a stretch of it a frame, and nothing already made is touched. The two rows a dot lies between are blended, so it glides. A place is worked out from
where it is alone: height from hills, turned ridges where it is wild, and valleys along the middle line of a warped noise, which is the river; lakes where another noise is low;
light from the slope; snow, rock, heath and wood by height, steepness and noise; fields by sharing a 58-dot square up to four times, the square turned by which part of the country it
is in. The colour of the 256 is worked out each frame for the time of day, round in nine minutes. Clouds: three octaves on a grid of four dots, 1.55 times as fast as the ground, and their shadow.

*Tiles* (tiles.h; the tiles themselves are the sound's, grid.h). Three lattices of triangles, 16, 8 and 4 each way and going round, sides 20, 80 and 320 dots; each tile two bits, added by
exclusive or. The rule N: a tile becomes the sum of its three neighbours. Twice N is a polynomial over two elements, q = (1 + x + y)(1 + 1/x + 1/y), and squaring one of those only spreads its terms, so on 16
round N to the 16th is 1: everything comes home; N to the 8th is nine terms, three of them the same place, so seven copies. The three sizes turn every 1, 2 and 4 bars and are added too. Between turns a colour has come so far in over each side, and is the sum of what has got there. Drawn
as the places along a row where the colour turns into another, 2 rows to a dot row, the dot it does so in shared: the cheapest picture there is after WATCH, 3.4 million a frame. Four colours, 24 sets, any of the four the ground: REC deals the next, so none comes twice before all have been; a shell left alone for a minute and a half takes the next by itself. Flashes at most 2.5 a second at any tempo (past 125 BPM a turn is two bars, for that; and no note lights a tile beside one that is still lit).

*Watch* (watch.h): fb is the place that is seen; the next one is worked out meanwhile, some 350 dots a frame, and kept in 43 KB at six bits a dot. Each is two lines of sight into one of six rooms (PLACE: its size, camera, door, window, floor, walls) of up to twelve things made
of boxes, balls, standing drums and a leaning rail (THING, 141 in all), and from what each meets two lines to every light: soft shadows. When the time comes the one is put in the other's place at once. The camera has a faint light of its own, all there is when the lamps are out. What is loose stands on one of thirteen
spots a room (SPOT), and is moved between them. What changes is decided when a room is begun; how odd it may be goes by how many have been seen (6 to 54). A figure, seven visits (WAY), from the 20th room on; six rooms after the last all is reset. 5.7 million a frame, 3.9 of them before the bands; flashes at most 1 a second.

*The film* (film.h, story.h). There is memory for one picture at a time, so of the one that is left a still is kept: 80 x 80 dots in sixteen colours of its own (chosen from 400 of its dots, each time the one least like any chosen, then
moved to the middle of those nearest it), 3.2 KB, taken over two frames as the picture goes by to the screen. Laid over at the screen's size, between its dots, it is a ghost out of focus. A cut: the still comes up over the picture (1 s),
the next is born behind it, unseen, and is given as long as it needs; then the still goes, by melting, through a hole that grows out of a small light (a window), or by getting small: then it is a picture, and comes to hang on the wall we stand before (or on the board in one of the watched rooms). And in the maze and the old house, where what was before hangs at the end of a stretch, it is walked up to, and in. The
same still hangs on the maze's walls. A second still is AHEAD (arrive, scouting): before the book or the maze is shown, the place it leads to is made, unseen, and its picture taken; that is what is printed in the book and hung on the wall, and going in, that place is made again from the same number (made_t: here, there, redo) by the same even steps, so that what one comes out in is what one went in by, dot for dot. What takes long to make (the book, the paint, the platform) is made a part in each frame (making). WATCH's rooms are kept while the film is elsewhere, and changed. The story: how near (0 to 1, up over some 20 minutes, kept in the settings), a base that each REC raises, and a soft dark laid over the
picture for 13 to 24 s now and then. At 1 the picture goes dark and the app grows the first shell again.

*Mansion* (house.h). The maze, whose blocks have a bit each: old, or not. A column of old wall is a list of up to 24 runs of wood, plaster and moulding, by how far along the wall it is; every other column is multiplied by them, and what is between is
between. Arches are the doorway's height by how far from its middle. Candles are 14 points on a ring. While we turn, the wood's contrast goes: it passes too fast. 6.6 million a frame and 1.5.

*Rush* (rush.h). The inside of a shell: 128 rows of 64, sixteen to a turn, each row what sounds, by pitch across the tube, let in slowly and written at the small end. For a quarter of the screen it is kept how far round each second dot is and how many turns away down the tunnel (92 dots over its distance from where the tunnel goes); the two together, and the way we have come, say which whorl and how far across it. Near by, what is written is in its colour and hardly in its light, and no colour is much lighter than another: there it goes by at 0.78 turns a second, and would flash (2.5 a second at most, as it is). 2.3 million a frame.

*Void* (void.h). A bent passage seen from inside: how far the walls are goes only by the column, how far the floor and what is overhead only by the row (a stair: the first tread that covers it), so 480 distances a frame, and each dot takes
the nearer. The torch is two bells, across times down. 3 million a frame. *Hollow* (hollow.h) leads it: which of the four rooms, and each step.

*Tube* (tube.h). fb holds a crayon (24) and how hard it was pressed (8). There is wax only where the paper stands up: a 64 x 64 of its tooth, drawn out along the stroke. What is trodden on the platform is kept by itself (29 KB) and loses wax a dot at a time, all of it in some 50 s. The rest is drawn afresh each frame, in 2.6 million.
Outlines are redrawn by another hand 4.5 times a second; the wax lies still, and the train has hardly any grain, which goes with it. A train going faster than 34 dots a second is only stripes.

Colours: LIDS, TRAILS, SAND and WOOD have two inks out of 18 sets, and melt into another set over 15 s every 26 to 41. Lights: the four buttons that open something are at the lamps' steady middle
level (of two, by LIGHTS); the keys share the faint pulse, 0.5 to 4 microseconds, by how far they have spread; with LIGHTS from 20 those inside go up to the middle level, and from 55
the innermost to all the lamp has.

**Dream** (GLO, SOUND; snail.c, dreaming). Over 5 s SPACE goes to 100 and SIZE nearly so, then what makes the sound fades (3 s); with only the reverb left, everything that makes a sound is grown again from another seed, its lowest note moved to
the nearest of seven simple ratios to the last one's; it comes in over 1.6 s, and the reverb draws in over 13. The reverb's memory is never cleared. Growing takes less than two milliseconds, in a block where nothing else is made.

**The neon's hum** (snail.c, places). The picture says where each lamp is (side, ahead, how many steps); the sound gives each ear its own delay (up to
0.66 ms), its own dulling, loudness by distance, less top when it is behind, and an echo that hardly falls with distance, so that far things are
mostly echo. Out of sight counts as further. With any other picture they aren't there at all.

**The inverse** (GLO, SOUND). No drone: events, and the time between them. Each ear gets its own line in its own voice (a pitch-modulated
bead, let in over 10 ms or more), dealt out in one of four ways for a minute or two at a time: a rising and a falling scale split between
the ears; two lengths that drift, left on the even beats, right on the odd; one note an octave apart changing ears; and single notes far
apart. Either ear has half the pulse; the whole is only in the head. Round them: flocks of small drops circling, a low soft pair in
the middle, things that pass from one side to the other, and a snail eating, close to one ear.

**Eden** (GLO, SOUND; eden.h). An orchestra, made at 22 kHz. Six string parts of five players, each with an error of pitch and a vibrato of their
own, heard through a box (two resonances), able to tremble; four brass parts of two that brighten as they swell; a theme, dealt to violins, cellos, horns,
trumpets, flute or oboe; short bows; a harp; timpani (four modes of one skin, rolled by two uneven sticks) and one cymbal; a choir of nine
only at the top. The score runs on the pulse, sixteen to a bar: RISE 4 bars, TUTTI 8, REST 3, SOLO 8, DRIVE 8, and round again a third away. The theme is
four bars, made up by the shell: a bar, its answer, somewhere else, home. Nine kinds of chord, how gladly each goes to each; every part takes the
nearest note, and nobody slides. The leveller is slow here, so that loud is loud.

**Babel** (GLO, SOUND; babel.h). Six beings, each a throat (a buzz of 6 to 48 overtones) and a mouth of four resonances of its own size, gliding
from sound to sound; the shell's dice choose the sounds of their language and two dozen words. Heard close it was uncanny, so it starts with
SPACE at 100 and TAPE at 72 or more (shell_fx).

**Runes** (GLO, SOUND; runes.h). Twelve runes, each one to three of the shell's letters (shell_letters) in one line. A draw_t
walks a line with 7 to 60 plucks: x is the side, y the step over four octaves; its time is a hand's, slower with the square root of the bend,
or rushes in, or slows out. Turned by quarters or mirrored each time. *Pluck*: 32 weights on a ring of springs pushed into a letter's outline
and let go, moved 172 times a second, read round at the note's pitch, one pitch from start to end; 26 at once. *Stone*: three partials, low.
*Strings*: fourteen resonators on the shell's steps, five and a half seconds each, driven only by the rest. *Slide*: forty nodes; one struck may
strike its neighbours a moment later, with odds held just under where that would never end. A knot is planned backwards: its end is fixed, and
each rune sets out when it must. What comes next is drawn from a table, likelier the longer it hasn't been heard. (Two earlier versions were thrown away:
one had notes that slid, one was interlocking loops.)

**Liminal** (GLO, SOUND; liminal.h). The shell writes a tune: two rounds of four easy-listening chords and four bars of melody, played as A A B and a round
without the melody, on fourteen struck strings (an upright piano and a plucked bass: seven partials
each, stretched, two of them a beating pair, the high ones first to die, a felt hammer's knock, each key out by its own few cents), in the pulse's sixteenths,
a little behind it, notes of the chord on the beat. It is written to a tenth of a second
of tape and read back about 47 ms late, that lateness wandering by 14 ms, squashed a little, and let through two poles at 330 Hz (doors shut) to 3.2 kHz (open),
with a further ear that is later and duller. One bar in fourteen sticks for two to five more; after 40 to 110 s it stops for 9 to 26, and one note comes back
changed. The tune's step is
one, two or three pulses, so that it is never under a third of a second, and it stays under 560 Hz. Strip lights, one an ear, 25 dB under the tune: once
round of a wave made of the overtones of 120 Hz, 1 to 34, as strong as each was in a recording of a real one the owner sent (only measured; nothing of it is
in the firmware), and hiss that swells with it; they flutter for a second as they catch, and come and go. The maze's neon is 16 dB down here, so that nothing is held.

**Fathom** (GLO, SOUND; fathom.h). All at 11 kHz: water has no top. Six voices on the shell's low waves, 20 to 42 s each, a tenth of a beat a second apart in the two ears, through two poles at about 200 Hz
that wander and sink with the depth; two sines at three times the root, one an ear, a pulse apart. Three bodies, each twelve modes (six places, as plates, free bars, shells and links have them,
each twice, a hair apart, so it wavers), decaying over 4 to 12 s, the high ones first. A blow is a scrape under a bump that takes 6 ms to rise: 20 to 50 ms before it is loud. Heard at the further ear up to
0.66 ms later and duller, duller with distance, and again after 74 and 131 ms. One every 9 to 24 s, an answer after about half; one in twenty is a chain, four to eight soft links. Seldom, two to four large bubbles, 190 to 420 Hz, that hold their pitch. Strain: 26 to 75 slips, 6 to 30 a second, on a body that keeps its notes: nothing
slides. What goes by: the root, a fifth and an octave and a half over it, swelling at the pulse. The rush of water is some 40 dB down. It is the lightest of the sounds.

**Stratus** (GLO, SOUND; stratus.h). Seven bowls of four notes (1, 2.76, 5.21, 8.10), each two sines 0.2 to 0.8 Hz apart, one mostly to an ear; the first of the bowl that leads is a pulse apart and
not shared, a binaural beat. Rubbed: the first note rises over some 3 s, the others only as it sings; let go of at the turn of the breath, it dies over 7 to 10 s; its place goes round +-0.3 at
0.1 to 0.3 Hz. One in seven is tapped, over 40 ms. The gong: sixteen notes, each beginning up to 4.4 s after the first and dying sooner. The ground: twice and three times the root, by the breath.

**Adder** (GLO, SOUND; adder.h). Fourteen voices, each a triangle wave less the same wave e of a turn later, tri(p) - tri(p + e): at e = 0 nothing, at 1/2 twice the wave, and between them every partial n by sin(n pi e), so how far
apart they are is the envelope and the tone at once; e differs by up to 12 % between the ears. Four held ones the same, e between 0.07 and 0.38 going round with the orbit, the lowest a pulse apart in the two ears. Five sets of four chords in equal temperament on the shell's root. Every note of
the reader's is a small tile that isn't empty (a test holds it to that).

**Night shift** (GLO, SOUND; night.h). Eight sines an ear near the partials of a minor chord on the shell's root, each with its own slow walk, the lowest two half a pulse and a pulse apart in the ears, summed and squashed (x / (1 + |x|), off centre). Three resonators at 8, 9.53 and 11.99 times the root, fed noise. Static: noise from about 400 Hz to
5 kHz at 22 kHz, fluttering, buzzed 18 % at 100 Hz, up 8 dB for 3 s as the room changes; about 20 dB under the drone. The mains at 50 Hz and its next three. A room every 11.5 to 15 s, at a breath if there is one; three low notes a semitone to a fifth apart rise 3.4 s and fall under it. A knock every 13 to 30 s, 24 ms to rise; steps at a quarter of it.
Music for half a minute or so every one to two minutes, by turns: liminal() itself, run from inside (its struct is the first thing in night_t, so it finds its own), its music alone, and the waltz: twelve steps in three-time on tines of three partials, through a wow of 0.3 %, dropouts, and a band of about 160 Hz to 0.6 to 1.1 kHz, a note fewer nearly every time round. All but the mains and some static gone for 11 s every two or three minutes.

**BPM** (GLO, SPEED). Four pulses to a beat, exact, and DRIFT doesn't lean on it. A breath is then a whole number of beats, bpm / (8.6 down to about 6), two in five of them in; its phase is drawn to the beat
count by at most 60 %, never jumped. FREE is what it always was, bit for bit.

**SPEED, DRIFT** (GLO). SPEED (as tempo / 68 now): every wander, wait and chapter by 1/4 to 4, pulse and breath by 1/2 to 2. DRIFT: fourteen slow wanders with
dice of their own, on each part's level, the near and far sounds' sides, how crowded it is, pitch (up to about half a semitone) and time. At 50
and 0 the sound is bit for bit what it was without them.

**MIDI** (ARP, twice). A pulse is a sixteenth, 6 clocks. OUT is sent from a 1 kHz tick, even to 2 ms. IN times the last 24 clocks and leans
its pulse into step, never jumping. Notes are told by the sound as it plays them (snail_note), sent once a block.

**The effects** (FX). REC rolls them from the shell's seed (shell_fx). SPACE: what the room gives back goes on into four mirrors of 0.2 to 0.4 s, all moving, so it swells up after the sound;
SIZE takes it from 8 s to most of a minute. TAPE: heads 2, 3, 5 and 8 beats behind, each duller than the last, on alternate sides, the motor
never steady. Past 60 SPACE and TAPE take the plain sound away, all of it at 100 (REC rolls neither past 70). GRAIN: a cloud of twelve slices, 35 to 325 ms long, from up to two
seconds back, at 1/2, 1, 1 1/2, 2 or 3 times the speed or backwards, sometimes the same one several times over, each somewhere between the ears; it
takes half the plain sound's place by 55 and all of it at 100. It breaks up the tape's heads too.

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
- The picture: 0.5 to 3 million x86 instructions a frame (trails least, sand and lids most; the maze about three times lids, rain a little less than the maze, the wood and the drowned city about the same).
- Memory, from v0.6's FM-1 build (refused: it left 7,948 bytes of the pool, and 8,192 must be spare): 328 of 336 KB of pool, 77 of 96 KB of
  RAM, the program 186 KB. Since then the word that goes round is 2 KB
  shorter, and EDEN, BABEL and RUNES share their RAM; tests/run_tests.sh now counts.
- 300 shells checked: -21 to -14 dB RMS, peaks under 0.95, no clicks on REC or PLAY; two hours without the level moving 1 dB.
