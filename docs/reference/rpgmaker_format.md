# RPG Maker files

reddo takes the data files of RPG Maker MV and MZ. Those are the `.json` files in the folder `data` of a project.
They have the maps with their events, the tilesets, the actors, the items and the other lists of the database.

```bash
reddo import data/Map001.json
reddo export data/Map001.map out rpgmaker
```

The first line writes the text `Map001.map` beside the file, and the second one writes `out/Map001.json` from the text. A
file that is no map gives a text with the end `.asset`, as `Tilesets.asset`. The new file has each byte of the first one,
as long as nobody changed the text. A change of the text changes only its own place in the file.

The editor of RPG Maker writes the tiles of a map as one long line, and each event as one line. Git then shows a change of
one tile as a change of all of them. In the text, each row of tiles has its line, and so has each value of a command.

The files of older versions are binary. There is a page for [XP, VX and VX Ace](rpgmaker_ruby.md), and one for
[RPG Maker 2000 and 2003](rpgmaker_lcf.md).

A game does not play the text. It plays the [map for a game](#the-map-for-a-game), which the import writes beside it.

## A map

```text
format rpgmaker
map autoplayBgm false autoplayBgs false battleback1Name "" battleback2Name "" :
  bgm object name "" pan 0 pitch 100 volume 90
  bgs object name "" pan 0 pitch 100 volume 90
  set disableDashing false displayName Harbor encounterList [] encounterStep 30 height 2 note ""
  set scrollType 0 specifyBattleback false tilesetId 1 width 3
  data :
    2816 2816 2816
    2816 2850 2816
  end
  events list :
    item null
    event id 1 name EV001 note "" :
      page :
        image object tileId 0 characterName Boat direction 2 pattern 1 characterIndex 0
        command code 401 indent 0 :
          parameters list :
            item "The boat is ready."
          end
        end
        command code 0 indent 0 parameters []
      end
      set x 1 y 1
    end
  end
end
```

- `map` has the members of the file, with their names in RPG Maker. A member with a value stands on its line or on a line
  that begins with `set`.
- `data` has the numbers of the tiles, one row of the map on each line. A map has six layers, one after the other. Those
  are four layers of tiles, then the shadows, then the regions. Each layer has `height` rows.
- `event` is an event, and `item null` is a number that no event has. `page` is a page of an event.
- `command` is a command of a page. `code` tells what it does, and `indent` is its depth.

## The map for a game

An import of a map in its project also writes two files for a game:

- `Map001.game.map`, [a map text](map_format.md) with the words of Tiled.
- `Map001.game.png`, the image of its tiles.

```text
map harbor Map001.game.map
```

The import takes the tileset from `Tilesets.json` beside the map, and its images from `img/tilesets`. RPG Maker makes an
autotile from four quarters of its image. The new image has each of these tiles whole, and only the tiles of the map. The
side of a tile is `tileSize` of `System.json`, else 48 pixels.

The layers have these names, and a layer with nothing in it stays out:

| Layer | What it has |
|---|---|
| `layer 1` to `layer 4` | the tiles that go under the characters |
| `shadow` | the shadows, between the second layer and the third one |
| `table edge` | the edge of a table that goes down into the next cell |
| `events` | an object for each event, with its name and its place |
| `over 1` to `over 4` | the tiles with a star, which go over the characters |
| `passage` | the passage of each cell. This layer does not show |
| `region` | the region of each cell. This layer does not show |

Water moves as it does in RPG Maker, with half a second for each picture.

An event has no type, and thus it puts no instance into the game. Give it the type of an object to do so. The pages and
the commands of an event stay in the text alone.

### The flags of a cell

The tiles of a cell give one passage together, and the layer `passage` has it as flags. A game asks for them, as in
`tile.player.ladder`:

| Flag | The cell |
|---|---|
| `solid` | has no open side, and it stops an instance |
| `no_down`, `no_left`, `no_right`, `no_up` | has that side closed, and another one is open |
| `ladder`, `bush`, `counter`, `damage` | has a tile with that mark |
| `no_boat`, `no_ship` | lets no boat or no ship in |
| `no_landing` | lets no airship land |
| `terrain_1` to `terrain_15` | has that terrain tag |
| `region_1` to `region_255` | has that region |

`solid` stops each solid instance. The four closed sides stop one that
[walks from cell to cell](game_walks.md), and the other flags are for the rules of the game. A map can have 512 flags, which is more than all the regions and the terrains
of RPG Maker need.

### What stays out

- The import writes no map for a game where the tileset or one of its images is not in the project. It says so.
- An image that RPG Maker encrypted does not read.
- The parallax picture, the music and the encounters stay in the text alone.

The maps of [XP, VX and VX Ace](rpgmaker_ruby.md) go the same way as these, and so do those of
[2000 and 2003](rpgmaker_lcf.md).

## Another file

A list of the database is an `asset list`, with an `item` for each thing. The first item is `null`, as the numbers of RPG
Maker begin with 1:

```text
format rpgmaker
asset list :
  item null
  item object id 1 expanded false name Harbor order 1 parentId 0 scrollX 0 scrollY 0
end
```

A value with other values inside it is an `object` or a `list`. [GameMaker and LDtk files](engine_format.md) has more on
those two words, as their texts have the same form.

## The lines of a file

RPG Maker writes each file with fixed line ends. Some tools for a project write the same data with each value on a line of
its own, with an indent of 2. The first line of the text is then `format rpgmaker variant 1`, and an export writes the file
in that form. Take the words `variant 1` away to give the file the lines of RPG Maker.
