# Lights of a game

This page has the lights and the shadows of [a `.game` file](game_format.md), with each of their keys.

The lights of a game are the 2D lights of Unity. A light is `light <name> <kind>` and its keys. The kind is one of
these:

| Kind | Light |
|---|---|
| `global` | the same light at each pixel of its layers |
| `spot` | a light at a place, out to its outer radius, inside its outer angle |
| `freeform` | a light inside the shape of its points, with a band of falloff outside the shape |
| `sprite` | the light that the colors of a sprite give, over the sprite at its place |
| `mesh` | the light of the triangles of its points, whole, with no falloff, as the mesh of a Light2DProvider of Unity is |

An object names a light with its `light` key. Each instance of the object carries a copy of the light, at the place of
the instance plus `light_x` and `light_y`. A spot, freeform, mesh or sprite light lights only through those
instances. A global light lights once, whether an object names it or not. The light of an instance and its shadow
caster are in the world while the instance is, whether it is visible or not. Each frame of the window puts them
between the places before the step and after it, as it puts the instance.

Unity uses one global light for each blend style on each layer. So two global lights with one blend style and a layer
in common stop the read at the line of the second.

The light of an instance takes the scale and the turn of the instance. The `image_xscale` and the `image_yscale` scale
its place from the instance, the points of a freeform or a mesh light, and the box of a sprite light. The `image_angle`
then turns them, and it turns the direction and the shadow angle. The radius, the falloff and the shadow length keep
their pixels.

A negative scale mirrors the place, the direction and the points. The sprite of a sprite light goes to the other side
of the place, and its colors do not mirror. A sprite light or a mesh light with a scale of 0 lights nothing.

A shadow caster takes its shape from its source, as Unity's Shadow Caster 2D does. A `collider_2d` caster is the box
of the mask of the instance, as the collisions take it. A `shape_editor` caster is the shape of the `caster_point`
statements of its object, in their order, in pixels from the place of the instance. The points take the scale and the
turn of the instance. A child object takes the points of its parent where it has none of its own.

A shape of 1 or 2 points stops the game at the line of the object. A `shape_editor` caster with no points is the
mask of the instance. A `caster_point` of an object of another source stops the game at the line of the point.

A `collider_2d` caster whose sprite has live limbs and a ragdoll casts a box for each body of its ragdoll. Unity
gives each collider of a ragdoll its own shape the same way. The box goes along the bone of the body, and it holds
each capsule of the slot of the body. A `sprite_skin` caster is the box of the points of the bones of the live limbs.
Unity takes the bounds of the bones of a Sprite Skin the same way. A point that the ragdoll holds is at its place in the ragdoll,
and each other point is at its place in the pose.

A `sprite_skin` caster whose sprite has no live limbs is the mask of the instance. A `collider_2d` caster with no live
limbs or no ragdoll is the mask of the instance too.

The `casting_option` sets the shadows of a caster. A caster with `cast_shadow` or `cast_and_self_shadow` casts a
shadow from its edges. A caster with `self_shadow` or `cast_and_self_shadow` takes its own shadow on its sprite. Any
other caster keeps the shadow off its sprite.

The pixels of the sprite at and above the `alpha_cutoff` are the renderer of the caster on the `caster_layers`. A
caster that draws no sprite has no renderer, and its shape takes the place of the renderer. A tile with the flag
`shadow` casts on each layer, and its cutoff is 0.1.

The `trim_edge` moves each edge of the shape of a caster in by its pixels before it casts, as Unity's Trim Edge does.
A shape that the trim closes or turns inside out casts nothing. The casters of one `composite` group above 0 cast the
outline of their union, as the casters under a Composite Shadow Caster 2D of Unity do. An edge of one of them that
goes into another of the group casts only its part outside. The tiles with the flag `shadow` of a map are one group in
the same way.

A `sprite_renderer` caster is the outline of the frame on show of the mask of the instance. Where the object has no
mask, it is the outline of the frame on show of the sprite of the instance. Unity's Shadow Caster 2D takes the shape of
the sprite in the same way. The outline goes round the pixels whose alpha is at or above the `alpha_cutoff` of the
object. It starts at the first such pixel in the order of the rows. It keeps each pixel that touches the shape at a
side or at a corner.

Each corner that the outline keeps is the corner farthest from the lines between the corners before it. It stops where
no corner is more than half of the diagonal of a pixel from those lines. Thus a stair of single pixels goes, and an arm
one pixel wide keeps its corners. The outline takes the scale and the turn of the instance.

Each frame of each sprite of pixels has its outline at each alpha cutoff of the `sprite_renderer` casters. Thus a change
of the sprite or the mask in the play casts the shape of the new frame. The outlines take one cell at their count when
the game starts. A `sprite_renderer` caster of a sprite with live limbs casts a shape of eight sides about each
capsule of the limbs. The sides of each shape touch its capsule. A picture of live limbs casts its
outline at the alpha cutoff, moved as its mesh moves it.

The lights, their points and the sides of the casters of a frame have no bound of count. They take one cell at their
count. A frame of more than that cell holds takes a larger cell, and the cell before it goes back.

A `sprite_renderer` caster whose object has no mask and no sprite stops the game at the line of the object.

Each image of the game can have a normal map and a mask beside it. A page, a tileset or an image layer `<name>.png`
or `<name>.svg` has its normal map in `<name>_n.png` and its mask in `<name>_m.png`. Each is a PNG at the size of the
image, and its colors are values. Thus the alpha does not multiply them.

An image with no such file has none. A sprite on a layer that a light lights reads the normal map and the mask of its
page. A normal map or a mask of another size stops the game at its start.

A page that the game bakes from a skeleton takes them from the art of the skeleton. The image `<path>` of the art has
its normal map in the image `<path>_n` and its mask in the image `<path>_m`. Each is a PNG file or a group of the SVG
file, as the image is. An image of that art with no such image shows the flat normal and white. A skeleton of strokes
alone has none.

A bake that writes an atlas writes the two beside each page, under the names above.

| Key | Value | Default |
|---|---|---|
| `color` | 6 hex digits of red, green and blue | `ffffff` |
| `alpha` | the opacity of the light, from 0 to 1 | 1 |
| `intensity` | the multiplier of the color, 0 or more | 1 |
| `layers` | the layers that the light lights, `far`, `near`, `instances` and `front`, with a comma and no space between two | all four |
| `rendering_layers` | the rendering layers that the light lights, each a whole number from 0 to 31, with a comma and no space between two | 0 |
| `blend_style` | the blend style of the light, from 0 to 3 | 0 |
| `order` | the order of the light in its blend style, a whole number: a lower order draws first | 0 |
| `overlap` | `additive` adds the light to the light under it, and `alpha_blend` lays it over by its alpha | `additive` |
| `inner_radius`, `outer_radius` | the radius of the full light and the radius where the light ends, in pixels | 0 100 |
| `inner_angle`, `outer_angle` | the angle of the full light and the angle where the light ends, in degrees, from 0 to 360 | 360 360 |
| `direction` | the turn of the middle of the angle | 90 |
| `falloff` | the width of the band outside the shape of a freeform light, in pixels | 50 |
| `falloff_strength` | the curve of the falloff, from 0 to 1: a greater strength ends the light sooner | 0.5 |
| `sprite` | the sprite of a sprite light | none |
| `cookie` | the sprite whose frame multiplies the color and the alpha of a spot, freeform or mesh light, over the box of the light, turned with its direction | none |
| `shadows` | a truth: the shadow casters block the light | `true` |
| `shadow_strength` | the part of the light that a shadow blocks, from 0 to 1 | 0.75 |
| `shadow_softness` | the blur of the edge of a shadow, from 0 to 1 | 0.3 |
| `shadow_falloff` | the curve of the soft edge, from 0 to 1 | 0.5 |
| `shadow_color` | 6 hex digits: the light in a shadow takes this color times its own, by the part that the shadow blocks | `000000` |
| `shadow_length` | the length of a shadow past the edge that casts it, in pixels: 0 gives a shadow to the end of the light | 0 |
| `shadow_angle` | the turn of every shadow in degrees, as from a sun: a light that names none sends each shadow away from it | none |
| `shadow_side_softness` | the part of the softness at the sides of a shadow, from 0 to 1 | 1 |
| `shadow_back_softness` | the part of the softness at the end of a shadow, from 0 to 1: the shadow fades over that part of its length | 0 |
| `shadow_alpha` | the part of the strength that a shadow keeps, from 0 to 1 | 1 |
| `volume` | the part of the light that shows in empty space, from 0 to 1 | 0 |
| `volume_color` | 6 hex digits: the color of the light in empty space | the `color` of the light |
| `volume_shadow` | the part of that light that a shadow blocks, from 0 to 1 | 0 |
| `normals` | the normal maps that the light reads: `disabled`, `fast` or `accurate` | `disabled` |
| `normal_distance` | the height of the light over the plane of the sprites, in pixels | 300 |

The defaults are the values of a new light of Unity, at 100 pixels to a unit of Unity. An inner radius must not be
past the outer radius, and an inner angle must not be past the outer angle. A sprite light must name a sprite. Another
kind must not name one.

A key of a number can name a variable in place of a number. Then each instance that carries the light gives that key
the value of its own variable in each draw. Thus a rule changes the light, as an animation clip of Unity animates the
values of a Light 2D. The variable is one that the object of the instance has, or one that the world keeps.

The value of the variable keeps to the range of its key, and a blend style or an order takes its whole part. An inner
radius or an inner angle keeps to its outer value. A light has 4 such keys at most. A global light names no variable,
since no instance carries it. An object whose light names a variable that the object does not have stops the game at
the line of the object.

Only a spot, a freeform or a mesh light names a cookie. The box of a spot is its outer radius on each side. The box of a
freeform light holds its points and its falloff band. The box of a mesh light holds its points. Up in the cookie is the
direction of the light. The box turns with the instance.

A sprite light or a cookie shows the frame that the whole part of the image index of its instance names. The frame
keeps to the frames of the sprite, as the draw of the sprite keeps it. So the light plays with the animation of the
instance.

An `accurate` light takes the direction to the light at each pixel of a normal map. A `fast` light takes it at the
four corners of its box, as Unity takes it at the vertices of the mesh of the light. Then it blends the four across the
box with no new unit length. The box of a sprite light is its sprite.

The `rendering_layers` of a light and of a sprite are the rendering layers of Unity. Layer 0 is the Default layer. A
light lights a sprite only where the two share a rendering layer. A tile is on the Default layer, or on the
`rendering_layers` of its `tilemap`. A `global` light and the light of a light in empty space light every rendering
layer. A layer from 32 on, or a layer that comes twice, stops the game at its line.

A sprite with the `unlit` material takes no light and reads no normal map, as the Sprite-Unlit material of Unity draws
it.

`light_point <light> <x> <y>` puts a point at the end of the shape of a freeform light, from the place of the light.
A shape has 3 points at least, and it takes each point that the file gives it. A freeform light with no points is
a square 100 pixels on a side about its place.

The points of a mesh light are its triangles, three points for each in the order of the file. A mesh light has one
triangle at least. A count of points that is not a whole number of triangles stops the game at the line of the light.
The light is whole inside each triangle and ends at its edges. A mesh light has no `falloff` band. A point on a
light of another kind is a refusal.

`blend_style <index> <mode> [mask <channel> [inverted]]` gives the blend of a style. The light of the style multiplies
the colors of the layers, adds to them, or takes from them, as the mode is `multiply`, `additive` or `subtractive`. A
mask reads one channel of the mask page of each sprite, `r`, `g`, `b` or `a`, and it scales the light by that
channel. The alpha of a mask does not change its other channels. `inverted` scales the light by 1 less the channel.
Each style comes once at most.

A game that gives no style has the four styles of a new 2D renderer of Unity:

| Style | Mode | Mask |
|---|---|---|
| 0 | `multiply` | none |
| 1 | `additive` | none |
| 2 | `multiply` | `r` |
| 3 | `additive` | `r` |

`hdr_emulation_scale <n>` is the HDR Emulation Scale of the 2D renderer of Unity, where its light textures hold 8 bits.
The light of each style at a pixel is then kept from 0 to n, and it steps in 255 levels of n. Thus the scale 1 keeps
the light of each style at 1, and the light of two lights over a pixel adds to 1 at most. A game without the statement
keeps the whole light of each style, as a light texture of HDR holds it. The statement comes once at most.

`light_render_scale <s>` is the Light Render Scale of the 2D renderer of Unity. A side of its light texture is the side
of the view times s, as a whole number, 1 at least. Each texel takes the light at its center. Each pixel then blends
the four texels about it, as a bilinear sample reads them. Thus a lower scale gives softer light for less work.

A game without the statement takes 0.5, as a new 2D renderer of Unity does. The scale 1 makes the light at each pixel.
The statement comes once at most.
