# From another program

reddo takes its words from programs that you can know already. This page gives the place of each part here.

## From Spine

reddo2d works as the editor of Spine 4.3 does, with its tools, its views and its hotkeys.

| Spine | reddo |
|---|---|
| a `.spine` project | a `.skeleton` file, which is a text |
| the tree | the Hierarchy, with the properties of the selection in the Inspector |
| the views | the tabs Dopesheet and Graph at the foot, and the floating panes of the menu Window |
| Settings, Hotkeys | [Preferences](../window/preferences.md), with Keyboard Shortcuts in it |
| the command line | [the command line](../reference/command_line.md) of `reddo` |
| the web player | [the page of an HTML export](../skeleton/web_page.md) |

[The import](../skeleton/spine_import.md) takes the JSON and the binary of the versions 3.5 to 5.0. The export writes
them too. In the text of a skeleton y goes down and a positive rotation is clockwise, and the import turns both.

## From Unity

| Unity | reddo |
|---|---|
| Scene | a room of a `.game` file, which the tab Scene shows |
| GameObject | an `instance` |
| Prefab | an `object`: each instance takes its values |
| Script | the lines of events of the `.game` file |
| `Awake`, `Update` | the events `create` and `step` |
| Input | the events `key` and `pad` |
| Light 2D, Shadow Caster 2D | a `light`, and the key `shadow_caster` of an object |
| Tilemap | a layer of a map of Tiled, and the statement `tilemap` |
| Pixel Perfect Camera | `crop_frame`, `grid_snapping` and `filter_mode` |
| Hierarchy, Inspector, Project, Console | the same names, in [the window](../window/index.md) |

The y axis goes down here, and one unit is one pixel.

## From GameMaker

| GameMaker | reddo |
|---|---|
| Object, with a parent | `object`, whose parent is the front of its name: `enemy.bat` is a child of `enemy` |
| Instance variables | the same names: `x`, `hspeed`, `image_index` |
| Create, Step, Alarm, Collision, Destroy | the events `create`, `step`, `alarm`, `collision` and `destroy` |
| Draw GUI | the event `draw_gui` |
| `instance_create_layer` | `instance.create` |
| `audio_play_sound` | `audio_play_sound` |
| `room_goto` | `room.goto` |
| Room | a `map` of Tiled |

Each line has one action, and there is no script language. The conditions stand before the action.

## From Tiled

reddo reads the `.tmx` and the `.tmj` files of Tiled as they are. Make each room in Tiled, and name it with `map`. A map
can also go into [a text of reddo](../reference/map_format.md), and from there back to the same file of Tiled. It can
become [a project of LDtk or a room of GameMaker](../reference/engine_format.md) too.

| Tiled | reddo |
|---|---|
| a tile layer | draws in the order of the map, with its parallax, its opacity and its tint |
| an object, by its class | an instance of the object with that name |
| a bool property of a tile | a flag: `solid` stops instances, and `shadow` casts a shadow |
| an animated tile | plays |
| an image layer | the picture of a background |

[Maps](../game/maps.md) gives the steps.
