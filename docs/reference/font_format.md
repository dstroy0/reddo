# Bitmap fonts

reddo takes the bitmap fonts of [BMFont](https://www.angelcode.com/products/bmfont/). Hiero, Glyph Designer and
the tools of many engines write the same files. A font has a `.fnt` file and an image for each page of its characters.

```bash
reddo import lato.fnt
reddo export lato.font out bmfont
```

The first line writes the text `lato.font` beside the file, and the second one writes `out/lato.fnt` from the text. The
new file has each byte of the first one, as long as nobody changed the text. A change of the text changes only its own
place in the file.

A font can have one of three forms, and reddo takes each of them:

| Form | First statement of the text | The file |
|---|---|---|
| Text | `font text` | a line for each tag, `char id=65 x=2 y=9` |
| XML | `font :` | an element for each tag. Its name ends in `.fnt` or in `.xml` |
| Binary | `font binary` | the version 3 of the binary, which BMFont writes from its version 1.10 on |

An export always writes a `.fnt` file, and the first statement tells its form.

## The statements

Each form has the same words, and they are those of the file:

| Statement | What it tells |
|---|---|
| `info` | the name of the font and how the program made the image: its size, its style, `padding`, `spacing` |
| `common` | `lineHeight` from one line to the next, `base` from the top of a line to its baseline, and the size of a page |
| `page` | the number of a page and its image file |
| `char` | a character: its Unicode number `id`, its box on the page, its offset and its `xadvance` |
| `kerning` | the pixels between two characters, the `first` and the `second` one |

`xoffset` and `yoffset` go from the pen and the top of the line to the corner of the image. `xadvance` moves the pen to
the next character. `chars` and `kernings` have a `count`. An export writes that count as the text gives it. Change it
too when you put in a character.

In a value, `&quot;` is a double quote and `&amp;` is the character `&`.

## A font in a game

A [game](game_format.md) takes the text in its `font` line, with the size of its texts in pixels of the view:

```text
font lato.font 32
draw_gui draw_text(START px 10 10)
```

- The images of the pages are PNG or JPEG files. Their paths begin at the folder of the text. A game does not read a DDS
  or a TGA image, which BMFont can write. Choose PNG there.
- The characters keep the colors of the image. A kerning moves two characters nearer or apart.
- The `size` of `info` is the size at which the characters are as large as on the image. At another size reddo makes
  them larger or smaller. With `smooth 0` each pixel stays a hard square, as a pixel font needs it.
- With `packed 1` a character is white, and its shape is the channel that its `chnl` names. Where `alphaChnl` is 3 or 4,
  the shape is the red channel.
- A character that a text of the game needs and that the font does not have is an error at the line of the text.

## A text file

```text
font text
bare info charset
info face "Lato" size 32 bold 0 italic 0 charset "" unicode 1 padding 0,0,0,0 spacing 1,1
common lineHeight 39 base 32 scaleW 256 scaleH 256 pages 1 packed 0
page id 0 file "lato_0.png"
chars count 2
char id 65   x 2     y 9     width 19    height 23    xoffset 0     yoffset 8     xadvance 19    page 0  chnl 15
char id 34   x 23    y 9     width 9     height 9     xoffset 2     yoffset 8     xadvance 13    page 0  chnl 15
```

- A statement is a line of the file, with its blanks. A value has quotes in the file where it has them in the text.
- `bare` names a value that the file has with no quotes and that needs them in the text. Such a value is empty or has
  blanks in it.
- `line` has the bytes of a line that is no tag, such as a comment of another program.

## An XML file

```text
font :
  info face Lato size 32 bold 0 italic 0
  common lineHeight 39 base 32 scaleW 256 scaleH 256 pages 1 packed 0
  pages :
    page id 0 file lato_0.png
  end
  chars count 1 :
    char id 65 x 2 y 9 width 19 height 23 xoffset 0 yoffset 8 xadvance 19 page 0 chnl 15
  end
end
```

The statements `indent` and `blank` after it keep the comments and the blanks of the file.
[The text of an XML atlas](atlas_format.md#the-text-of-an-xml-atlas) tells how they work.

## A binary

```text
font binary
info size 32 smooth 1 unicode 1 italic 0 bold 0 fixedHeight 0 charset 0 stretchH 100 aa 1 padding 0,0,0,0 spacing 1,1 outline 0 face "Lato"
common lineHeight 39 base 32 scaleW 256 scaleH 256 pages 1 packed 0 alphaChnl 0 redChnl 4 greenChnl 4 blueChnl 4
pages
page id 0 file "lato_0.png"
chars
char id 65 x 2 y 9 width 19 height 23 xoffset 0 yoffset 8 xadvance 19 page 0 chnl 15
kernings
```

- `pages`, `chars` and `kernings` begin a block, and the records of the block come after it.
- A key that the text leaves out is 0 in the file. The export works out the size of each block.
- A number that its field does not hold is an error. The `charset` of a binary is a number too.
- A `bits` in `info` or a `channels` in `common` has the bits that the format gives no name.

## What an import refuses

- A binary of another version than 3, and one whose blocks do not have whole records.
- An XML file that does not close its tags or its quotes.
- A `.fnt` file with no `info`, no `common` and no `char`. Other programs have that end for files of their own.

An attribute that BMFont does not have stays in the text and in the file, and the import gives a note for it.
