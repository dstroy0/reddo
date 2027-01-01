# RPG Maker 2000 and 2003

RPG Maker 2000 and 2003 keep a project in binary files. reddo takes three kinds of them:

| File | What it has |
|---|---|
| `Map0001.lmu` | a map, with its tiles and its events |
| `RPG_RT.ldb` | the database: the actors, the skills, the items, the enemies, the terms and the common events |
| `RPG_RT.lmt` | the tree of the maps, with the music, the encounters and the start of each |

```bash
reddo import Map0001.lmu
reddo export Map0001.lmu.lcf out rpgmaker
```

The first line writes the text `Map0001.lmu.lcf` beside the file, and the second one writes `out/Map0001.lmu` from the
text. The new file has each byte of the first one, as long as nobody changed the text. A change of the text changes only
its own place in the file.

A game does not play the text. For a map, the import also writes a [map for a game](#the-map-for-a-game).
The newer versions of RPG Maker have other files: [XP, VX and VX Ace](rpgmaker_ruby.md), and [MV and MZ](rpgmaker_format.md).

## A map

```text
format lcf
Map chipset_id 1 width 3 height 2 :
  lower_layer :
    5000 5000 5000
    5000 5001 5000
  end
  upper_layer :
    10000 10000 10000
    10000 10012 10000
  end
  events :
    Event 1 name "Boat" x 1 y 1 :
      pages :
        EventPage 1 character_name "Vehicle" :
          move_route :
            move_commands :
              move 32 5
              move 34 "Vehicle" 2
            end
          end
          event_commands :
            command 10110 0 "The boat is ready."
            command 10 0 ""
          end
        end
      end
    end
  end
end
```

- `format lcf` is the first line. The next one has what the file is: `Map`, `Database` or `TreeMap`.
- A member has the name that [EasyRPG](https://easyrpg.org) gives it in its library liblcf, and then its value. The file
  has a number in place of that name.
- Members with one short value stand on the line of their record. Each other one has a line of its own in the body, which
  begins with `:` and ends with `end`.
- `Event 1` is a record of a list, with its number.
- A layer has a line for each row of the map.
- A line that begins with `;` is a comment of the text. The file does not have it.

A file leaves out most values that are the default of RPG Maker, and the text does too. A map with no `width` has 20 tiles
in a row, and one with no `height` has 15 rows.

## The map for a game

An import of a map in its project also writes `Map0001.game.map` and `Map0001.game.png`. They are like those of
[a map of MV](rpgmaker_format.md#the-map-for-a-game). The side of a tile is 16 pixels.

```text
map harbor Map0001.game.map
```

The chipset comes from the database `RPG_RT.ldb` beside the map, and its image from the folder `ChipSet`. The image can be
a `.png`, an `.xyz` or a `.bmp` file. The first color of its palette is clear, as in RPG Maker. A second color with the
same numbers is not.

- `layer 1` and `layer 2` are the lower and the upper layer of the map. A tile that goes over the characters is in
  `over 1` or `over 2`.
- The water has three pictures. They go there and back or in a circle, at the speed that the chipset gives.
- `solid`, `no_down`, `no_left`, `no_right`, `no_up` and `counter` are the passage of a cell. The front of a wall is open
  at its edge, as in RPG Maker.
- `terrain_1` and the numbers after it are the terrain of the lower tile. The layer `terrain` has them.
- `no_boat`, `no_ship`, `no_airship` and `no_landing` come from the terrain of the cell. They tell where a vehicle does
  not go, and where an airship does not land.
- An event can stand outside the map, and its place is then below 0.

The import writes no map for a game where the database or the image is not in the project, and it says so. An
image of the RTP can come from the folder of the package, with `--rtp <folder>` or with a variable of the environment.
That is `RPG2K_RTP_PATH` for 2000, `RPG2K3_RTP_PATH` for 2003, or `RPG_RTP_PATH` for each version. The player of EasyRPG
has the same variables. A semicolon stands between two folders.

The package has other names for its images in some languages. The import looks for the name that the game has.

## The commands

`command` is a command of an event. After it come the number of the command, its depth, its text, and its numbers. A
command with more than 400 numbers has the rest on lines that begin with `more`.

`move` is a step of a route, with its number. Four of them have something after it:

| Move | What it does | What comes after the number |
|---|---|---|
| `32`, `33` | set a switch on or off | the number of the switch |
| `34` | change the graphic | the name of the file and the number of the character in it |
| `35` | play a sound | the name of the file, and then the volume, the tempo and the balance |

## The texts of a game

These files do not tell the encoding of their texts. They have the encoding of the computer that made the game. A text of plain
letters stands in quotes as it is. In another text, each byte past those letters has its hex, as in `"Caf&xe9;"`. The
byte is `e9`, which is `é` in the encoding of Western Europe. A Japanese text has two such bytes for most of its
characters.

`&quot;` is a quote, and `&amp;` is the character `&`.

## The counts and the unknown parts

A file has the count of the bytes of each part before it. The text has no such count, and the export works it out. Some
members also have their count as a part of its own. Such a part is in the text only where it is not the right count, as
`event_commands_size 5`, or where it is not in the file, as `event_commands_size none`.

A member with no byte has the value `none`.

A part that liblcf does not name stays as its bytes, and the import has a note for it:

```text
raw 121 :
  0102ff
end
```

The names with `easyrpg_` and `maniac_` before them are parts that EasyRPG and the Maniac Patch add to the database.

## What an import refuses

- A file with another first word than `LcfMapUnit`, `LcfDataBase` or `LcfMapTree`. A saved game, a `.lsd` file, is one of
  those.
- A file whose parts do not end where the file ends.
