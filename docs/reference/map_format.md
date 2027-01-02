# The map format

A map text of reddo is a `.map` file. It holds a map as lines of words, and it has the words of
[Tiled](https://www.mapeditor.org). A game reads it as it reads the file of Tiled. A map of Tiled goes into it, and it
goes back out as the same file, bit for bit.

```text
map version 1.10 orientation orthogonal renderorder right-down width 4 height 2 tilewidth 16 tileheight 16 infinite 0 :
  tileset firstgid 1 source walls.tsx
  layer id 1 name Ground width 4 height 2 :
    properties :
      property name ice type bool value true
    end
    data encoding csv :
      1 1 1 1
      2 0 0 2
    end
  end
  objectgroup id 2 name Things :
    object id 1 type player x 40 y 8
  end
end
```

## Statements

A line is one statement: a word, and then its keys, each with a value.

- A line that ends in `:` has a body. The body goes to its `end`.
- A value with a blank, a comma or a bracket goes in double quotes, and so does an empty one.
- A line that begins with `;` is a comment.
- The blanks at the start of a line change nothing. The import puts two for each depth.

A value has no double quote in it. The entity `&quot;` stands for one, and the other entities of XML read too. A file can
have the quote itself in a text. The import then writes the entity, and the export gives the quote of the file again.

## Files

The first statement tells what the file is.

| First statement | File of reddo | File of Tiled |
|---|---|---|
| `map` | `.map` | `.tmx` |
| `tileset` | `.tileset` | `.tsx` |
| `template` | `.template` | `.tx` |

The line `doctype` before it is for a file of an early Tiled, which has a DOCTYPE.

## JSON files

Tiled has a JSON form of each file too: `.tmj`, `.tsj` and `.tj`. Many games name such a map `.json`. The import takes
them, and the text has the same words. Its first line is `format tiled_json`, and it has the members in the order of the
file:

```text
reddo import level.tmj
reddo export level.map out tiled_json
reddo export level.map out tiled
```

The second line writes the same JSON file again, bit for bit. A map with the name `level.json` comes back as `level.tmj`.
The third line writes the map as a TMX file. The words `gamemaker` and `ldtk` take such a text as they take the text of a
TMX file, and a game reads it.

The other way works too: `tiled_json` makes a JSON file from the text of a TMX, a TSX or a TX file. It has each layer,
tile, object and property of the first file. A path in it does not change, and thus a map can name a `.tsx` tileset there.
Tiled reads that.

A JSON file that a program of JavaScript wrote comes back bit for bit too. So does one with no blank at the end of its
lines. The JSON files of the versions of Tiled before 1.2 have the properties and the tiles in another form. That form
stays in the text, and the TMX file has them in the form of now.

## A file for one version of Tiled

An export with no more words gives back the version of the file that came in. `--set version=` picks another one, from
1.0 to 1.12. It works for both forms:

```text
reddo export level.map out tiled --set version=1.8
reddo export level.map out tiled_json --set version=1.8
```

Each version has two rulesets, such as `tiled1_8.rrs` and `tiled_json1_8.rrs`. They tell how each thing goes out.

- **A 1:1 map.** A row gives a key its word in that version. Tiled 1.9 has the type of an object as `class`, and each
  other version has it as `type`.
- **A value.** A table gives a value its word there. Tiled 1.2 has no `zstd`, and its table names `zlib` in its place.
- **A template.** The lines between `begin` and `end` tell what goes out for a thing that the version does not have. A
  class goes out as single properties before 1.8, each with both names: `stats.hp`. A list does so before 1.12, with the
  number of each item: `loot.0`.
- **No line.** A thing with no line stays out.

The export gives a note for each value that changes, for each template, and for each thing that stays out. The note has
the line of the map text. A thing with the default value of Tiled stays out with no note.

The colors of a wang set change with version 1.5. An earlier version has the edges and the corners apart, and the ids of
the tiles are hex numbers of four bits for each color. The export turns both, in both directions. A terrain of a version
before 1.5 stays a terrain, which each later version reads.

The word `err` of a ruleset marks a thing that the version cannot go without. Tiled 1.0 has no infinite map and no
template, and a map with one of them gives a refusal there.

The JSON files of a version before 1.8 have no `locked`. Those before 1.11 have no size of the image of an image layer.
The values in a class have no types in any of them. Tiled has the same gaps.

## Words

Each statement is one element of [the TMX format](https://doc.mapeditor.org/en/stable/reference/tmx-map-format/), and
each key is one of its attributes. The names are the same. These statements can have a body:

| Statement | Body |
|---|---|
| `map` | `editorsettings`, `properties`, `tileset`, and the layers |
| `tileset` | `tileoffset`, `grid`, `transformations`, `properties`, `image`, `tile`, `wangsets` |
| `tile` | `properties`, `image`, `objectgroup`, `animation` |
| `layer` | `properties`, `data` |
| `objectgroup` | `properties`, `object` |
| `imagelayer` | `image`, `properties` |
| `group` | `properties`, and the layers |
| `object` | `properties`, and one of `ellipse`, `capsule`, `point`, `polygon`, `polyline`, `text` |
| `properties` | `property` |
| `property` | `properties` for a class, `item` for a list, `line` for a text of more than one line |
| `text` | `line` |

`line` holds one line of a text:

```text
text wrap 1 :
  line "The door is shut."
  line "Find the key."
end
```

## Tiles

The body of `data` has a line for each row of the layer. Each number is a tile, with the flips of Tiled in its top bits.
0 is no tile.

`encoding` and `compression` tell how the file of Tiled packs them. The numbers here are always plain. The export packs
them again, with the level that `compressionlevel` of the map gives.

An infinite map has a `chunk` for each piece of a layer, and the rows are in the chunk:

```text
data encoding csv :
  chunk x -16 y 0 width 16 height 16 :
```

Two programs can pack the same tiles to other bytes. Where the bytes of a file are not those of reddo, the import keeps
them under the rows:

```text
data encoding base64 compression zlib :
  1 2
  3 4
  packed "eAFjZGBgYAJiZiBmAWIAAGAACw=="
end
```

The statement `packed` is of reddo. An export writes its bytes again while the rows have the same tiles. Change a row,
and the export packs the rows and leaves the old bytes out. A long text has more than one such line.

The key `system` of `data` is of reddo. A gzip file names the system that made it, and this key holds that number.

## The trip back

```text
reddo import level.tmx
reddo export level.map out tiled
```

The import writes `level.map` beside the file. The export writes `out/level.tmx`. The keys keep the order of the file and
the values keep their digits. Thus a map that you do not change comes back as the same file, bit for bit. An import tells
you where a file would not.

The comments of a file, and blanks that Tiled would not write, are the lines `indent` and `blank` after the `end` of the
map. [The text of an XML atlas](atlas_format.md#the-text-of-an-xml-atlas) tells how they work.

- `between ", "` has the bytes between two tiles of a line, where they are not one comma. New tiles get them too.
- `blank 12 "" "1,2 , 3"` has a word of the file after its blanks, where an export writes it in another way. Those are
  a row of tiles with odd blanks, a text with CDATA, and a double quote with no entity. After you change that word, the
  export writes your word.

A file with the line ends of Windows gives a text with them, and it comes back with them.

A word that reddo does not know stays in the text, and the import gives a note with its line.

## What only the text has

Tiled has no place for some things that a person writes into a map text. Those are your comments, empty lines, other
blanks, the words after an `end`, and the lines after the `end` of the map. The map has no part of them, and the export
gives a note for the words and the lines. It puts them all into one comment at the end of the file:

```xml
<!--reddo.text
add 3 "; the walls come later\n"
change 9 5 1 " of the ground"
-->
```

The import takes them out of it again, and you get the text that you wrote, bit for bit. A number names a line of the
text that the import makes, from 0 on.

- `add` has a line that comes before it.
- `change` has the count of the bytes that the line keeps at its start and at its end. Then come the bytes between them.
- `drop` is for a line that your text does not have.
- `indent` has the blanks for each depth, where you have others than two.

After a change in Tiled the numbers can be wrong. The import then leaves the comment as it is, and it makes a new text
from the map. A text that the import made has no such comment.

JSON has no comments. There the same lines are in `reddo.text`, the first member of the file. Tiled passes by a member
that it does not know.

| File | Where your comments go |
| --- | --- |
| XML: Tiled, Starling, BMFont, and the lists of Cocos2d | the comment at the end |
| JSON: Tiled, LDtk, DragonBones, TexturePacker, and the maps of RPG Maker | the member `reddo.text` |
| Godot, Defold, Ren'Py and the `.pct` of Phaser | lines of comment at the end, from `reddo.text` on |
| GameMaker, Aseprite, a font with lines or bytes, and the other files of RPG Maker | nowhere, and the export gives a note |

A text that goes out to another program than its own keeps none of them.
