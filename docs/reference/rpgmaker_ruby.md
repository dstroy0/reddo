# RPG Maker XP, VX and VX Ace

Three older versions of RPG Maker keep their maps, their database and their scripts in binary files of Ruby. An
import takes each of them: `.rxdata` of XP, `.rvdata` of VX and `.rvdata2` of VX Ace.

```bash
reddo import Data/Map001.rvdata2
reddo export Data/Map001.rvdata2.ruby out rpgmaker
```

The first line writes the text `Map001.rvdata2.ruby` beside the file, and the second one writes `out/Map001.rvdata2` from
the text. The new file has each byte of the first one, as long as nobody changed the text. A change of the text changes
only its own place in the file.

Git sees a binary file as one thing, and thus it cannot show a change or merge two of them. The text has a line for each
row of tiles, for each command of an event and for each line of a script.

A game does not play the text. For a map, the import also writes a [map for a game](#the-map-for-a-game).
The files of RPG Maker MV and MZ are JSON, and
[another page](rpgmaker_format.md) has them.

## A map

```text
format ruby 4.8 strings utf8
value object RPG::Map display_name "Harbor" tileset_id 1 width 3 height 2 :
  bgm object RPG::BGM name "Town1" volume 100 pitch 100
  data table Table 3 2 4 :
    2048 2048 2048
    2048 2816 2048
    0 0 0
    0 0 0
    0 0 0
    0 12 0
    0 0 0
    0 0 0
  end
  events hash :
    key 1 object RPG::Event id 1 name "EV001" x 1 y 1 :
      pages list :
        item object RPG::Event::Page trigger 0 :
          list list :
            item object RPG::EventCommand code 401 indent 0 parameters [ "The boat is ready." ]
            item object RPG::EventCommand code 0 indent 0 parameters [ ]
          end
        end
      end
    end
  end
end
```

- `format ruby 4.8` is the first line, with the version of the file format of Ruby. `strings` tells the encoding of a plain
  string: `utf8` for VX Ace, and `bare` for a file whose strings have none.
- `value` is the thing in the file. A file with more than one has a statement `value` for each.
- `object` has its class, and then its members with their names in RPG Maker. The members with short values stand on its
  line. Each other one has a line of its own in the body, which begins with `:` and ends with `end`.

## The map for a game

An import of a map in its project also writes `Map001.game.map` and `Map001.game.png`. They are like those
of [a map of MV](rpgmaker_format.md#the-map-for-a-game), with the same layers and the same flags. The side of a tile is
32 pixels.

```text
map harbor Map001.game.map
```

The tileset and its images come from these files:

| Version | The tileset, beside the map | The images |
|---|---|---|
| XP | `Tilesets.rxdata` | `Graphics/Tilesets` and `Graphics/Autotiles` |
| VX | `System.rvdata`, as VX has one tileset | `TileA1.png` to `TileE.png` in `Graphics/System` |
| VX Ace | `Tilesets.rvdata2` | `Graphics/Tilesets` |

A map of VX or VX Ace has the tiles and the rules of MV. The edge of a table is other in both. A table of the first
layer has one too. The layers `table edge 1` and `table edge 2` have the edges of the two layers. They draw under the
shadow, and a wall or another table in the next cell does not stop them.

These are other in VX:

- The file does not have the shadows. VX casts them itself, and the import does so too. A wall or a roof with another one
  above it casts a shadow on the ground at its right.
- One mark closes all sides of a tile. Thus a cell is `solid` or open.
- Only a tile of the second layer makes a `bush`, and only a tile of the first layer makes a `counter`.

These are other in XP:

- A tile with a priority from 1 to 5 draws in front of a character or behind it, by the row of the character. Each
  priority has a layer of its own, such as `over 2 priority 1`. The layer has the mode `individual`, and its
  `sort_offset_y` is 32 pixels for each priority past the first. The character needs a depth that
  [follows its place](game_format.md#tiles-in-front-of-a-character-and-behind-it).
- A tile with a priority can close a side of its cell. It opens none, and the tile below it tells of the other sides.
- An autotile has as many pictures as its image has, 8 at most, and each shows for 375 milliseconds. An image that is 32
  pixels high has a tile alone in each picture.
- XP does not have shadows, regions, ladders or vehicles. It does not have floors that hurt.

### Images of the RTP

Many games take images from the RTP. This is a package of images and sounds that comes with RPG Maker. A project can
use its images with no copy of its own. The import looks for an image in the project first, then in these folders:

1. the folder of `--rtp`, as in `reddo import Map001.rxdata --rtp D:/rtp/Standard`
2. the folders of the variable `RPG_RTP_PATH` of the environment, with a semicolon between two
3. the folder of each package that `Game.ini` of the project names with `RTP`, or with `RTP1` to `RTP3`

The third one needs no word. The installer of XP puts its package `Standard` into the common files of Windows, as
`Enterbrain/RGSS/Standard`. The variables `CommonProgramFiles(x86)` and `CommonProgramFiles` name those common files.
The import looks for the name of the package there, in `Enterbrain/RGSS`, `Enterbrain/RGSS2` and `Enterbrain/RGSS3`.
Where a package is in another folder, give it with `--rtp`.

Where no folder has an image, the import says that it is not there, and it writes no map. The image of the map has the
tiles of the package that the map uses. Thus the game needs the package no more. The license of the package tells where
you can use its images.

## The scripts

The file `Scripts` has each script packed. The text has its lines:

```text
format ruby 4.8 strings utf8
value list :
  item list :
    item 97506006
    item "Vocab"
    item packed 6 8 15 0 crlf :
      line "module Vocab"
      line "  ShopBuy = &quot;Buy&quot;"
      line "end"
    end
  end
end
```

The numbers after `packed` are the settings of zlib that give the same bytes again. A script that you change goes
through the same settings. `crlf` tells that the lines end as those of Windows do.

## The values

| Value | In the text |
|---|---|
| a number, `true`, `false` or nothing | `12`, `true`, `false`, `nil` |
| a number with a fraction | `float "0.5"` |
| a string | `"Harbor"` |
| a symbol | `symbol idle` |
| a list of short values | `[ 1 2 "three" ]` |
| a list | `list :`, with an `item` for each thing |
| a hash | `hash :`, with a `key` for each pair. The value comes after the key on the same line |
| a table of numbers | `table Table 3 2 :`, with its sizes and a line for each row |
| a color or a tone | `doubles Tone 0 0 0 0` |

In a string, `&quot;` is a quote and `&amp;` is the character `&`. `&#10;` and `&#13;` are a line end and a return. A
string with more than one line is a `string` with a body, and a `line` is there for each of them. The last one is a
`part` where it has no line end.

A plain string has the encoding of the first line of the text. A string with the other one has the word `utf8` or `bare`
before it.

### An object that comes two times

A file of Ruby can name one object at two places. The first place has a `label` in the text, and the second one has a
`link` to it:

```text
item label 1 "Yes"
item link 1
```

A change of the string then changes it at both places. You can add an object before them, and the links stay right.

### Other values

| Value | In the text |
|---|---|
| a big number | `big + "00000001"`, with its bytes as hex digits, the lowest one first |
| a struct | `struct Point "x" 1 "y" 2` |
| a hash with a default | the statement `default 0` at the end of its body |
| a pair whose key is no short value | `pair :`, with an `item` for the key, an `item` for the value, and `end` |
| a value with members of its own | `with :`, with the value as an `item`, and then the members |
| a regular expression | `regexp 1 "abc"`, with its options as a number |
| a class or a module | `class Name` or `module Name` |
| an object of a subclass of a string, a list or a hash | `subclass Name`, and then the value |
| an object with a module of its own | `extended Name`, and then the value |
| an object that its class writes | `dump Name :`, with its bytes as base64, or `marshal Name` and `data Name` with a value |
| a string that is no text | `bytes :`, with its bytes as base64 |

The name of a member in quotes stands in the file as it is. A plain name has the sign `@` before it in the file.

## What an import refuses

- A file of another version than 4.8. Each Ruby since 1.8 writes this one.
- A file that ends too early, and one with a link to an object that is not there.
- A file with more than 64 values inside each other, or with more than 8192 names.
