# Testing notes

Scripts for the CHGame simulator (`chgame run`), or a `--debug` build on the
board:

```bash
chgame --sketch path/to/GridCity run tools/scripts/tests.txt out/tests
chgame --sketch path/to/GridCity run tools/scripts/story.txt out/story --card card.img
```

`--card` takes a card image; CHSd's `tools/fatimg.py build` makes one.

| Script | Covers |
|---|---|
| `tests.txt` | takedown, keycard, exit, lasers, speed |
| `items.txt`, `stage1.txt` | each item and the item menu; chaff, camo, the card's games (`--card`) |
| `v03.txt`, `rooms.txt`, `harbor.txt` | the city map, dragging, cameras; every room; Null Harbor |
| `crystals.txt` | pick up, results, logs, map, VR-00 |
| `story.txt`, `v054.txt`, `darts.txt` | calls, the Archivist, the ending (`--card`); double-tap START and the chaff and darts he drops |
| `save1.txt`, then `save2.txt` | saving to the card (`--card`, the same image holding `GRIDCITY.SAV` for both) |
| `v057.txt` | the Konami code's dev mode, the Archivist on three of the card's games, and the erase ending's fade back to the title (`--card`, an image with several games in `GAMES/`) |
| `camera.txt`, `poses.txt`, `detect.txt`, `fixes.txt` | follow, x-ray walls, alert zoom; the 2x poses; sight; old bugs |
| `gameplay.txt`, `items_gif.txt`, `crystal_gif.txt`, `zoom_gif.txt` | the GIFs |

## Debug commands

| `say` | Does |
|---|---|
| `G` | prints the state |
| `W x y` | warps you |
| `R n` / `V n` | starts room n without / with its radio call |
| `U g x y f` | parks guard g on a tile, facing f |
| `C n` / `X n` | the first n rooms cleared / the first n crystals held |
| `E n` | equips item n |
| `O` | loads the save again and prints it |
| `Y` | prints the card's games and the save's counts |
| `Z` | knocks the Archivist out |

P, Q, S, K, L and N are taken by the library's protocol.

## Radio calls in the code

Calls are `CALLS` in `Rooms.h`; each is heard once (bit 6 of the room's save
byte; bit 7 is its crystal). The Archivist's reading is put together from the
save and the card's titles in `readMind()`, with `put()` and `num()` rather
than `snprintf`, which would cost about 5 KB. What he says about other
games is `GAMES`, one string: each line's title keys, `\2`, the line, `\1`
(no pointer table, which saved about 120 B).
