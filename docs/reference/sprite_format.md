# The sprite format

A sprite text of reddo is a `.sprite` file, or a `.rpx` file of [the pixel studio](../pixel/index.md). It holds a sprite
of [Aseprite](https://www.aseprite.org) as lines of words, with its layers, its frames, its tags and its pixels. A sprite
goes back to Aseprite as the same file, bit for bit.

```text
sprite width 4 height 2 depth 32 layerOpacity true speed 100 :
  frame duration 100 :
    layer visible true editable true name "body"
    cel layer 0 x 0 y 0 type image width 4 height 2 :
      row 00000000 ff0000ff ff0000ff 00000000
      row ff0000ff 00000000 00000000 ff0000ff
    end
    tags :
      tag from 0 to 0 name "idle"
    end
  end
end
```

## Statements

A line is one statement: a word, and then its keys, each with a value.

- A line that ends in `:` has a body. The body goes to its `end`.
- A name goes in double quotes. `&quot;` stands for a quote in it, `&amp;` for `&`, and `&#10;` for a line end.
- A key that the text leaves out has the value 0, or the one that a table below gives.
- A line that begins with `;` is a comment. The file has no place for it, and the export gives a note.

`sprite` is the first statement, and its body has a `frame` for each frame. The body of a frame has the statements of
that frame. The layers and the palettes of a sprite are in its first frame.

## The sprite and its frames

| Key of `sprite` | Value |
|---|---|
| `width`, `height` | the size in pixels |
| `depth` | the bits of a pixel: 32 for colors, 16 for grays, 8 for places in the palette |
| `layerOpacity`, `groupBlend`, `layerIds` | whether a layer has an opacity, a group has a blend, and a layer has an `id` |
| `speed` | the milliseconds of a frame in an early version |
| `transparent` | the place in the palette that is no color |
| `colors` | the count of the colors |
| `pixelWidth`, `pixelHeight` | the shape of a pixel |
| `gridX`, `gridY`, `gridWidth`, `gridHeight` | the grid |

`duration` of `frame` is its time in milliseconds.

## Layers

| Key of `layer` | Value |
|---|---|
| `name` | the name |
| `type` | `image`, `group` or `tilemap`, and `image` with no key |
| `level` | how many groups hold it |
| `blend` | `normal`, `multiply`, `screen`, `overlay`, `darken`, `lighten`, `colorDodge`, `colorBurn`, `hardLight`, `softLight`, `difference`, `exclusion`, `hue`, `saturation`, `color`, `luminosity`, `addition`, `subtract` or `divide` |
| `opacity` | 0 to 255, and 255 with no key |
| `visible`, `editable`, `locked`, `background`, `linked`, `collapsed`, `reference` | truths |
| `tileset` | the tileset of a tilemap |

## Cels

A `cel` is the picture of a layer in a frame. `layer` is the place of its layer, from 0 in the order of the file.

| Type | Keys | Body |
|---|---|---|
| `image` | `width`, `height` | a `row` for each row of pixels |
| `tilemap` | `width`, `height`, `bits`, `idMask`, `flipX`, `flipY`, `flipDiagonal` | a `row` for each row of tiles, as whole numbers |
| `link` | `frame`, which has the picture | none |
| `raw`, or no `type` | `width`, `height`, for an image of an early version | as `image` |

Each type has `x`, `y`, `opacity` and `z` too. `precise` after a cel gives its place and its size in parts of a pixel.

A pixel is hex digits: `rrggbbaa` for a color, `vvaa` for a gray, and `ii` for a place in the palette.

## The other statements

| Statement | What it has |
|---|---|
| `palette` | a `color` for each entry, with its `rgba` and its `name` |
| `colors`, `colors6` | the palettes of early versions, with rows of `rrggbb` |
| `tags` | a `tag` for each tag: `from`, `to`, `direction`, `repeat`, `name` |
| `slice` | a `key` for each change: `frame`, `x`, `y`, `width`, `height`, and its center and its pivot |
| `tileset` | the tiles under each other as rows of pixels |
| `data` | the `text`, the `color` and the properties of the statement before it |
| `profile` | the color profile |
| `external` | a `file` for each file that the sprite names |

A property of `data` has a name, a type and a value:

```text
data color ff8000ff :
  properties 0 :
    property "speed" int16 12
    property "sounds" vector string :
      item "step"
      item "jump"
    end
  end
end
```

The types are `bool`, `int8`, `uint8`, `int16`, `uint16`, `int32`, `uint32`, `int64`, `uint64`, `fixed`, `float`,
`double`, `string`, `point`, `size`, `rect`, `vector`, `map` and `uuid`. The items of a `vector mixed` each name their
type.

## The trip back

```text
reddo import hero.aseprite
reddo export hero.sprite out aseprite
```

The import writes `hero.sprite` beside the file, with [the atlas for a game](../game/moving_images.md). The export writes
`out/hero.aseprite`. The import makes each part of the file again from its statement and compares the two. A part that
would not come back the same stays as its bytes, and the import gives a note:

```text
chunk 2016 :
  row 0000000004000400
end
```
