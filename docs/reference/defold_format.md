# Defold files

reddo takes the files that the editor of [Defold](https://defold.com) saves. Those are atlases, tile sources, tile
maps, collections, game objects, sprites, GUIs and the other texts of a project.

```bash
reddo import hero.atlas
reddo export hero.atlas.defold out defold
```

The first line writes the text `hero.atlas.defold` beside the file, and the second one writes `out/hero.atlas` from the
text. The text keeps the end of its file, and `.defold` comes after it. The new file has each byte of the first one, as
long as nobody changed the text. A change of the text changes only its own place in the file.

The text is for a look at the file, for a compare of two versions, and for a change by hand or by a program. A game of
reddo does not play a collection of Defold. It plays the [images and the animations](#the-atlas-for-a-game) of an atlas
and of a tile source, and it plays a [tile map](#the-map-for-a-game).

## The files

| Files | Ends |
|---|---|
| Images | `.atlas`, `.tilesource`, `.sprite`, `.particlefx`, `.font`, `.label` |
| Maps | `.tilemap`, `.tilegrid` |
| Objects | `.collection`, `.go`, `.collisionobject`, `.factory`, `.collectionfactory`, `.collectionproxy`, `.camera`, `.sound`, `.model` |
| Interface and input | `.gui`, `.input_binding`, `.gamepads` |
| Drawing | `.material`, `.render`, `.display_profiles`, `.texture_profiles` |

A sprite text of reddo also has the end `.sprite`. An import looks into such a file, and thus it knows which of the two
it has.

## The statements

```text
format defold
name "main"
embedded_instances :
  id "hero"
  data message :
    embedded_components :
      id "sprite"
      type "sprite"
      data message :
        default_animation "idle"
        material "/builtins/materials/sprite.material"
      end
    end
  end
  position :
    x 40.0
    y 200.0
  end
end
```

- `format defold` is the first line.
- A field of the file is a statement: its name, and then its value.
- A field with a message in it has a body, which begins with `:` and ends with `end`.
- A line that begins with `;` is a comment of the text. The export puts it into a comment at the
  [end of the file](map_format.md#what-only-the-text-has), and the import gives it back.
- A comment of the file is a statement: `comment "# by hand"`.

Defold saves an embedded component as a text inside a string. Such a string has a backslash before each quote, and each
level inside it doubles them. The text of reddo has the word `message` there, and the fields come after it as
statements. The export makes the string again.

| In the file | In the text |
|---|---|
| `margin: 2` | `margin 2` |
| `image: "/a.png"` | `image "/a.png"` |
| `images { … }` | `images :` … `end` |
| `images: { … }` | `images colon :` … `end` |
| `data: "x: 1\n" ""` | `data message :` … `end` |
| `data: "x: 1\n"`, all of it in one string | `data packed :` … `end` |
| `frames: [1, 2]` | `frames list 1 2` |
| `text: 'a'` | `text single "a"` |

In a string, `&quot;` is a quote and `&amp;` is the character `&`. Another string in more than one piece has a statement
for each piece:

```text
text string :
  part "one\n"
  part "two"
end
```

A field can have the name of a statement of a body, such as `end`, `item`, `part` or `comment`. It then has the word
`set` before it, as in `set end 5`.

## The atlas for a game

An atlas and a tile source also give the atlas of a [game](game_format.md) beside their text. Its name has the end
`.game.atlas`, as Defold has the end `.atlas` for its own file:

```text
atlas hero hero.game.atlas
object player sprite_index hero.walk
```

- Each image of an atlas is a region with the name of its file. The pairs of `rename_patterns` change that name, as they
  do in Defold.
- Each animation is a sprite with its `id`. Its frames stand in the order of its `playback`. A backward animation goes
  from its last frame to its first one. A ping pong goes to the last frame and back to the second one.
- An animation with `PLAYBACK_NONE` shows its first frame.
- The time of a frame comes from `fps`. It is in whole milliseconds, and the sum of those times is the length of the
  animation.
- `pivot_x` and `pivot_y` give the origin of a region.
- A tile source gives its animations. Its `tile_margin` and `tile_spacing` give the place of each tile.
- The images stay where they are in the project, and each one is a page of the atlas. The import looks for
  `game.project` in the folder of the file and in the folders above it. Where an image is not there, the import says so
  and writes no atlas.

An atlas of a game has no flip. The import has a note for each animation with `flip_horizontal` or `flip_vertical`. Set
`image_xscale` or `image_yscale` to -1 in the game for those. The text keeps both fields.

## The map for a game

A tile map also gives a map beside its text, with the end `.game.map`:

```text
map level level.game.map
```

- It is [a map text](map_format.md) with the words of Tiled. `reddo export level.game.map out tiled` makes a file of
  Tiled from it.
- The layers go by their `z`, the lowest one first. A layer with `is_visible: 0` does not show.
- Each tile keeps its flips and its turn.
- The map begins at the cell at the top left of all its layers. Defold counts the rows up from 0, and a cell can be below
  0 there. Thus a place in the game is another one than in Defold.
- The collision group of a tile is a flag of the tile with that name. A game asks for it, as in `tile.player.danger`.

A game stops an instance at a tile with the flag `solid`. In Defold the objects tell which groups stop them, and a tile
map does not have that. Name such a group `solid` in the tile source, or change its name in the map.

The import looks for the tile source and its image in the project. Where one of them is not there, it says so and writes
no map.

## The blanks of a file

The editor of Defold writes each blank by a rule, and the text does not show those blanks. A file that a person changed
can have other ones. The text then has a statement for each place, after `format`:

```text
blank 38 "\n\n"
```

The number counts the words and the marks of the file before that place. Delete the statements `blank` to give the file
the blanks of Defold.

## What an import refuses

- A file whose brackets or quotes do not close, and one with a field that has no value.
- A file with more than 48 messages inside each other.
- `game.project`, which is no file of this kind, and the scripts of a project, which are Lua.
