# JSON atlases

reddo takes the JSON atlases of [TexturePacker](https://www.codeandweb.com/texturepacker) and the sprite sheets of
Aseprite. An atlas becomes a text that you can read, compare and change, and that text becomes the same file again.

```text
reddo import hero.json
reddo export hero.textureatlas out texturepacker
```

The first line writes `hero.textureatlas` beside the file. The second line writes `out/hero.json` from that text. The
new file has each byte of the first one, as long as the text does not change.

Many programs write files with the end `.json`. reddo looks in the file, and it takes one with the members `frames` and
`meta` as an atlas.

## The text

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
