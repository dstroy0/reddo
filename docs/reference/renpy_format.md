# Ren'Py files

reddo takes the scripts of [Ren'Py](https://www.renpy.org), the `.rpy` and the `.rpym` files.

```bash
reddo import game/script.rpy
reddo export game/script.rpy.renpy out renpy
```

The first line writes the text `script.rpy.renpy` beside the script, and the second one writes `out/script.rpy` from the
text. The new script has each byte of the first one, as long as nobody changed the text. A change of the text changes only
its own place in the script.

A script of Ren'Py is a text already, and its blocks are the blanks before its lines. In the text of reddo a block has an
`end`, and each statement has its words apart. Thus a program can read and change a script line by line. A game
of reddo does not play a script. It plays the [images](#the-images-for-a-game) that a script names.

## The statements

```text
format renpy
; The game starts here.
define e = code "Character(_(&quot;Eileen&quot;), color=&quot;#c8ffc8&quot;)"

label start :
  scene bg room
  with fade

  e "Welcome."

  menu :
    "Go on" :
      jump chapter
    end

    "Stay" :
      $ stayed = True
    end
  end
end
```

- `format renpy` is the first line.
- Each other line is a line of the script, with the same words.
- A line with a block ends with `:`, and `end` is after the last line of the block.
- A line that begins with `;` is a comment of the script, which has a `#` there. This is not as in the other texts of
  reddo, where such a line is a comment of the text alone.
- An empty line is an empty line of the script.
- A text in double quotes is the same text. In it, `&quot;` is a quote with its backslash, and `&amp;` is the character
  `&`.

Three words are not in the script:

| Word | What comes after it |
|---|---|
| `code "…"` | a part of the line that has brackets, commas or other quotes. The script has it with no quotes round it, and `&quot;` is a quote alone |
| `comment "…"` | what stands after the words of the line: a comment with the blanks before it, or blanks alone |
| `line "…"` | a whole line of the script with the blanks before it |

A `line` is there for a line that Ren'Py reads and that has other blanks than one between its words. It is also there for
each line of a statement that goes over more lines.

## Python

A block of Python has a `code` for each of its lines. The blanks past those of the block stay in the quotes:

```text
init python :
  code "def double(a):"
  code "    return a * 2"
end
```

## The first line

`format renpy` can have more words:

| Word | What the script has |
|---|---|
| `bom` | the mark of UTF-8 as its first bytes. Most of the scripts that come with Ren'Py have it |
| `crlf` | the line ends of Windows |
| `open` | no line end after its last line |
| `indent 2` | another count of blanks for a block than 4 |

## The images for a game

A script with images also gives an `.atlas` beside its text, and a [game](game_format.md) plays from it:

```text
atlas script script.atlas
object hero sprite_index "script.eileen wave"
```

- `image bg room = "room.png"` gives the image `bg room`.
- An `image` with a block is an animation where the block has files and pauses alone. A pause is `pause 0.5` or a number,
  and `repeat` can be its last line. Each file is a frame, and the pauses after it are its time.
- The import looks for a file in the folder of the script, and then in each folder above it. After that it looks in the
  folder `images` of each of them.
- The images stay where they are, and each one is a page of the atlas.

An `image` whose block moves, turns or changes its image has no such frames. It stays out of the atlas, and the import has
a note for it. It also has one for an image whose file is not there. A script where two images have one name gives no
atlas.

## What an import refuses

- A script with a string or a bracket that does not close. Ren'Py refuses it too.
- A script with more than 100 blocks inside each other, or with a line of more than 60000 bytes.
- The files `.rpyc` and `.rpa`, which Ren'Py makes from the scripts and the images of a game.
