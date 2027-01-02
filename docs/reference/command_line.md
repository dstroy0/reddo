# The command line

| Word | Work |
|---|---|
| `reddo <file>` | a skeleton or a game in the window |
| `reddo export <skeleton> <folder> json` | the JSON. `binary`, `json+pack` and `binary+pack` are the other kinds |
| `reddo export <skeleton> <folder>/ html` | the page `<skeleton>.html` in the folder |
| `reddo export <skeleton> <folder> <settings>` | the export of a settings file |
| `reddo export <settings>` | the same, with `input` and `output` from the settings |
| `reddo bake <skeleton or game> <folder>` | the pages and the `.atlas` of the skeleton, or of each skeleton of the game |
| `reddo package <game> <file>` | one file of the game and of all that it plays with: a `.pack`, or a program ([One file for a game](../game/package.md)) |
| `reddo pack <images> <folder> <name>` | an atlas of a folder of images. A settings file can stand for the name |
| `reddo unpack <atlas> <folder>` | the images of an atlas |
| `reddo mix <skeleton> <name> <animation>...` | an animation in the skeleton that plays the others at one time |
| `reddo rig <sheet> <body> <skeleton>` | a skeleton from the layers of a character sheet and the joints of a body ([how](../skeleton/motions.md#a-character-sheet-on-the-bones)) |
| `reddo turn <skeleton> [<animation>...]` | the animations from other sides: the front, the back and between them ([how](../skeleton/motions.md#one-motion-from-each-side)) |
| `reddo measure <skeleton> [<animation>...]` | the numbers of each animation that tell how well it moves |
| `reddo clean <skeleton>...` | Clean Up of each animation of the skeleton, which then has the new text |
| `reddo import <file>` | a skeleton beside each JSON, binary or PSD |
| `reddo import <map>` | [a map text](map_format.md) beside each TMX, TSX or TX file of Tiled, or beside its JSON form |
| `reddo export <map> <folder> tiled` | the file of Tiled of a map text |
| `reddo export <map> <folder> tiled_json` | the JSON file of Tiled of a map text |
| `reddo export <map> <folder> tiled --set version=1.8` | [the file for one version of Tiled](map_format.md#a-file-for-one-version-of-tiled) |
| `reddo import <sprite>` | [a sprite text](sprite_format.md) beside each file of Aseprite |
| `reddo export <sprite> <folder> aseprite` | the file of Aseprite of a sprite text |
| `reddo import <yy>` | [a text](engine_format.md) beside each room, tileset or sprite of GameMaker |
| `reddo export <map> <folder> gamemaker` | the file of GameMaker of such a text, or a room of a map of Tiled |
| `reddo import <ldtk>` | [a text](engine_format.md) beside each project or level of LDtk |
| `reddo export <map> <folder> ldtk` | the file of LDtk of such a text, or a new project of a map of Tiled |
| `reddo export <map> <folder> ldtk <maps>` | the same project, with the changes of its maps of Tiled in the folder `<maps>` |
| `reddo export <map> <folder> tiled` | a file of Tiled for each level of LDtk, or for a room of GameMaker |
| `reddo import <ske.json>` | [a skeleton with its images](dragonbones_format.md) and a text beside each `_ske.json` of DragonBones |
| `reddo export <armature> <folder> dragonbones` | the file of DragonBones of such a text |
| `reddo import <atlas json>` | [the atlas for a game and a text](atlas_format.md) beside a JSON atlas of TexturePacker or of Aseprite |
| `reddo export <textureatlas> <folder> texturepacker` | the JSON atlas of such a text |
| `reddo import <atlas xml>` | [the atlas for a game and a text](atlas_format.md) beside an XML atlas of Starling or of Sparrow |
| `reddo export <textureatlas> <folder> starling` | the XML atlas of such a text |
| `reddo import <atlas plist>` | [the atlas for a game and a text](atlas_format.md) beside a `.plist` atlas of Cocos2d |
| `reddo export <textureatlas> <folder> cocos` | the `.plist` atlas of such a text |
| `reddo import <atlas pct>` | [the atlas for a game and a text](atlas_format.md) beside a compact atlas of Phaser 4 |
| `reddo export <textureatlas> <folder> phaser` | the `.pct` atlas of such a text |
| `reddo import <fnt>` | [a text](font_format.md) beside each bitmap font of BMFont, also beside one with the end `.xml` |
| `reddo export <font> <folder> bmfont` | the `.fnt` file of such a text |
| `reddo import <tscn>` | [a text](godot_format.md) beside each scene of Godot, and beside each resource, a `.tres` file. Animations also give the atlas for a game, and tiles give a map with its image |
| `reddo export <scene> <folder> godot` | the `.tscn` or the `.tres` file of such a text |
| `reddo import <defold atlas>` | [a text](defold_format.md) beside an `.atlas`, a `.collection` or another file of the editor of Defold. An atlas and a tile source also give the atlas for a game, and a tile map gives its map |
| `reddo export <text> <folder> defold` | the file of Defold of such a text |
| `reddo import <Map001.json>` | [a text](rpgmaker_format.md) beside a map or another data file of RPG Maker MV or MZ. A map also gives the map and the image for a game |
| `reddo import <Map001.rvdata2>` | [a text](rpgmaker_ruby.md) beside a data file of RPG Maker XP, VX or VX Ace. A map also gives the map and the image for a game |
| `reddo import <Map0001.lmu>` | [a text](rpgmaker_lcf.md) beside a map, a database or a tree of maps of RPG Maker 2000 or 2003. A map also gives the map and the image for a game |
| `reddo export <text> <folder> rpgmaker` | the data file of RPG Maker of such a text |
| `reddo import <rpy>` | [a text](renpy_format.md) beside a script of Ren'Py. Its images also give the atlas for a game |
| `reddo export <text> <folder> renpy` | the script of Ren'Py of such a text |
| `reddo import <gif>` | [an atlas for a game](../game/moving_images.md) and its image, also from an `.apng`, a FLIC film and a file of Aseprite |
| `reddo import <map> --rtp <folder>` | the map of RPG Maker with the images of [a run-time package](rpgmaker_ruby.md#images-of-the-rtp) in that folder |
| `reddo import <file> --merge <skeleton>` | the animations of the file, put into that skeleton |

An import or an export of a map writes its text through a file on the disk, in the folder of the settings. Thus a map of
200 MB takes about 2 MB of memory, and the disk needs room for the text a few times.

The word for the window takes two options of Spine, before the file or after it:

- `--animate-mode` opens a skeleton in animate mode, with its first animation.
- `--no-save-prompt` closes the window with no question about unsaved changes. The file does not get
  them. Only an automatic backup can have them.

`--set <name>=<value>` changes a member of the settings, after their file, and a run can have many. The names are those
of a settings file: `--set fps=12`. A member of the packer of an export starts with `packAtlas.`, such as
`--set packAtlas.maxWidth=512`, and the pack has the same names with no start.

The variable `REDDO_ARGS` of the environment holds arguments for each export, pack and unpack, as `SPINE_ARGS` of Spine
4.3 does. Blanks part them, and a part in double quotes keeps its blanks. An option of the command line comes after
them, and thus its `--set` wins.

A clean deletes the keys that change no pose, as Clean Up in the editor does ([Clean Up](../skeleton/playback.md#clean-up)).
It says the count of them for each skeleton, and it writes no file where the count is 0. A folder stands for each skeleton in it.

A mix plays each animation over those before it: `reddo mix hero.skeleton run_and_wave run wave +shake`. A `+` before a
name adds the change of that animation to the pose under it. The mix is as long as its longest animation, and `--seconds`
gives it another length. A shorter animation repeats. `--then` begins the next step, which plays after the one before it, and
`run*3` repeats an animation ([how](../skeleton/motions.md#play-many-at-one-time)).

Each animation of a mix is a [slider constraint](../skeleton/constraints.md#slider-constraints), which two mixes can share.
Thus a change of `run` changes each mix with it. A name that is there is a refusal, and `--replace` takes its place. A mix
can take another mix, and it then has its own sliders for it.

A measure says the seconds and the keys of each animation, and its gap. The gap is how far the end of a bone is at most from
its place at the start, where the animation repeats. Each `--foot <bone>` names a bone whose end is a foot, and `--way
<animation>` names the animation that moves the character:

```sh
reddo measure stick.skeleton walk --way walked --foot root.spin.hips.leg_left.shin --foot root.spin.hips.leg_right.shin
```

It then says how far a foot slides over the ground in one stand. It also gives the part of the time with no foot down. With
`--slide <n>` a foot that slides further gives the exit 1.

A merge takes a skeleton of reddo, a JSON or a binary. An animation whose name is there stays out, and with
`--replace` it takes the place of the old one. Each `--animation <name>` picks one animation.

A skeleton with other names of its bones takes the animations by what its bones do
([how](../skeleton/motions.md#give-the-motions-to-another-character)). The two skeletons must each have an IK constraint of
two bones.

`--limb <bone>` takes one limb alone. `--onto <bone>` takes a thing with one bone, as a
sword, and puts it on that bone with its images and its animations. Its bars stay out, and so does a motion that turns them. `reddo turn` makes the views
of such a motion ([how](../skeleton/motions.md)). With no such constraint, an animation
of a bone that is not there is a refusal, and the skeleton then stays as it is.

A path can have wildcards in its last part, as in Spine 4.3: `*` is any characters, and `?` is any one character. An
import, an export and a clean take one for their files, and `--project` of a pack takes one too.

A folder of skeletons in place of the skeleton exports each of them. A JSON or a binary has the name of its skeleton.
Thus a second skeleton of one name is a refusal, and the first file stays.

`--clean` turns on Animation clean up for an export, and the skeleton stays as it is. `--export-all` turns on Export
all: a skin, an attachment and an animation with `export false` go out too. `--project <skeleton>` gives the pack the
hulls of the meshes of that skeleton.
