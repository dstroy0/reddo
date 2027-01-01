# Godot files

reddo takes the text files of [Godot](https://godotengine.org), the versions 2 to 4. A `.tscn` file is a scene, and a
`.tres` file is a resource: a tileset, the frames of a sprite, a theme or a shader.

```bash
reddo import player.tscn
reddo export player.scene out godot
```

The first line writes the text `player.scene` beside the file, and the second one writes `out/player.tscn` from the
text. A `.tres` gives a text with the end `.resource`. The new file has each byte of the first one, as long as nobody
changed the text. A change of the text changes only its own place in the file.

The text is for a look at the file, for a compare of two versions, and for a change by hand or by a program. A game of
reddo does not play a scene of Godot. It plays the [animations of its sprites](#the-animations-for-a-game) and its
[tile maps](#the-map-for-a-game).

## The statements

```text
format godot3
gd_scene load_steps 3 format 3 uid "uid://cecaux1sm7mo0"
ext_resource type "Texture2D" path "res://hero.png" id "1_hero"
sub_resource type "AtlasTexture" id "AtlasTexture_a" :
  atlas ExtResource "1_hero"
  region Rect2 0 0 32 32
end
node name "Hero" type "Node2D" groups list "actors" "saved"
node name "Sprite" type "Sprite2D" parent "." :
  position Vector2 0 -16
  texture SubResource "AtlasTexture_a"
end
connection signal "ready" from "." to "Sprite" method "show"
```

- `format` names the version of Godot whose lines the file has. The table below has each one.
- A section of the file is a statement: `gd_scene` or `gd_resource`, `ext_resource`, `sub_resource`, `node`, `resource`,
  `connection` and `editable`. The keys of its head stand on its line.
- The properties of a section stand in its body, which begins with `:` and ends with `end`.
- A line that begins with `;` is a comment, in the text and in the file.

| `format` | Files of |
|---|---|
| `godot3` | Godot 4, whose files have `format=3` or `format=4` |
| `godot2` | Godot 3 |
| `godot2_early` | Godot 3.0, with an empty line after each head |
| `godot1` | Godot 2.1 |
| `godot1_line` | earlier files of Godot 2, with a dictionary on one line |

## The values

A value has the words of Godot, with no brackets and no commas:

| In the file | In the text |
|---|---|
| `12`, `1.5`, `true`, `null` | the same word |
| `"idle"` | `"idle"` |
| `&"idle"` | `& "idle"` |
| `Vector2(1, 2)` | `Vector2 1 2` |
| `NodePath("..")` | `NodePath ".."` |
| `PackedInt32Array()` | `PackedInt32Array` |
| `[1, 2, 3]` | `list 1 2 3` |
| `{}` | `dictionary` |

A string is always in quotes. In a string, `&quot;` is a quote and `&amp;` is the character `&`. `&#10;` and `&#13;` are
a line end and a return.

A value that has other values inside it takes a body:

```text
animations list :
  item dictionary :
    frames list :
      item dictionary :
        duration 1.0
        texture SubResource "AtlasTexture_a"
      end
    end
    loop true
    name & "idle"
    speed 5.0
  end
end
```

| Statement in a body | What it is |
|---|---|
| `item <value>` | an item of a list, or a value inside the brackets of a call |
| `<key> <value>` | an entry of a dictionary. The key is a string, and it takes quotes where it is no plain name |
| `7 <value>` | an entry whose key is a number |
| `pair :` | an entry with another key: an `item` for the key, an `item` for the value, and `end` |
| `row <numbers>` | the next numbers of a long list |
| `of <type>` | the type of a typed list, before its items |
| `word <name>` | a name with no quotes, as the class of an `Object` |
| `,` | a comma after the last item |

A text with more than one line is a `string` with a body. `line` is a line with its line end, and `part` has none:

```text
code string :
  line "shader_type canvas_item;"
  part "// the end"
end
```

A property can have the name of such a statement. It then has the word `set` before it, as in `set end 5`. The word
`head` begins a key of the head of a section whose value has a body:

```text
connection signal "pressed" from "Start" to "." method "begin" :
  head binds list :
    item 1
    item Vector2 0 1
  end
end
```

## The animations for a game

A file with a `SpriteFrames` also gives an `.atlas` beside its text, and a [game](game_format.md) plays from it:

```text
atlas player player.atlas
object hero sprite_index player.walk
```

- Each animation is a sprite with its name. A file with more than one `SpriteFrames` has the name of the node before it,
  as in `Player/walk`.
- A frame is an image file, or a region of one, an `AtlasTexture`. Its `margin` stays as the empty edge round the frame.
- The time of a frame comes from the `speed` of the animation and the `duration` of the frame. It is in whole
  milliseconds, and the sum of those times is the length of the animation.
- The images stay where they are in the project. The import looks for `project.godot` in the folder of the file and in the
  folders above it. Where an image is not there, the import says so and writes no `.atlas`.
- `loop` stays in the text. In a game, the event `animation_end` tells what comes after an animation.

### A sprite with a grid of frames

A `Sprite2D` or a `Sprite` with `hframes` or `vframes` has its frames in one image. Each frame goes into the `.atlas` as a
region with the name of the node. The origin is that of the sprite, with its `offset` and `centered`. A `region_rect` and an
`AtlasTexture` work too.

An `AnimationPlayer` gives the frames their times. Each of its animations with a track on the `frame` of such a sprite is an
animation of the atlas. The name of the sprite goes before its name:

```text
object coin sprite_index coin.Sprite2D/spin
```

- The time of a frame is how long the track shows it, in whole milliseconds.
- A track that goes from one frame number to another shows each frame between the two, as in Godot.
- An animation of a library has the name of the library too, as in `Hero/extra/run`.
- A second sprite with the same name has its path in place of the name, as in `Arm/Sprite2D`.

The other tracks of an animation stay in the text alone, and so do `flip_h` and `flip_v`. A track with a curve between two
frames stays out of the atlas, and the import says so.

## The map for a game

A scene of Godot 3 or 4 with tiles also gives a map. The import writes two files for it beside the text:

- `level.game.map`, [a map text](map_format.md) with the words of Tiled.
- `level.game.png`, the image of its tiles.

```text
map level level.game.map
```

The import finds the tile sets and their images in the project, the first folder upward with a `project.godot`. A tile of
Godot can have any size, with an offset, turns and a color of its own. The new image has each tile as the layer shows it,
and only the tiles of the map.

- Each `TileMapLayer` is a layer, and so is each layer of a `TileMap`. The layers go by their `z_index`, and then in the
  order of the scene.
- A layer keeps its place, its `modulate` and whether it shows. The nodes that hold it count too, and so does a `scale`.
- A square grid is orthogonal in the map. A grid of diamonds is isometric, and one of hexagons or with a half offset is
  hexagonal. Each layout of Godot 4 works.
- An animated tile keeps its pictures and their times.
- The map begins at the cell at the top left of all its layers. A place in the game is thus another one than in Godot.

These are the flags of a tile:

| Flag | The tile |
|---|---|
| the name of a custom data layer | has `true` there |
| `collision` | has a shape of a physics layer |
| `one_way` | has a shape that stops from one side |
| `solid` | has a shape that fills its cell, in a square grid. It stops an instance |

A tile with a smaller shape stops nothing by itself, as a solid tile of reddo is a whole cell. A game asks for the flag, as
in `tile.player.collision`.

### What stays out of the map

The import says so for each of these layers, and its text stays whole:

- A layer with another grid than the first one.
- A layer with a turn, a skew or a mirror.
- A layer whose tile set is in the scene that this one inherits.
- A layer of a scene of Godot 2, and one of Godot 3 with `compatibility_mode` or the mode `Custom`.

The order of the draw by `y_sort_enabled` and the `z_index` of a single tile do not come into the map. The lines of a grid
of hexagons are three quarters of a cell apart. Where that is no whole number of pixels, the map rounds it down, and the
import says so.

## The blanks of a file

Godot writes each blank by a rule, and the text does not show those blanks. A file that a person changed can have other
ones. The text then has a statement for each place, after `format`:

```text
blank 38 "\n\n"
```

The number counts the words and the marks of the file before that place. A change of the text moves the places. The file
then has the same words with those blanks in other places. Delete the statements `blank` to give the file the blanks of
Godot.

## What an import refuses

- A file whose first section is not `gd_scene` or `gd_resource`. The file `project.godot` is no such file.
- A file whose brackets or quotes do not close, and one with a comment inside a value.
- The binary files `.scn` and `.res`. Godot saves each scene and each resource as a text too.
