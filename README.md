# Escape from Grid City

A wireframe stealth game for the CHGame. You're stuck in a VR training sim:
each room is an 8×8 isometric grid with guards on patrol. Grab the keycard,
reach the exit pad, and don't get seen. Data crystals hide in hard-to-reach
corners, each holding a log; find all 7 to unlock active camo.

![gameplay](docs/gameplay.gif)

![box art](docs/cart.png)

| | | |
|---|---|---|
| ![crystal](docs/media/crystal_pickup.gif) | ![Null Harbor](docs/media/null_harbor.gif) | ![the Archivist](docs/media/archivist.gif) |

![screenshots](docs/media/screenshots.png)

Version 0.57 has twelve rooms (VR-01 to VR-12) on a city map, five items,
security cameras, and bodies you can drag out of sight. The camera is
zoomed to 2x and follows you; walls between you and the camera turn into
dotted wireframes; an alert pulls the camera back to show the whole room.
Seven rooms hide a data crystal; bring them all out to open a secret room.
Clear that, and a second district opens: Null Harbor, ten more rooms with
drones, dogs, heavies and snipers, and someone waiting at the end of it.
Radio calls between rooms tell a story that doesn't stay put.
It's playtested on real CHGames (Rev0), sound included.

## Controls

| Button | Does |
|---|---|
| D-pad | Move. Up is up the screen; press two directions together to move along a wall. |
| Hold A | Sneak: slower, quieter, and ducks under lasers |
| B | Use the equipped item (with bare hands: a takedown from behind) |
| Hold SELECT | Item menu (pauses the game). Up and down to choose; let go of SELECT to equip it. |
| START | Pause: an overhead map of the room, live (walls, the exit, the keycard and crystal, lasers, cameras, every enemy with a tick the way it faces, and you, blinking). B goes back to the city map. |
| START, double tap | Back to your hands: puts away whatever is equipped, an aimed pistol too, without firing |
| START, held 3 s | Back to the SD menu |

## How it plays

- **Guards** walk their patrol loops and stop at each corner to look around.
  Their vision cone is drawn on the floor (yellow). Walls and crates block it.
- **Noise:** walking can be heard about 1.5 tiles away, sneaking only from
  very close. A guard who hears you shows "?", walks over to check, then
  goes back to patrolling. The HUD shows CAUTION.
- **Seen:** the guard shows "!", needs a split second to react, and then
  every guard comes for the spot you were last seen. The room turns red and
  an evasion timer counts down from 10. It resets whenever any guard sees
  you. Break line of sight and it runs out. If a chasing guard reaches you,
  you're CAUGHT.
- **Lasers** are at standing height, so you have to sneak to get under them.
  Walking into one sets off an alert.
- **Takedown:** press B within reach of a guard's back. KO'd guards stay down.
- **X-ray:** a wall between you and the camera is drawn as a dotted
  wireframe with a solid footprint on the floor, so you can always see
  yourself and where the wall stands. Guards behind a wall are drawn
  as dotted outlines.
- **Characters** come in two sizes. At 2x they are 10×22 pixel sprites with
  a walk, a crouch and a crouch-walk, plus poses for the knife swing,
  aiming and dragging a body. Guards turn their heads while they look around.
  The zoomed-out alert view uses the original 9×15 sprites. There are front
  and back views, mirrored for the other two directions.
- **Rank:** S means no alerts and under the room's par time. A means no
  alerts. B, C and D mean 1, 2 and 3+ alerts. You can also earn GHOST
  (no alerts) and SILENT (no takedowns). The best rank for each room is
  saved.

## Data crystals

![data crystal](docs/crystal.gif)

- Seven rooms hide a **data crystal**: VR-03 (between the blocks where the
  patrols cross), VR-06, then every room from VR-08 to VR-12. Each sits
  somewhere risky: behind a sentry's line of sight, at the end of a
  camera's corridor, across a camera-watched corridor.
- Walk over it to pick it up. It only counts if you reach the exit pad with
  it: get caught and it's back where you found it.
- It spins over its tile. Behind a wall it shows through as a dotted glint,
  so you know a room has one before you can see a way to it. The HUD shows
  a hollow mark next to the room name while it's still in the room, a
  flashing one while you carry it, and a filled one once it's yours.
- Each crystal you bring out unlocks the next **data log**: a message from
  the stranger on 915.0, in order, whichever room it came from. Read it
  from the results screen.
- The city map marks each crystal room (filled once yours) and counts them
  at the top. With all seven, **VR-00, the core**, rises on the map below
  the first column (press down from VR-09). Clearing it plays the ending.
- Saved in the top bit of each room's save byte. Holding all seven also
  gives you the camo.

## Null Harbor

![Null Harbor](docs/harbor.png)

Clearing VR-00 opens **Null Harbor**, the city outside the grid: ten rooms,
NH-01 to NH-10, drawn in amber wireframe with rain falling through them.
On the map, SELECT switches between the two districts. Three of its rooms
hide crystals (NH-04, NH-07, NH-10).

| Enemy | First seen | What's different |
|---|---|---|
| Drone | NH-01 | Flies its route straight over walls and crates, and sees a wide circle below it over any wall. Doesn't hear. Out of reach of takedowns and the knife: only a dart brings it down. Chaff blinds it. Holds its route in an alert. |
| Dog | NH-03 | Runs half again as fast as a guard and hears further. Smells you within about a tile and a quarter, through the camo, whichever way it faces. |
| Heavy | NH-05 | Armoured: a takedown or the knife just turns him round and raises the alert. Takes two darts. Slow. |
| Sniper | NH-07 | Stands his post with a sight seven tiles long and very narrow, and a red dot where it ends. A noise turns his aim, not his feet. Holds his post in an alert. |

A room's enemy kinds are the top four bits of its `GuardDef.n`
(`DRONE | 2`: a drone with two waypoints), so they cost no room data.

## The story

Before some rooms a radio call comes in: Colonel Hale, your handler on
141.80, or Echo, a voice on 915.0 that says Hale is lying. Each plays once
(A shows the rest of a page, then turns it; START skips). Who to believe
is the game.

The last room of Null Harbor, NH-11, holds **the Archivist**. Before the
fight he reads you: the save's counts (how often you've been caught, how
many guards you've put down, the crystals you left behind) and **the other
games on your SD card**, by title: up to three of them, a line each. He
knows bateske's casino games (cards, chance, chess and checkers, words,
tiles), Vector Zone, Skylark, Gunn Co., Circuit Panic, Time Brawl, Ember
Hollow, and anything with THEFT or BALL in its title; a card of games he
doesn't know gets a shrug for the first one. In the room he sweeps his gaze from
between the pillars; if it touches you, he has read you. He sees every dart
coming and blinks to another pillar, unless chaff is jamming him: three
darts under chaff bring him down. The room hands out 9 darts and 4 chaff.
Run out of either and he drops a pack where he stands, every time: one
chaff, or three darts.

**The ending asks a real question.** With every crystal from both
districts (7 + 3), you're offered a choice, and one answer **really erases
your save**. It says so on screen before you choose. After the last page
the screen fades out to the title, and the map starts over in Grid City.

## Dev mode

On the title screen, press **up up down down left right left right B A**.
DEV MODE shows in the corner and a chime plays. Until you switch the
CHGame off, every room starts with every item (camo too) and at least 6
darts, 4 decoys and 4 chaff. The same code turns it off again.

## Saving

Your best ranks, crystals and counts are saved every time you clear a room
or get caught. **Put `GRIDCITY.SAV` in the top folder of your SD card (not
in `GAMES`)** and the save goes there, where it's safe from other games.
Copy it once and leave it: copying the blank file again wipes the save.
Updating the game doesn't touch it.

Without that file the save goes in the console's own memory. That holds only
the last two saves of *any* game, so playing something else can erase it.

The title screen says which one you have: `CARD SAVE`; `NO SAV FILE` (the
card works, but `GRIDCITY.SAV` isn't in its top folder); `NO CARD` (no card,
or not FAT32/FAT16); or `SAVE FAIL` if nothing would take the save. The first start with the file copies
in whatever save the console still has.

## The SD card

At start-up the game reads the titles of the other games on the SD card
(`GAMES/*.CHG` and one level of folders, from each file's header;
`CardScan.cpp`, using CHSd's read-only FAT reader). Someone will have
something to say about them. No card, or a card it can't read, is fine.

## The camera

![alert zoom](docs/alert_zoom.gif)

- In play the camera is zoomed to 2x (a tile is 32×16 pixels) and follows
  you, easing after you rather than snapping. It stops at the room's edges.
- When an alert starts, it eases out to the whole room at 1x in 0.4 s, so
  you can see every guard while you run. When the alert ends, it eases back
  in on you.
- A guard off screen gets a small arrow on the screen's edge, pointing at
  him. It flashes red and yellow while he can see you, is checking a noise,
  or is chasing you.

## The city map

![map](docs/map.png)

After the title screen you get the city map. Rooms sit four to a row,
and the final room is the red tower. Green rooms are cleared, the cyan one
is next, and grey ones are locked. Clearing a room opens the next one. Use
left/right to move one room and up/down to move a row. The panel shows the
room's best rank and any new item or cameras it has. Best ranks are saved.

## Items

![items](docs/items.gif)

Each item is handed out in its own room, and you keep it after that. Ammo
refills at the start of every room.

| Item | Room | B does |
|---|---|---|
| Hands | from the start | Takedown from behind a guard who isn't chasing you. Next to a knocked-out guard, B picks him up to drag him; B again drops him. Dragging is slow. |
| Knife | VR-03 | KOs a guard in front of you from any side, even one chasing you, but you have to be close |
| Pistol (3 tranquilizer darts, 4 in Null Harbor) | VR-04 | Hold B to aim: a laser sight comes up and swings toward whatever direction you hold on the D-pad, and brackets lock onto a guard in its path. Release B to fire. It's suppressed, but guards nearby still hear it. |
| Decoy (2) | VR-06 | Throws a beeper up to a tile and a half ahead. For 8 s it pulls in any patrolling guard within 3.5 tiles. The first guard to reach it breaks it. |
| Chaff | VR-09 | Throw it and every camera goes to static and every laser goes dark for 5 seconds. Guards aren't affected. Two per room. |
| Camo | all 7 data crystals | While it's equipped and you stand still, you fade to a shimmer: guards see you only from close up, and cameras not at all. Sneaking, it flickers: cameras and drones still miss you, but guards, dogs, heavies and snipers see you as usual. Walking shows you to everything. |

KO'd guards don't stay hidden: a patrolling guard who sees a body walks
over to it, and if it's still there when he arrives, he wakes it up. Drag
bodies behind walls, out of the patrol routes.

## Cameras

Cameras hang on the wall and sweep back and forth. Their purple cone sees
further than a guard (4.5 tiles) but is narrower. If one spots you, the
whole room goes on alert. Camo fools them while you're still or sneaking,
and chaff blinds them for a few seconds. Nothing can knock them out.

## The rooms

| Room | What it teaches |
|---|---|
| VR-01 | One patrol: sneaking and the keycard |
| VR-02 | Two patrols and a laser to crouch under |
| VR-03 | Knife: two patrols cross the only way through |
| VR-04 | Pistol: a sentry watching the corridor, a laser in one gap |
| VR-05 | Open floor: three guards, little cover, and three darts |
| VR-06 | Decoy: a sentry standing on the exit |
| VR-07 | The maze: tall walls (rely on the x-ray), three guards, a laser line |
| VR-08 | The gauntlet: three guards, both gaps lasered |
| VR-09 | A camera sweeping the long corridors, one guard on a loop |
| VR-10 | Two sentries facing each other: knock one out and the other sees the body. Drag it. |
| VR-11 | The watchtower: two cameras over a field of pillars, two patrols |
| VR-12 | Everything at once: three guards, two cameras, two lasers |

## Files

| File | What |
|---|---|
| `GridCity.ino` | setup, the frame loop, screen flow, sounds, saving, debug commands |
| `config.h` | version, frame rate (30), palette slot names |
| `Rooms.h` | the rooms as text maps, plus the title skyline |
| `Game.h/.cpp` | the rules: movement, collision, guard AI, sight, noise, alerts, ranks. No drawing |
| `Render.h/.cpp` | the isometric renderer, HUD, title, results and caught screens |
| `Sprites.h` | the character sprites, generated by `tools/sprites.py` (don't edit by hand) |
| `tools/cart.py` | the box art in the SD menu: run `chgame boxart` to redraw `docs/cart.png` (`chgame export` puts it in the CHG file) |
| `docs/media/` | screenshots, GIFs and a 16:9 thumbnail (`thumbnail_16x9.png`) for sharing |
| `tools/sprites.py` | the sprites as text art: the small sheet, and the 2x sheet built from shared parts (head, torso, legs). Run it to regenerate `Sprites.h`, `docs/sprites.png` and `docs/sprites2x.png` |
| `CardScan.h/.cpp` | the SD card: the other games' titles, and the save file |
| `SdWrite.h` | CHSd's card driver, plus writing a block |
| `GRIDCITY.SAV` | the blank save file for the SD card |
| `tools/scripts/` | simulator scripts, and [notes on testing](tools/scripts/README.md) |

## Making a room

Rooms are text in `Rooms.h`. Each one's floor is 8 strings of 8 characters,
in the `Floors` array, in room order (the room's `floor` number points at
it); the title screen's skyline is the last one:

```
'.' floor     '1'-'7' wall/crate that many levels high (8 px each)
'P' start     'K' keycard     'E' exit pad     'C' data crystal
```

The compiler packs each floor into 32 bytes, 4 bits a tile (`pack()`, a
`constexpr` function), so the text costs no flash. `Floors` is a template
so the three files that include `Rooms.h` share one copy.

Row 0 and column 0 are the back of the room, so tall walls go there. Walls
near the front hide the floor behind them (the x-ray helps, but keep them low).
Guards are a list of up to 4 waypoints `{ {x...}, {y...} }`. A guard with a
single waypoint is a sentry that sweeps back and forth around the `face` you
give it. They path around
walls on their own (a breadth-first search over the 64 tiles), so a waypoint
only needs to be a floor tile. A laser is two tiles in one row or column.
`parFrames` is the S-rank time limit (frames at 30 fps), and `item` is the
item the room hands out for the first time. Cameras go last:
`{ x, y, face, sweep }`. The camera hangs on the wall above that floor tile,
so put it next to a back wall.

## How the renderer works

- At 1x a tile is a 16×8 diamond, so the 8×8 floor is exactly 128 px wide.
  The projection takes a zoom (`Z`, in 1/16: 16 is 1x, 32 is 2x) and an
  origin set by the camera each frame (`cameraApply()`).
- Lines are clipped to the play area before they're stepped, and wall
  columns wholly off screen are skipped, so a zoomed room costs about what
  the 1x view did.
- Walls are drawn back to front by diagonal (x+y): the painter's algorithm,
  no depth buffer. Each actor is drawn right after its own tile's diagonal,
  so walls in front cover it.
- Faces that a neighbour of equal or greater height would hide are skipped,
  so a run of tiles reads as one wall.
- A wall column in front of the player (a later diagonal) whose silhouette
  covers at least 3 px of the player's sprite is drawn as a dotted wireframe
  with no fill instead (`ghostly()`).
- Every actor is then drawn again, outline pixels only and every other one. On a visible actor
  that changes nothing; behind a wall it's the x-ray.
- Vision cones are 9 rays marched through the grid until they hit a wall,
  then filled as dithered triangles, so they're cut off correctly by walls.
- In an alert, two palette slots (floor grid and background) turn red, so
  the effect costs nothing to draw.

## Size

Nearly full: the program is 50,200 B (rev1 50,220 B), and saving to the
console's memory needs it at 50,432 B or less. Static RAM is 14 KB of
18.4 KB. v0.57 made room by packing the floors (728 B) and leaving the
blank rows off the top of the sprites (268 B; they're drawn up from their
bottom row, so nothing moves).

## Building and uploading

The Arduino IDE needs the sketch folder to match `GridCity.ino`, so clone
the repo into a folder named `GridCity`:

```bash
git clone https://github.com/bitb4nger/EscapeFromGridCity GridCity
```

With the CHGame repo's tools installed (`pip install -e .[sim]` in its root):

```bash
chgame --sketch path/to/GridCity build              # size report
chgame --sketch path/to/GridCity upload             # over USB
```

Or open `GridCity.ino` in the Arduino IDE with the CHGame board selected
and upload.

For the SD menu, copy `GRIDCITY.CHG` to the card's `GAMES` folder, and
`GRIDCITY.SAV` to its top folder the first time. `GridCity.chgame` is
the shareable cart.
