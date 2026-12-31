# Atlases of other programs

reddo takes the JSON atlases of [TexturePacker](https://www.codeandweb.com/texturepacker) and the sprite sheets of
Aseprite. It also takes the XML atlases of Sparrow and [Starling](https://gamua.com/starling/), which TexturePacker,
Adobe Animate and ShoeBox write, and which HaxeFlixel reads. The third kind is the `.plist` atlas of
[Cocos2d](https://www.cocos.com/en/cocos2d-x), in each of its formats from 0 to 3. The fourth is the compact `.pct`
atlas of [Phaser 4](https://phaser.io).

An atlas becomes a text that you can read, compare and change, and that text becomes the same file again.

```text
reddo import hero.json
reddo export hero.textureatlas out texturepacker
reddo import fish.xml
reddo export fish.textureatlas out starling
reddo import coin.plist
reddo export coin.textureatlas out cocos
reddo import blocks.pct
reddo export blocks.textureatlas out phaser
```

The first line writes `hero.textureatlas` beside the file, and `hero.atlas` for a game. The second line writes
`out/hero.json` from the text. The other lines do the same for the other kinds. The new file has each byte of the first
one, as long as the text does not change.

Many programs write files with the end `.json`. reddo looks in the file, and it takes one with the members `frames` and
`meta` as an atlas. An XML atlas has the root `TextureAtlas`, and an XML file with the root `font` is a
[bitmap font](font_format.md). reddo refuses another root. A
`.plist` atlas has the key `frames`.

## The atlas for a game

A [game](game_format.md) plays from the `.atlas`, with the image of the page beside it:

```text
atlas hero hero.atlas
object player sprite_index hero.walk
```

- Each image of the file is a region. The end of an image file goes from its name.
- A number after the last `_` is the frame of an animation: `walk_00.png` and `walk_01.png` are the sprite `walk`. The
  frames of Aseprite have their number after a blank, and that number counts too.
- Adobe Animate puts four digits at the end of a name, and those are the frame too: `crab10000` is the first frame of
  `crab1`.
- Each tag of Aseprite is an animation of its name, in the direction of the tag. Each frame has its time.
- A `pivot` or an `anchor` is the origin of the sprite. In an XML atlas, the `pivotX` and `pivotY` of the first image of
  an animation are the origin of each image after it, as Starling has it.
- The `anchor` of a `.plist` atlas counts from the lower left corner, and the import turns it over. Each name in
  `aliases` is one more sprite with the same image.
- An image that the packer turned has `rotate: 270`, and the game draws it upright.
- An atlas that names no image takes the PNG with its own name. Aseprite can write the whole path of the sheet on its
  machine, and the `.atlas` takes the name of the file from it.

Two images can come to the same sprite and the same frame, as `a_1.png` and `a_01.png` do. All images of that atlas then
keep their whole names. Where a tag still has the name of an image, the `.atlas` has the images alone.

The `.atlas` is yours to change. An import after that writes the new one beside it, as `hero.new.atlas`.

The `offset` of a `.plist` atlas goes from middle to middle, and it can end at half a pixel. An `.atlas` has whole
pixels. The import takes the exact place from `sourceColorRect` or `spriteColorRect`. Where the file has none that fits,
it takes the pixel before.

## The text of a JSON atlas

```text
format texturepacker tail 1
atlas :
  sprite "walk 0" frame.x 0 frame.y 0 frame.w 32 frame.h 26 rotated false trimmed false duration 100
  sprite "walk 1" frame.x 32 frame.y 0 frame.w 32 frame.h 26 rotated false trimmed false duration 100
  meta app http://www.aseprite.org/ image tank.png size.w 64 size.h 26 scale "1"
end
```

- The first line names the format. The key `variant` gives the program whose lines the file has, and 0 is TexturePacker.
- A `sprite` is an image in the atlas. Its keys are the members of the file, in the order of the file.
- A name in quotes after `sprite` comes from the data format `JSON (Hash)`. In `JSON (Array)` and in `Phaser 3` the
  name is the key `filename`.
- An atlas of the data format `Phaser 3` has a `texture` for each page, with the sprites of the page in its body.
- `meta` has the program, the image and its size. The tags, the layers and the slices of Aseprite are `tag`, `layer` and
  `slice` there.

| `variant` | The lines of the file |
|---|---|
| 0 | TexturePacker, `JSON (Hash)` and `JSON (Array)` |
| 1 | Adobe Flash |
| 2 | Aseprite |
| 3 | `Phaser 3`, with a tab for each depth |
| 4, 5, 6, 7 | the same with 2, 4, 1 or 3 blanks for each depth |
| 8 | no blanks and no line ends |

A file that a person changed by hand can have blanks of its own. The text then has a line `blank` for each of them.

## The text of an XML atlas

```text
atlas image sea.png :
  sprite name crab10000 x 1 y 2 width 20 height 10 frameX -4 frameY -5 frameWidth 30 frameHeight 40 rotated true
  sprite name crab10001 x 30 y 2 width 10 height 20
end
indent "\t"
blank 0 "<?xml version=\q1.0\q encoding=\qutf-8\q?>\n<!-- by hand -->\n"
```

- `atlas` is the `TextureAtlas` of the file, and its `image` is the `imagePath` there. A `sprite` is a `SubTexture`. The
  other keys are the attributes of the file, in the order of the file.
- `x`, `y`, `width` and `height` are the box on the page. For a turned image it is the box as it lies there, and thus
  the width is the height of the upright image.
- `frameWidth` and `frameHeight` are the size of the whole image, before the packer cut its clear edges. `frameX` and
  `frameY` are the corner of the whole image, seen from the cut one, and thus they are 0 or less.
- `pivotX` and `pivotY` are the origin in pixels, from the corner of the whole image.
- `indent` has the blanks that the file has for each depth, where they are not one blank.
- `blank` has the bytes before a word of the file, where reddo would write others. Those are comments, blanks and the
  first line of the file. The number counts the words of the file before them.

In `indent` and `blank`, `\t` is a tab, `\n` a line end, `\r` a return, `\q` a double quote and `\\` a backslash.

You can take images out of the text and put new ones in. A comment then stays in the file, and it can move to another
place between two images. The other bytes of `blank` go only where the file stays the same XML with them.

## The text of a `.pct` atlas

```text
format pct 1.0
page image blocks_0.png format RGBA8888 width 256 height 128 padding 2
folder name hero
block x 0 y 0 columns 4 width 32 height 48 names 0/walk#1-4,0/idle
sprite name coin rotated false trimmed false x 200 y 4 width 16 height 16
alias of coin names gold,money
```

Each statement is a line of the file, and a `block` is two of them.

| Statement | What it is |
|---|---|
| `page` | an image file with its size. `padding` is the clear edge round each image of a block |
| `folder` | the start of many names. A name `0/walk` is in the first folder, and here it is `hero/walk` |
| `use` | the number of the page of the images after it, from 0 |
| `block` | images of one size, in rows of as many as `columns` tells. `x` and `y` are the corner of the block |
| `sprite` | one image. Its `x` and `y` are its own corner, with no padding |
| `alias` | other names for one image |
| `line` | the bytes of a line that is none of these |

- In `names`, `walk#1-4` is `walk1`, `walk2`, `walk3` and `walk4`. With `walk#01-04` each number has two digits.
- A `~` and a number at the end give a name the end of an image file: 1 is `.png`, 2 `.webp`, 3 `.jpg`, 4 `.jpeg` and
  5 `.gif`. At the end of all names it is for each of them. The `.atlas` for a game leaves such an end out.
- `trimmed true` is for an image without its clear edges. `sourceWidth` and `sourceHeight` are then the size of the whole
  image, and `trimX` and `trimY` the place of the cut one in it. A `block` with these four keys is for such images.

## The text of a `.plist` atlas

```text
format cocos variant 1
atlas :
  texture width 64 height 32
  sprite "coin_01.png" x 1 y 2 width 9 height 8 offsetX 1 offsetY -0.5 originalWidth 20 originalHeight 10
end
```

A property list has the same kinds of values as a JSON file, and its text has the same form. A `sprite` is an image, and
its keys are those of the file. The keys depend on the `format` that the file gives in `metadata`:

| `format` | The box on the page | The offset | The whole image | Turned |
|---|---|---|---|---|
| 0 | `x`, `y`, `width`, `height` | `offsetX`, `offsetY` | `originalWidth`, `originalHeight` | no |
| 1 | `frame` | `offset` | `sourceSize` | no |
| 2 | `frame` | `offset` | `sourceSize` | `rotated` |
| 3 | `textureRect`, `spriteSize` | `spriteOffset` | `spriteSourceSize` | `textureRotated` |

The offset has y up. The size is that of the upright image, also where the packer turned it.

A number with a point is a `real` in the file, and another number is an `integer`. `offsetX` and `offsetY` are a `real`
in each case.

| `variant` | The lines of the file |
|---|---|
| 0 | TexturePacker, with four blanks for each depth |
| 1 | the tools of Apple, with a tab for each depth |
| 2 | a tab for each depth, and the root has one too |

A file with other lines, or with comments, has the statements `indent` and `blank`, as an XML atlas has. They come
before the `atlas`. The `animations` of a file stay in the text, and the `.atlas` has the images alone.
