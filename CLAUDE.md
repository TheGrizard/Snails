# Snails

A generative, hypnotic, psychedelic drone and meditation machine for the M-VAVE FM-1, on
[fm1-base](https://github.com/charlesvestal/fm1-base) (submodule in `base/`, pinned to the commit Expectation Reality v2.0 ships on).

## Direction from the owner (December 2026)

- From scratch: no copying other music or instruments; built from research; the machine's own ideas. Goal: deep drone,
  hypnosis, meditation, trance.
- Controls only as he asks for them: REC, PLAY, then the pages below. Everything else stays dead.
- USB audio "in the same way as the other firmware" (v0.1, before its release): ARP opens USB AUDIO, as the siblings': K1 OUTPUT (MIX, or CLEAN:
  no reverb or trail, the speaker too), K3 CONTROL (MASTER, FIXED), K4 GAIN (FIXED's alone; from 80). `usb_full`, `usb_lvl` and
  the level carried across a CONTROL switch are Wavers' ways. Settings version 2 (1 was never released).
- v0.2 heard: "a great first version", but the breathing wind "way too loud": "barely perceptible in the background" (v0.3: about
  29 dB under the rest, A-weighted, from 8; it never leads a shell). Keep it there.
- v0.2's glowing spiral: "a bit 'ai' generated", "fairly predictable / unimaginative". So (v0.3): no spirals, tunnels, mandalas,
  symmetry, glow or iridescence; worlds that behave (look.c), two flat inks on a dark ground (MAZE and RAIN are in full colour, as he asked); REC never
  deals the same world twice running. New pictures: something odd with its own behaviour, not a pattern in new colours.
- v0.3 heard and seen: LIDS his favourite, "not bothered about fur" (so REC never deals it; GLO can). Asked for (v0.4): snails with round
  tips; "more definable morphable shapes in lids" (14 drawn outlines: refused, below); PICTURE
  on GLO; "an inverse drone mode ... binaurally different sounds" (GLO, SOUND: snail.c, the inverse); "expansive ambient reverb and
  granular multi tap tape delay" (FX: SPACE, SIZE, TAPE, GRAIN; from 0, 60, 0, 25). Settings version 3.
- v0.4 before its release: INVERSE "great just what I wanted" (leave it alone). LIDS' drawn shapes (hand, tree, hare...) refused: "more
  abstract ... just faces appearing out of the murk and melting away like ghostly images blurred apart". So look.c's lids: faces only,
  relief under a low light, no outlines, never quite clear. No pictures of things. "Have you got the processor measure when I hold home?":
  HOME held or tapped = CPU, PEAK, DROPS, FRAMES, saving (siblings: a tap).
- v0.4 on his FM-1: CPU 19, peak 21, drops 0, frames 23. Then asked for (v0.5): REC rolls the effects each time; LIDS' faces "too obvious",
  "somewhere between the random shapes and what we have now" (face_new's stray, half, own); EDEN, a third SOUND, "more orchestral ...
  psychodosed and coming round high as hell sitting on a cloud in heaven with angels floating past" (eden.h); "improve the visuals a bit more"
  (wet trails with light and shadow, heaped sand, finer lids); GLO K2 SPEED, K4 DRIFT ("density / panning and volume fades and just making
  more weirdness"); MIDI clock and notes "on the arp menu" (ARP twice; the siblings' words). Settings version 4. DRONE and INVERSE at
  SPEED 50, DRIFT 0, GRAIN 0, SPACE and TAPE to 60 stay bit for bit as they were: check with app/tools/render before and after.
- v0.5 published; at once asked for (v0.6): "something more outlandish ... a fourth sound profile and another visualiser ... go crazy ... mind
  blowing not just you copying tropes of meditation/psychedelia". BABEL first spoke: "a neat idea but I just don't like the voices ... uncanny
  valley and ai ... stick to music ... interesting original synthesis engines and a language like melodic framework". So (v0.7) RUNES, a fifth SOUND:
  runes.h, first words made of notes (gone, see below). BABEL kept, his idea, "default to fully wet reverb": shell_fx gives it SPACE 100.
  Never voices heard close. 
  Also asked for: reverb and delay that "go fully wet": SPACE and TAPE past 60 (plain, drain in snail.c).
- v0.7's first RUNES (never released, but pushed): "I like the plinky noise but there's this slow random pitched portamento kind of vocal moaning that
  is awful"; its second, interlocking loops: "I asked you to break the mould and you are using quite predictable tropes I want something really
  exciting". So the third (runes.h): drawings heard, plinks only, nothing held, no loop, no beat, NOTHING SLIDES. Its picture, SLAB, is gone (below).
- Asked for with it: "a 3d maze ... like the old 3d maze on windows ... but higher res"; "it would be cool if the binaural panning could place
  distant objects as you move around". So MAZE (look.c) and its things (snail.c, places). Its walls are our own: never Microsoft's pictures.
- Then, still before v0.7's release: "I want Eden to be big orchestra not mellow gongs" (eden.h, from scratch: no bells, no angels, nobody slides). "Drop slab
  script and fur" (gone). SAND: "audio waveforms waves in the shapes". MAZE: no runes on its walls; "mysterious dark smoky ... neon psychedelic
  lights ... horror but psychedelic"; "not strobe effects but maybe full screen colour flash"; "coloured light coming from round the corner";
  shown two mockups, comic and normal: "if you think comic is better go for it"; the figure "black and just the back of it disappearing round the corner so
  you never fully see it ... as if you are following it"; the lights "like a neon outline of where you have walked". Then of the comic look: "I don't like the newsprint dots"
  (smoke is smooth); the figure "more of a blurred mass", never appearing: "already ... disappearing so you barely see it when you turn a corner",
  "maybe have a shadow of it", "barely perceptible". GRAIN: "I can't really hear
  that grain is doing anything" (it only worked on the tape): now a cloud of its own, from 0. Settings version 5.
- And then: "when turning corners the detail on the wall vanishes I don't mind having smooth walls"; "make it like a liminal space like backrooms that would be
  awesome"; "weird stuff that isn't supposed to be there like in backrooms"; "a liminal sound personality". So MAZE is an empty building (doorways, strip
  lights, odd things of boxes: odd_put), and LIMINAL (liminal.h) the sixth SOUND, always in it at REC PICKS. Never the word "Backrooms" in the firmware: ours is its own.
- v0.7 published. LIMINAL heard: "isn't cheesy it's just a bit loud and droney", "sounds like a synth line". So (v0.8) its electric piano and held reed are gone:
  an out-of-tune upright piano and a plucked bass, struck and dying away; about 5 dB down; the lights and the maze's neon nearly gone in it. Hold nothing in LIMINAL.
- Asked for next (v0.8): "a raindrop visualiser ... droplets landing on water from above and the ripples expanding and merging into each other". RAIN (look.c): real water
  (the wave equation), each note a drop. (It first reflected a night sky and bare branches: refused, below.)
- And (v0.8): "one like maze but like a woodcarving lino carving walk through a winding forest path with the same shadow figure morphing in and out of the
  shadows round the corner". WOOD (wood.h): cuts that belong to things, never a filter; the figure is where the cuts are thinner.
- Then (28 December, still v0.8): "Sand isn't quite right now I want it to still be full screen sand being blown but just for the shapes appearing to be morphing more": sand()
  again from scratch, a surface; the sound's waves stay in the ridges. RAIN: "I don't think I want the trees reflected ... more psychedelic with neon colours in the water",
  "like neon paint dripping in and mixing and spreading": marbling (rain_stir). No yellow in it; bright paint flickers: count flashes after any change.
- v0.8 on his FM-1: WOOD "looks beautiful on the device but it's very jerky when going round a corner" (a bug: the view turned all at once at each step's end), CPU 31;
  MAZE 35 "and only 13 frames". So (v0.9): bands drawn while the last is sent, half the work in MAZE and RAIN (docs/MACHINE.md, Speed; the second core is there if ever needed:
  base/docs/SECOND-CORE.md). LIMINAL: "nice soft chords in the background which is great", but "very fast high notes ... a bit too much"; "the electric lights aren't quite right", with a
  recording of a real one, then "very soft and subtle": buzz_new, measured from it. "When I press stop in the sequencer the visuals keep moving": they stop. "A soft glow on the menu
  buttons which do something". "For sound can I get rec picks too": SOUND_PICKS, first on the knob, stored as 255.
- v0.9 on his FM-1: WOOD "only 7 frames", MAZE "16frames", "still a bit of shakiness and jumping" (25 to 30 had been reckoned: x86 instruction counts say little about this chip; never
  promise a frame rate, ask for HOME's DRAWING numbers). Asked for: MAZE "smoother edges" and "a bit more contrast". So (v0.10): wood.h and maze_band rebuilt; every edge in the MAZE soft; GAIN, BLACK;
  its floor and strip lights had been drawn at a quarter of their distance since v0.7 and slid past at the wrong speed: put right.
- Asked for next (28 December, v0.10): "I read a house at the bottom of a lake by Josh Malerman ... an underwater visual for like a sunken city with some underwater deep sea drones and
  distant noises and clangs". So FATHOM (fathom.h), the seventh SOUND, and SUNKEN (sunken.h), its picture (always together at REC PICKS). Ours, nothing of the book's. Metal, never whales or voices: nothing
  slides, nothing moans. The clangs are far off and have no edge. The one idea: a clang is a ring of light, and the windows come on behind it.
- v0.10 published. FATHOM heard: "the high krell type noises are a bit too loud and busy maybe softer quieter and sparser". They were small bubbles (28 a minute, each climbing nearly an octave) and the chain. So (v1.0, his number:
  "let's move to version 1.0 next"): three bubbles a minute, large, low, quiet, that don't climb; one blow in twenty a chain, an octave lower, shorter, softer; less ring at the top of the pipe. Keep FATHOM's top quiet and empty.
- v1.0 on his FM-1 (a photo of HOME, MAZE): CPU 32, PEAK 37, DROPS 0, FRAMES 23, DRAWING 9 28 7. "Maze looks fantastic now. And wood." Asked for (v1.1): "a button/key backlight brightness option on glo page two" (LIGHTS); menu
  buttons "solid medium brightness", the keys "brighter as they spread out and then dimmer as they collapse to the centre"; SUNKEN "too bright I would expect the bottom of the buildings to fade into gloom and not be able to see as far", "a bit
  jerky" (gloom, 11 squares' sight, drawn in bands); MAZE quicker if possible; SAND "remove the wind over the surface and just have the blobs moving and looking more sandlike" (no wind there again); "the sand and the lids and the trails
  and the wood should change colour" (inks_on); "what you would see if you strapped a camera under a passenger aircraft ... the top of the screen is forwards" (ALOFT) and "another sound bath to go with it" (STRATUS); "I'd like speed to be bpm if
  possible for syncing up meditation" (SPEED: FREE or 30 to 150; the breath is then counted in beats). Settings version 6. Not heard or seen by him yet.
- v1.1 published (28 December). Then he thought of a TrimUI Brick Pro (1024 x 768): a preview of MAZE at that size (WebGL, a private artifact, not in this repo) "looks fantastic", but "I might hold off for a bit and see what the fm2
  looks like" (M-VAVE's FM-2: no specs yet). Asked for (v1.2): "one more easygoing psychedelic happy one and one eerie bleak horror type one". Of my ideas he took WATCH and NIGHT SHIFT ("amazing you could subtly move things or take things
  away so it becomes like a sort of hypnotising memory game"; "needs to be scary too though"; footsteps "quite gentle please"), and gave his own for the happy one: "colour patterns that divide and mutate via a logic of mixing and cancelling creating moving
  micro and macro shapes kind of like triangular tiles so quite flat and have the music synchronised". So TILES (tiles.h, grid.h) and ADDER (adder.h); WATCH (watch.h) and NIGHT SHIFT (night.h). Always together at REC PICKS. WATCH never says what changed, and nothing in it
  happens suddenly: it frightens by waiting. TILES stays flat: no outlines, no light. Not heard or seen by him yet.
- v1.2 before its release: "With the triangles can it change colour palette with each rec": 24 sets, dealt in turn (paper_next), any of the four colours the ground; a shell keeps its own for a minute and a half.
- WATCH in the browser (29 December): "it just seems to be the same room over and over again with door in the same place can I have 6 different rooms please ... maybe have the entrance door hallway, staircase, kitchen, meeting room, office room". So six places, each its own shape
  (PLACE), all shown first; the sixth, the ring of small chairs, is my pick. NIGHT SHIFT: "I want dark drones and static", "I do like the liminal music you have though maybe it can come in now and again": drones and static lead, LIMINAL's own piano visits, by turns with the waltz.
- His next idea (not begun): *House of Leaves*, read twenty years ago: endless dark, a presence, a tunnel. What I offered, ours and nothing of the book's: bare black walls and one weak torch; the place changes size while you are in it (corridor, a hall with no walls in reach, a stair down
  that is far too long, a tunnel); the size is heard first, in the echo of gentle footsteps; the presence only as a dimming, one step too many, something very low. He said "Great sounds good".
- 2.0 (branch `two`, 29 December; `main` stays 1.2 until he publishes it). "I want an overriding narrative running through all visuals, the shadow entity lurking, the spiral shell to infinity ... micro changes. The entity follows you and you try to escape";
  "shells everywhere and an experimental mode where they blend and overlap ... like a non linear film" (FILM: film.h, story.h); "you could see the triangle picture on the wall of the maze or turn a corner and you're in the wood"; "zoom in on a window and enter it and be in the night watch";
  "impossible spaces ... you keep turning right and the rooms keep changing"; "the shell needs to be subtle though in the maze it could be the lights become more shell like" (never draw a shell there). Never explain the story, on the screen or in the manual beyond a hint. (There was a SHADOW knob: "I don't want the shadow menu it's confusing really want ui to be easy". STORY in app.c, 40. Fewer knobs, not more.)
- "2001 ... when they fly through Saturn's rings and it's like a bright kaleidoscopic rush": RUSH (rush.h): ours, written by the notes. Bright, never flashing.
- "generative so it doesn't repeat or get stale particularly with the audio it needs to regenerate and shift like a fever dream and blur together": DREAM, the last on SOUND (snail_melt; never BABEL). No silence between two sounds.
- MAZE "look less like rip off of backrooms": "a Tudor house with wood panelling etc and stuffed animals suits of armor and antique furniture"; then "two versions ... could flick between them". So MANSION (house.h, W_HOUSE; "can you call it mansion") and MAZE, one place: each its own picture; where the way goes round and round the rooms are by turns the one and the other.
- "a London tube train drawn in crayon with multicoloured people getting in and off"; "snails in the maps or details on the pictures and have them shift and change": TUBE (tube.h). No roundel, no real names. The wax must not move or flicker: only the lines tremble. Then: "less obviously London in colours maybe instead a muted train and platform colours and instead of people have coloured footprints entering and leaving the trains building up and overlapping and fading": so no people are ever drawn there. Seen: "there's a weird moving texture over the top please remove": the grain never moves by itself now, and the train has hardly any.
- "Can aloft swap to nighttime too with lights of houses and cars etc? And soft shapes of the fields?": it had a night, but five minutes in; now it may begin at dusk (acars, soft).
- "The void/labyrinth": VOID (void.h) and HOLLOW (hollow.h), always together at REC PICKS: his House of Leaves idea, nothing of the book's. A door to each turn of the stair, always the same, nearly. Footsteps gentle.
- v2.0-test1 on his FM-1 (29 December, evening; HOME): MANSION CPU 27, FRAMES 16, DRAWING 13 44 7; WATCH 21, 25, 19 7 15; RUSH 20, 25, 1 34 6; EDEN with MAZE **72**, 8, 26 81 1. Then, for test 2: WATCH "needs to flick visuals over to the next room
  not fade" (a cut, and the picture catches itself). RUSH "looks dreadful it's really slow and jerky" (at 25 frames: the picture barely travelled; rush.h again: a third of the work, lights that go by). MANSION "needs work when turning corners", "a bit too Minecraft": no boxes but
  joiners' (round.h), the panelling stays while we turn. FILM from MANSION to MAZE "was like a screen wipe ... I want to turn a corner and be in the maze", "if you can't do that do normal film cuts or cut to black": no cut (era_on), elsewhere black; never a wipe again. "I want film and dream to be the first of
  each modes and call them something more obvious like auto ... a press of rec on these modes to move to next transition": AUTO, first on both knobs; REC goes on (go_on). "The board leds aren't very bright", "the keys not the edit menu buttons": three levels of the keys' lamps, by LIGHTS.
- EDEN's orchestra halved in cost (sect_run: two players at a time, tables with slopes, the fifth player rests in a tutti, the choir at half rate): spectrum within 0.1 dB of before. FATHOM and NIGHT look heavy on a PC only through denormals.
- LIFT (in test 2): "being on a lift and the numbers changing and having lift music and the doors opening on different floors". lift.h (eleven floors; in AUTO one walks out of it, into the next picture) and muzak.h, always together at REC PICKS. The numbers stop making sense and the tune goes slowly wrong, over nineteen rides;
  then it is a lift in a building again. Not heard or seen by him yet.
- READ THE TESTS' WHOLE REPORT (grep FAIL /tmp/t.log): the first trial build of test 2 failed on something run_tests.sh had said in its first line.
- "Let's remove rec picks ... if auto is playing and you can press rec to move to the next scene": gone (stored 0 and 255 are AUTO). What it did, a sound with the picture that belongs to it, AUTO does (dream -> look_want). Where notes above say "at REC PICKS", read AUTO.
- v2.0-test2 published (29 December, 21:00). Then: "I think rush could be more of a spiral in keeping with the snail theme": RUSH was a shell seen from the end; then "can it come straight out so kind of suck you into it? Like going into a spiral tunnel": so it is a tunnel, dark far off, that bends (his wish: the ban on spirals was for a generic one). What flashes there is whatever goes by at the screen's edge, streaks or lights: out there keep it to colour, not brightness; count after any change.
- "Can we get the corner turning to be faster in maze and mansion?" (after test 2): about 1.75 s a corner, from 2.85, quickest in the middle of it. It is as fast as it can be with no block of the screen past 3 flashes a second (at 1.5 s, 4).
- And: "zoom cuts from the rush should be round" (F.round_); "doing a zoom/shrink cut to watch, maze or mansion can you make it into a picture on the wall? Or zoom into a picture on a wall or a window?": film_hang (what shrinks comes to hang on the wall we stand before, or on the board in WATCH's meeting room, and stays
  there), F_DIVE (at the end of a stretch, up to the picture and into it: it is where we were before), and out of WATCH by a window, a door or whatever hangs there (watch_place). "Do we still have the shadow entity?": yes; tell him where, if he never sees it make it stronger.
- Found by the menu script failing once in many: in test 2 SOUND turned from AUTO did nothing one time in eight (it asked whether the shell's own sound was the one chosen, not whether what is heard is). A test that fails once is a bug until it is explained.
- Asked for next: "another zone of waves washing up on a beach like overhead view kind of like the aeroplane one but closer to the ground. Could wash up shells?": SHORE (shore.h, surf.h; the sound's surf is about 10 dB under its notes in the middle: he once found a wind far too loud). Footprints that nobody made belong to the story. Not seen or heard by him yet.
- Then of SHORE's look (30 December): "I was thinking a pointillist type painting": shore.h is dots only, each of one pure colour (sand's lie still, the sea's ride on the wave; shadow, foam, shells and footprints are dots too). Never blend it back to a photograph. White dots that go by are flashes: count after any change.
- At once, of the painted SHORE: "Looks great, maybe the waves can change shape and then leave behind a damp shadow of the entity?" (shore_kind: five kinds of wave, each turning into another as it comes; H_.fig: every few waves one goes round somebody, lets go slowly, and they dry from the outside in); "can we flip it the other way
  around too so have the sea come from the bottom up?" (by turns: K.w_sea, the bottom first); "Shells are too big" (half the size: keep them small). Keep shells off the figure. "The shadow is too dark in the beach": half as dark now; a shade more than wet sand and no more.
- v2.0-test3 published (30 December, 11:35). Then: "Another idea for a visual is a book with pages turning but blank pages and then have an image of one of the other shells and you can zoom into it in auto mode to switch. Or even turn
  the page as a screen wipe transition. Sound could be delayed papery wooshes and creaks binaural": BOOK (book.h, leaf.h, plates.h; paper.h), the last on both knobs, always together in AUTO; BY_PAGE, a page turned as a cut (his own wish: the one wipe
  there is). Mostly blank: keep it so. Pages about 10 dB under the chords; the reader's shadow fainter than elsewhere. Not seen or heard by him yet.
- v2.0-test4 published (30 December), then (31 December) "Let's move to the main build now it's all working"; and, while that was being done: the book "will show the image on the page then turn a page and reload it again" (at AUTO there is one print a visit, and it is where we go);
  "it could be front cover of the book says snails and then the book open up on to that" (cover_paint, F.cover: switched on, with both at AUTO); "pressing rec on auto ... freezes or slows down a bit and goes blurry" (look_cut: a dip to black, half a second; look_next, with the still, is only for when it goes on by itself);
  "frame rate is dipping to 15 on some shells" (SAND 40 %, ALOFT, RAIN 20 % lighter by x86 count; MANSION and MAZE as they were: ask for HOME there); "the breathing lights on the keys is the wrong way round ... brighter as it expands to the outer sides, bright there, and only hits full brightness in the middle when it's hit the sides,
  then collapse back to dim in the middle" (lights); RUSH, TUBE and MANSION "don't have their own sound on the sound knob" (scenes.h); SHORE's sound "very low bit rate sounding like a bad mp3 the waves are very rough" (noise is made at 22 kHz and pink, never plain white at 11; no GRAIN on it). None of it heard or seen by him yet.
- v2.0 PUBLISHED (31 December, 16:09 UTC), from `main`. Then, playing it in the browser (emu/): "I thought we were going to have a book cover on boot up with snails as the title?" It had only been so with PICTURE at AUTO, and what was
  picked once is remembered (keep, app.c). So (for 2.1) the cover comes first at every switch-on (look_cover), and opens on to whatever was chosen. When he says a thing should happen at start-up, try it with settings kept, not only as new.
- For 2.1 (1 January 2027): "a full big sweep and optimise performance and continuity ... glitches on the book like the image will flash briefly before loading ... zooms and cuts don't line up very well so it spoils the smoothness of the narrative ... some of them start at the same time like the house of leaves always
  starts at the same part of the tunnel". How it was found: /tmp tools that ran the film for hours and listed every frame that differed from the one before far more than its neighbours did; then looking at each. Found and put right: a print was gone for a frame as its page began to turn, and again as we went in; prints were fixed plates and never where one came out
  (now AHEAD: film.h, story.h); REC's quick cut undone where the sound had a picture of its own; RUSH's colours jumped every ten seconds; the maze's light jumped where its map joins up; the beam over a doorway vanished as one came to it; rooms turned from office to oak in plain sight (in_sight); ALOFT's land and SUNKEN's windows
  changed when the sound did (K.own, not K.seed); the tiles were swept away when the sound changed (becoming); the lift's doors; the shape in SHORE's wave. RAIN's paint moved in every other frame, which took three times as long. VOID, WATCH, LIFT, TUBE, SUNKEN, WOOD, SHORE, LIDS, TRAILS, HOLLOW begin differently each time.
  In the maze and the mansion at AUTO the next place's picture hangs ahead, its sound begins, and we walk in ("zoom into a picture on a wall"). None of it seen on an FM-1 yet. TILES and TRAILS are never printed (ahead_not).
- After any change to a picture, run the film and look for frames that jump: a picture must never go by what the sound is made from (use K.own), never change what can be seen, and come up from nothing.
- THE PROGRAM'S LIMIT IS 581,564 BYTES (APP_SLOT), not 581 KB: test 4 was 579,420. So what is only wanted once in a while is COLD_FN (small, not quick): mark new born-code so (never what runs for every block or every frame), and look at the trial build's image size.
- Settings version 7 is out (in v2.0-test1): PICTURE's and SOUND's stored numbers are fixed; the knob's order is apart from them (knob_of, picture_at): new pictures are added at the end of PICTURE.
- Found on the way: from EDEN on, DRONE or INVERSE after any other sound kept its last block going round in the reverb (born clears it now).
- v0.6's release has no files: refused for 244 bytes of pool (tests/run_tests.sh now counts memory).
- Visuals that help the state. Binaural sound (asked for during v0.1): true binaural beats and sounds round the head.

## Rules

- Nothing sudden: no hard onsets, no clicks, no flashing. The beat is never shown on the screen (photosensitivity: keep every
  block of the picture under 3 flashes a second, docs/SCIENCE.md).
- Honest claims only: docs/SCIENCE.md says what the evidence is worth. No medical claims anywhere.
- `sh tests/run_tests.sh` before every push. The device build only runs on GitHub, when the owner publishes a release: no local
  device compiler. Freestanding C: no size_t, memmove, stdio or libm; floats only.
- To release: give the owner https://github.com/TheGrizard/Snails/releases/new?tag=vX.Y, pre-release unticked, then check both workflows.
- v0.1's release has no files: its build refused `__asm__ volatile("" : : : "memory")` (only `"" ::: "memory"` is allowed). It compiled and
  fitted (image 114 KB, pool 238 of 336 KB). run_tests.sh now runs the build's own source rules. First installable release: v0.2.
- The device's compiler gives up on a function past 128 KB ("imm out of range (imm17m2)", 2.0's first try): every engine and picture is OWN_FN (noinline), and run_tests.sh measures. A trial build that publishes nothing: `gh api -X POST repos/TheGrizard/Snails/actions/workflows/release.yml/dispatches -f ref=BRANCH`; do that before he publishes. Test builds: tag vX.Y-test1, pre-release ticked (own installer at /test/).
- Settings carry a version: migrate, never lose. The owner is a musician, not a programmer: plain words.
- When the sound changes, rebuild `web/index.html` (web/build.sh) so he can hear it in a browser.
- Not yet measured on an FM-1 (ask him for HOME's numbers): Eden's, Babel's, Runes', Liminal's, Fathom's, Stratus', Adder's and Night shift's CPU; FRAMES and DRAWING for anything but MAZE (v1.0: 23; 9 28 7), SUNKEN, ALOFT and WATCH above all; how bright LIGHTS' steps look, MIDI with real gear, how the low end sits on its speaker.

- Memory (v1.1's build): program 348 of 581 KB; pool 335.1 of 335.9; RAM 96.4 of 98.3. Pictures share one 46 KB, sounds one 24 KB: a new one costs only its code (25 to 45 KB a pair).

## Map

docs/MACHINE.md. `app/tools/render SEED SECONDS OUT.wav [organ 0-7 | -1] [skip s] [0 drone 1 inverse 2 Eden 3 Babel 4 Runes 5 Liminal, 6 Fathom, 7 Stratus, 8 Adder, 9 Night shift, 10 Hollow, 11 Lift, 12 Shore, 13 Book, 14 Rush, 15 Tube, 16 Mansion] [SPACE SIZE TAPE GRAIN] [SPEED DRIFT]` for one shell or one organ alone.
