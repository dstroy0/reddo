# Lights

The lights are the 2D lights of Unity, with the same names and the same defaults.

![A dark room with a lantern, a window and shadows](../images/game_lights.png)

## A dark room with a lamp

```text
light night global color 8090c0 intensity 0.6
light lamp spot color ffe0a0 intensity 1.2 outer_radius 90
object player sprite_index robot.robot.idle light lamp light_y -24
```

- A game with no `light` draws each color as it is.
- A `global` light is the same everywhere. A low intensity makes the night.
- A `spot` goes with each instance of the object that names it. `light_x` and `light_y` move it from the instance.

## Shadows

Two things block the light:

- a tile with the flag `shadow`
- an object with a `shadow_caster`:

```text
object crate sprite_index props.crate shadow_caster collider_2d
```

| `shadow_caster` | The shape |
|---|---|
| `collider_2d` | the box of the collisions |
| `sprite_renderer` | the outline of the picture |
| `sprite_skin` | the box of the bones |
| `shape_editor` | points that you give with `caster_point`, or that you drag in the Scene |

`shadow_strength`, `shadow_softness` and `shadow_length` of the light change the look of its shadows.

## The kinds

| Kind | For |
|---|---|
| `global` | the light of the whole room |
| `spot` | a lamp, a torch, or a cone with `inner_angle` and `outer_angle` |
| `freeform` | a window or a pool of light, with points of its own |
| `sprite` | a glow with the colors of a picture |
| `mesh` | a hard shape of triangles |

## A flame

A key of a light can take the name of a variable. An alarm then changes the light:

```text
light embers sprite sprite props.glow intensity flame
object brazier sprite_index props.brazier light embers
variable brazier flame 1.3
create.brazier self.alarm.0.set(8)
alarm.0.brazier self.flame.set(1.5)
alarm.0.brazier self.alarm.1.set(6)
alarm.1.brazier self.flame.set(1.2)
alarm.1.brazier self.alarm.0.set(9)
```

## Normal maps

Put a normal map beside an image: `floor.png` and `floor_n.png`. Then give the light `normals accurate`. The light then
falls on the sides of the stones. A file with `_m` at its end is a mask, and a `blend_style` reads it.

## In the window

A press on a light in the Hierarchy or the Scene shows its keys in the Inspector. The menu GameObject makes each kind.
`Light Batching` of the menu Window shows what the lights cost. [The game format](../reference/game_format.md#lights) has
each key.

`examples/reddo2d/lights.game` uses all of this.
