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

A value has no double quote in it. The entity `&quot;` stands for one, and the other entities of XML read too.

## Files

The first statement tells what the file is.

| First statement | File of reddo | File of Tiled |
|---|---|---|
| `map` | `.map` | `.tmx` |
| `tileset` | `.tileset` | `.tsx` |
| `template` | `.template` | `.tx` |

The line `doctype` before it is for a file of an early Tiled, which has a DOCTYPE.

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

The key `system` of `data` is of reddo. A gzip file names the system that made it, and this key holds that number.

## The trip back

```text
reddo import level.tmx
reddo export level.map out tiled
```

The import writes `level.map` beside the file. The export writes `out/level.tmx`. The keys keep the order of the file and
the values keep their digits. Thus a map that you do not change comes back as the same file, bit for bit. An import tells
you where a file would not, as with a comment in it.

A file with the line ends of Windows gives a text with them, and it comes back with them.

A word that reddo does not know stays in the text, and the import gives a note with its line.
