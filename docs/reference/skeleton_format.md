# The skeleton

A skeleton is a text file in UTF-8 with the extension `.skeleton`. It holds the art of one character or one scene. Its parts are its
bones, its `slot` records, its skins and their attachments, its constraints, its events and its animations. The words are the
words of the Spine JSON format, and a dot chain takes the place of each `parent` and `bone` field.

The read checks each statement and refuses the whole file at the first fault. A refusal gives a reason and the
number of the line. No part of a refused file stays.

```text
skeleton hero
fps 12
size 64 64
images hero.svg
bone hero x 32 y 60
bone hero.arm.left x 4 y -30 length 18 inherit noScale
slot hero.arm.left.sleeve attachment sleeve
skin default
attachment hero.arm.left.sleeve.sleeve region path arm-left
attachment hero.arm.left.sleeve.hat region
circle 0 0 6 color c03030ff
end
attachment hero.arm.left.sleeve.hitbox boundingbox
vertices 8 4 24 4 24 32 8 32
end
end
ik hero.leg.left.ik bones hero.leg.left hero.leg.left.lower target hero.foot.left.target bendPositive true
event step
animation walk
time 0
hero.arm.left.rotate(deg -20)
time 0.333 curve stepped
hero.arm.left.rotate(deg 20)
hero.arm.left.sleeve.attachment(hat)
event step
end
```

## Lines and words

The read splits a line into words at spaces and tabs. A word in double quotes holds its spaces, and the quotes do not
belong to the word. In the brackets of a chain, a comma splits words too, and a word in double quotes holds its commas. A line with no words, and a line whose first word begins with `;`, hold no statement.

A number is decimal, with `-` before it where it is below 0, and with `.` before its fraction. A truth is `true` or
`false`. A color is 8 hex digits, `rrggbbaa`, and a dark color is 6 hex digits, `rrggbb`, as Spine writes them.

## Places and turns

A place is in pixels, with x to the right and y down, as the pixels of the bake go. A turn is in degrees, and a turn
above 0 goes clockwise on the screen.

## The chain is the hierarchy

Each bone, `slot` and constraint has a dot chain for a name. The parent of a bone is the bone of the longest front of its
chain. The bone of a `slot` is the bone of the longest front of the `slot`'s chain. The `slot` of an attachment is the `slot`
of the longest front of the attachment's chain. The rest of the chain is the name of the attachment.

A bone comes after its parent. A bone takes from its parent through the matrix of the parent alone, as its `inherit`
gives it. A value that a bone leaves out takes the default of Spine.

Two things of one kind must not share a name, and the bones and the `slot` records count as one kind here. Things of
different kinds can share a name, as in Spine. Each of `ik`, `transform`, `path`, `physics` and `slider` is a kind.

A name can hold blanks, commas and brackets. It then stands in double quotes, and so does the name before the timeline
of a key. A name holds no double quote and no tab.

A dot parts two links of a chain. Thus a dot inside one name is `%2e`, as in `bone root.arm%2e01`. The import from Spine
puts it there, and the export gives the dot back. A name that has the text `%2e` itself has `%252e`.

```
bone "root.left arm" x 4
animation "run fast"
time 0
"root.left arm".rotate(deg 20)
end
```

## The bounds

| Bound | Value |
|---|---|
| bytes of a file | 64 MiB |
| bytes of a line | 65535 |
| words of a statement | 512 |
| bytes of a name or a chain | 511 |
| words in the brackets of a chain | 8 |
| bones | 256 |
| `slot` records | 256 |
| skins | 64 |
| attachments | 1024 |
| constraints | 64 |
| animations | 1024 |
| shapes of all the attachments | 16384 |
| images of a sequence | 1024 |
| PSD files | 16 |
| vertices of a path | 768 |
| bones of a vertex | 16 |

## The head

The first statement is `skeleton` and the name of the skeleton. These statements can follow it at the top.

| Statement | Meaning |
|---|---|
| `x <x>` and `y <y>` | the place of the box round the setup pose |
| `size <width> <height>` | the size of the box round the setup pose, and the size of each frame of the bake |
| `fps <frames>` | the frames of each second of the bake, from 1 to 240 |
| `images <path>` | the SVG file or the folder of PNG files and JPEG files that holds the art. Of two files of one name, the PNG goes first |
| `audio <path>` | the folder of the audio of the events |
| `referenceScale <scale>` | the pixels of one unit of the physics |
| `imagesEnabled <truth>`, `audioEnabled <truth>` | whether the editor of Spine 5.0 shows the images and plays the audio |
| `blendAmounts false` | a binary of an early beta of 5.0, whose blends have no amount |
| `hash <text>` | the hash of the Spine export that the skeleton comes from |
| `spine <version>` | the whole version of that export, such as `4.2.22` |
| `layout columns <count>` or `layout members <count>` | the lines of that JSON, where they are not those of its version |
| `strings <text> …` | the table of texts of a Spine binary, in its order. The lines of it stand together |
| `psd <path>` | a PSD file that gave images to the skeleton, for the editor alone |

The statements from `hash` to `strings` are for [the trip to Spine and back](../skeleton/spine_import.md#the-trip-back). The
pose and the bake do not read them. `size 0 0` is the size of an export with none, and `audio ""` is an empty path that the export
gives.

A statement `psd` has the path of the file from the folder of the skeleton. Its keys are the settings of the import, and
the editor imports the file again with them. The bake does not read the file.

| Key | Value | Default |
|---|---|---|
| `scale` | the scale of each image, from 0.01 to 64 | 1 |
| `pad` | the padding of each image in pixels, from 0 to 4096 | 1 |
| `trim` | a truth: whether the import trims the whitespace of each image | `true` |
| `hidden` | a truth: whether the layers that do not show come too | `false` |
| `delete` | a truth: whether the import deletes the images that it leaves over | `false` |
| `replace` | a truth: whether a new attachment takes the place of the old one | `false` |

## Bones

`bone <chain>` and the keys of the bone.

| Key | Value | Default |
|---|---|---|
| `x`, `y` | the place, from the parent | 0 |
| `rotation` | the turn in degrees | 0 |
| `scaleX`, `scaleY` | the scale | 1 |
| `shearX`, `shearY` | the shear in degrees | 0 |
| `length` | the length | 0 |
| `inherit` | `normal`, `onlyTranslation`, `noRotationOrReflection`, `noScale` or `noScaleOrReflection` | `normal` |
| `transform` | the older key of `inherit` | |
| `skin` | a truth: whether the bone is only in the skins that name it | `false` |
| `color` | the color of the bone in the editor | `989898ff` |
| `icon` | the icon of the bone in the editor | none |
| `iconSize` | the scale of the icon | 1 |
| `iconRotation` | the turn of the icon in degrees | 0 |
| `visible` | a truth | `true` |
| `name` | a truth: whether the viewport always shows the name of the bone | `false` |
| `select` | a truth: whether a press in the viewport selects the bone | `true` |

## `slot` records

`slot <chain>` and the keys of the `slot`. The `slot` records draw in the order of the file.

| Key | Value | Value where it is absent |
|---|---|---|
| `attachment` | the name of the attachment of the setup pose | none |
| `color` | the tint | `ffffffff` |
| `dark` | the dark color of a tint of two colors | none |
| `blend` | `normal`, `additive`, `multiply` or `screen` | `normal` |
| `visible` | a truth | `true` |

## Skins and attachments

A skin block begins with `skin`, its name and its keys, and ends with `end`. The key `bones` names the bones of the
skin, and the keys `ik`, `transform`, `path`, `physics` and `slider` name the constraints of the skin. Each takes the
words after it up to the next key. `export false` keeps the skin and its attachments out of an export of data.

A pose has one skin, as in the runtimes of Spine. A bone with `skin true` is active only where that skin names it. The
skin makes the parents of each bone that it names active too, and each bone with `skin false` is active. A constraint
is active where the bone of its target is active. A constraint with `skin true` must also be in the skin. A constraint
that is not active moves nothing, and a `slot` of a bone that is not active shows no attachment.

A skin block holds its attachments. An attachment is `attachment <slot chain>.<name> <type>` and the keys of the type.
The statements of its body follow it on their own lines. An attachment with a body ends with `end`.

Each type takes the key `export` with a truth, `true` where it is absent, as the property `Export` of Spine. With
`export false`, no export has the attachment, and an export of data has none of its keys. The linked meshes of a mesh go
with it.

A skin placeholder is a name of an attachment of a `slot` that each skin can fill, as in Spine. A skin that gives the
`slot` an attachment of that name fills the placeholder. The statement `placeholder <slot chain>.<name>` stands outside
each skin, and it keeps a placeholder that no skin fills yet. It takes no keys, and nothing draws it. A second
`placeholder` statement of one name is a refusal, and so is a chain that names no `slot`. The JSON of Spine has no
such placeholder.

| Type | Keys | Body |
|---|---|---|
| `region` | `name`, `path`, `x`, `y`, `rotation`, `scaleX`, `scaleY`, `width`, `height`, `color`, `count`, `start`, `digits`, `setup` | shapes |
| `boundingbox` | `color`, `unweighted` | `bind`, `vertices` |
| `point` | `x`, `y`, `rotation`, `color` | none |
| `clipping` | `end`, `color`, `inverse`, `convex`, `unweighted` | `bind`, `vertices` |
| `mesh` | `name`, `path`, `rotation`, `scaleX`, `scaleY`, `width`, `height`, `color`, `hull`, `wireframe`, `unweighted`, `count`, `start`, `digits`, `setup` | `uvs`, `triangles`, `edges`, `bind`, `vertices` |
| `linkedmesh` | `name`, `path`, `parent`, `skin`, `timelines`, `width`, `height`, `color`, `count`, `start`, `digits`, `setup` | none |
| `path` | `closed`, `constantSpeed`, `color`, `unweighted` | `lengths`, `bind`, `vertices` |

`name` is the name of the attachment itself, where the skin has it under another one. A `slot` and a key use
the name in the chain, and Spine calls it the placeholder.

A clip keeps the inside of its polygon. With `inverse true` it keeps the outside, as in Spine 4.3. With `convex true` it
cuts with the convex hull of its polygon, and one with `inverse` always does.

`unweighted` is the count of the first vertices that have no weights in a file of Spine 5.0. Here each of them has a
weight of 1 on the bone of its `slot`, which gives the same place. The export to 5.0 takes the weights off again.

A `boundingbox`, a `clipping` or a `path` with no `vertices` and no `end` is empty, as New of Spine makes one. An empty
clip clips nothing.

The `rotation`, `scaleX` and `scaleY` of a mesh move nothing, as its `vertices` hold its places. The editor changes them
with its tools, as Spine does. With `wireframe true`, the editor draws the edges of the mesh while it is not the
selection.

`path` names the image of a region or a mesh: a group of the SVG file, or a PNG file. A region or a mesh with no `path`
has its own name for the image. A region with shapes draws its shapes and no image. `end` names the `slot` where a clip
stops. A clip with no `end` stops after the last `slot`.

A region, a mesh or a linked mesh with `count` has a sequence, as in Spine. `count` is the count of its images. The name
of each image is `path` and a number, and the images have one size. `start` is the number of the first image, 1 where it
is absent. `digits` is the least count of the digits of a number, with zeros on its left, 0 where it is absent. `setup`
is the place of the image that the setup pose shows, from 0.

A region with shapes has no sequence.

```
attachment root.body.walk region path walk_ count 8 start 1 digits 2
```

An attachment with no `color` is white, as Spine gives it. A `boundingbox`, a clip and a path take the colors of
Spine for their type: `60f000ff`, `ce3a3aff` and `ff7f00ff`.

The point attachments of a frame give the root motion of the bake, from the first four of them in the draw order. A
foot on the ground goes back as the body goes forward. Thus the planted foot of a frame is the point that goes
furthest back across, to the left, toward the next frame. The root of the next frame is the root of the frame, less
the move across of that foot to the next frame.

The first frame has its root at 0, and the last frame goes on to the first.
The region of each frame holds its root and the root of the next frame in its `root`, in 16.16. An animation with no point
attachment has no `root`.

A game plays a skeleton live where each region draws strokes or a small image. A stroke is a `line`, `quad` or `cubic`
with a `stroke`, a `dot`, or a `circle` with no `stroke`. Each `slot` then blends `normal`, with no `dark`. The other
attachments are a `boundingbox` or a `point`.

An image that plays live is a PNG file with no side past 64 pixels, and its pixels are square. A sequence of such images
plays live too. The game draws each run of pixels of one color as a stroke. Thus the image turns, falls and takes light
with its bone. The ragdoll takes the image as one circle in its middle. A skeleton of images with no stroke plays its
baked frames.

A `dot`, a `circle` or an image must keep its shape in a live skeleton. Thus its bone, and each bone above it, has no shear. Its scale
across is equal to its scale down, in the setup pose and in each key. A coin that turns by its `scaleX` alone does not play live,
and its baked frames show the ellipse.

The bake keeps the joints of each frame and paints no pixels. Each frame of the game
draws each stroke as a line with round ends. The joints of the line are between two frames and between two steps of the game.

An `ik` of 1 or 2 bones of a skeleton that plays live is also a reach of its ragdoll. The first bone and the end of
the last bone must have points. The second bone of 2 must have a point of its own at its origin. A skeleton keeps
8 reaches at most. The reach keeps the `softness` and `bendPositive` of the `ik`. Its target bone is the name that a
game gives to `skeleton_bone_state_set`.

A `physics` constraint with a `rotate` above 0 makes its bone loose in the ragdoll, as a scarf or a braid is. The strength of the
body does not hold a loose bone. The body swings it, and it gives no push back to the body. A chain of short loose bones
makes a curve, as each joint between two of them bends 0.6 radians at most.

The drive of a loose bone takes the `strength` over the `mass` as its spring. The `damping` is the share of its speed that the
air leaves in each step. The gravity is the gravity of the instance. The other values move the drawn pose alone.

`vertices` and its numbers give x and y of each point. More lines of `vertices` add more points. Each list of a body is
one run of lines, and another list must not come between two of its lines.

A mesh draws its image on its triangles, as Spine draws one. The image of a group of the SVG file is the box of its
covered pixels, painted once. The image of a PNG file is the whole file. The UVs map the image onto the triangles.

| Statement | Meaning |
|---|---|
| `uvs` | u and v of each vertex, from 0 to 1 across and down the image |
| `triangles` | three places of vertices for each triangle, from 0 |
| `edges` | two places of vertices for each edge, from 0. A mesh can leave them out, as only its edit reads them |
| `bind` | a bone that the mesh is bound to, then its matrix a, b, c and d and its place x and y in the world at the bind |
| `vertices` | x and y of each vertex, or the bones of each vertex with their weights |

A mesh has 3 vertices at least, and two UVs for each vertex. A vertex with weights is the count of its bones, from 1 to
7, then the chain, x, y and the weight of each bone. Its place is the sum of each place through the matrix of its bone,
by its weight. The lines of `vertices` of one attachment all have weights, or none has them. A `boundingbox` and a clip
take weights in the same way, as in Spine. `hull` is the count of the vertices of the edge of the mesh, from 0 to the
count of its vertices.

The lines of `bind` come before the `vertices`, one for each bone, 64 at most. Their order is that of the bones list in
the Weights view of Spine. A bone of the list can have a weight of 0 on each vertex. Only the edit reads these lines.
With no `bind`, the list has the bones of the weights, bound in the setup pose.

A linked mesh draws its own image on the vertices and the triangles of its parent mesh. `parent` is the name of the
parent mesh, and `skin` is the skin of the parent mesh, `default` where it is absent. `slot` is the `slot` of the
parent mesh, and a statement with no `slot` has its parent in its own one. With `timelines true`, the default, the
linked mesh takes the deform keys of its parent.

A path is a chain of cubic curves that a path constraint moves its bones along, as Spine gives one. It draws nothing.
Its `vertices` are three for each knot: the handle before the knot, the knot, and the handle after it. They take
weights as the vertices of a mesh take them. A path has two knots at least.

`closed true` joins the last knot to the first. With `constantSpeed true`, the default, the constraint measures the
curves in the world. Else `lengths` gives the length from the start of the path to the end of each curve, one for each
knot. An export to Spine gives each path its `lengths`. It measures a path with none in the setup pose.

A shape draws with its color, `color <rrggbbaa>`, and fills. With `stroke <width>`, a shape draws its edge with a
round pen of that width.

| Shape | Meaning |
|---|---|
| `line x0 y0 x1 y1` | a straight line |
| `quad x0 y0 cx cy x1 y1` | a quadratic curve |
| `cubic x0 y0 cx0 cy0 cx1 cy1 x1 y1` | a cubic curve |
| `dot x y` | a dot as wide as the pen |
| `rect x y width height` | a rectangle |
| `circle x y radius` | a circle |
| `ellipse x y across down` | an ellipse |
| `path "<data>"` | the path data of SVG |

## Constraints

A constraint is `ik`, `transform`, `path`, `physics` or `slider`, its chain, and its keys. Each kind takes `order`, the
place of the constraint in the order of the pose, and `skin`, a truth. `bones` takes the words after it up to the next key.

| Kind | Keys |
|---|---|
| `ik` | `bones` (1 or 2), `target`, `mix`, `softness`, `bendPositive`, `compress`, `stretch`, `uniform`, `scaleY` |
| `transform` | `bones`, `target`, `rotation`, `x`, `y`, `scaleX`, `scaleY`, `shearY`, `mixRotate`, `mixX`, `mixY`, `mixScaleX`, `mixScaleY`, `mixShearY`, `local`, `localTarget`, `relative`, `clamp`, and a key for each map |
| `path` | `bones`, `target` (a `slot`), `positionMode`, `spacingMode`, `rotateMode`, `rotation`, `position`, `spacing`, `mixRotate`, `mixX`, `mixY` |
| `physics` | `bone`, `x`, `y`, `rotate`, `scaleX`, `shearX`, `limit`, `fps`, `inertia`, `strength`, `damping`, `mass`, `wind`, `gravity`, `mix`, the same seven with `Global` after them, and `scaleY` |
| `slider` | `animation`, `time`, `mix`, `loop`, `additive`, `bone`, `property`, `local`, `from`, `to`, `scale`, `max` |

`positionMode` is `fixed` or `percent`. `spacingMode` is `length`, `fixed`, `percent` or `proportional`. `rotateMode` is
`tangent`, `chain` or `chainScale`. A value that a constraint leaves out takes the value that Spine gives it.

A transform constraint takes the properties of its `target` to its bones, as in Spine 4.3. `local` reads the target in
its parent, and `localTarget` moves the bones in their parents. `localTarget` takes the value of `local` where it is
absent.

`rotation`, `x`, `y`, `scaleX`, `scaleY` and `shearY` go onto the properties of the target. With `relative true` a value goes onto that of the bone. Else it takes the place of that value, by its mix.

A map takes one property to another. Its key is the property of the target, a dot, and the property of the bones, as
`rotate.x`. The properties are `rotate`, `x`, `y`, `scaleX`, `scaleY` and `shearY`.

The value of a map has four numbers in
quotes: the offset of the target, the offset of the bones, the maximum and the scale. The bones take their offset plus
the scale for each unit of the target past its offset. `clamp true` keeps that value between the offset of the bones
and the maximum. A turn in the world goes from 0 down to -360 degrees.

With no map, each property goes to itself. With one map or more, only those maps move the bones.

```
transform dial bones face.needle target face.knob local true clamp true x.rotate "0 0 90 4.5"
```

`scaleY` says what a change of the scale along the bone does to the scale across it. An `ik` changes the scale with
`compress` and `stretch`, and a physics constraint with `scaleX`. With `none`, the default, the scale across stays.
With `uniform` it takes the same factor. `volume` divides it by the factor, and the bone keeps its area. `uniform true`
of an `ik` is the same as `scaleY uniform`, and `scaleY` wins where a statement has both.

A physics constraint gives its bone springs, as Spine gives them. `x` and `y` follow the moves of the bone, `rotate`
and `shearX` follow the turn of its tip, and `scaleX` follows the stretch of its tip. Each is a weight from 0 to 1,
and a weight of 0 has no spring. The springs step `fps` times each second. The state of the springs lasts from one
frame to the next, and it comes to rest at the start of each play.

A slider applies an `animation` to the pose, as in Spine 4.3. It has its place in the order of the constraints, and thus
it changes the pose that the constraints before it made. `mix` goes from 0 to 1. With `additive true` the values of
the animation add to the pose. With `loop true` a time past the end goes again from the start.

`time` gives the time in the animation, in seconds. A slider with a `bone` takes its time from one property of that
bone. `property` is `rotate`, `x`, `y`, `scaleX`, `scaleY` or `shearY`. With `local true` the value comes from the
bone in its parent, and otherwise from the bone in the world. The time is `to` plus `scale` seconds for each unit of
the value past `from`. `max` is the end of the range of the time that the editor of Spine shows, and the pose does not
read it.

```
slider blink animation eyes.close bone face.knob property x local true from 0 to 0 scale 0.02
slider breathe animation chest loop true additive true mix 0.5
```

## Events

`event <name>` at the top, and the keys `int`, `float`, `string`, `audio`, `volume` and `balance`, declares an event.
The `volume` is 1 where it is absent, each other number 0, and each text empty.

An event with an `audio` path plays a sound file. The path starts in the folder that the `audio` of the skeleton names,
and it can leave out the end of the name. The read tries `.wav`, `.mp3`, `.ogg` and then the path as it is. It takes a
WAV file of PCM in 8 or 16 bits, an MP3 file, or an OGG file of Vorbis, each in 1 or 2 channels.

The `balance` goes from -1, the left channel alone, to 1, the right channel alone. An export of AVI, MOV, WEBM or MP4 has the
sound of the event keys, where its setting `audio` is on. A sound file that is not there then refuses at the line of its event.

## Animations

An animation block begins with `animation` and its name, and ends with `end`. A `time` statement gives the time in
seconds of the keys after it. A time comes after the time before it.

`animation <name> start <seconds>` gives the time where a play of the animation starts, 0 where it is absent. The
physics comes to rest there. The bake and the preview start there, then go to the end and from 0 back to the start.
A play in a game can give a start of its own. A start past the last key is a refusal.

Two keys of one timeline can have one time, as in some exports of Spine. The one of the later line holds from that time
on.

`animation <name> layered true` says that the animation goes on top of other animations, as the checkbox `Layered` of Spine says it. Its
default is false. It changes no pose. Clean Up then keeps the first key of each timeline, as that key can hide the value of
an animation under it.

`animation <name> export false` keeps the animation out of an export of data, and out of an export of all animations as
images. The property `Export` of a skin, of an attachment and of an animation turns this key in the editor.

`time <seconds> curve <curve>` gives the curve from each key at that time to the next key of its timeline. The curve
is `linear`, `stepped`, or `bezier cx1 cy1 cx2 cy2`. The four numbers of a bezier go from 0 to 1 across the time and
the value of the step. A time with no curve is linear.

A key can give a curve of its own after its brackets, as the JSON of Spine 4 gives it. The curve of its own comes
before the curve of its `time`:

```
root.translate(px 0 0) curve bezier 0.1 0 0.2 4 0.1 0 0.3 8
root.rotate(deg 0) curve stepped
```

A bezier of its own has four numbers for each curve of the key: cx1, cy1, cx2 and cy2. Each cx is a time in seconds
inside the step. Each cy is a value in the unit of its curve. A key has a curve for each value that changes from key
to key:

| Timeline | Curves |
|---|---|
| `rotate`, `translatex`, `translatey`, `scalex`, `scaley`, `shearx`, `sheary`, `alpha` | 1 |
| `translate`, `scale`, `shear` | 2, x then y |
| `rgba` | 4, red, green, blue and alpha, each from 0 to 1 |
| `rgb` | 3 |
| `rgba2` | 7, the four of the color then the three of the dark color |
| `rgb2` | 6 |
| `mix` | 2 for an ik (the mix and the softness), 6 for a transform, 3 for a path, 1 for a physics constraint or a slider |
| `position`, `spacing`, the values of a physics constraint, and the `time` of a slider | 1 |
| `deform` | 1, from 0 at the key to 1 at the next key |

`share` and four numbers can follow a bezier of a key. They are the curve as parts of the step, as a JSON of Spine before
4.0 has it. The pose takes the handles. An export to such a version takes the parts, as long as they give the handles.

A key of `rotate` can have the angle of the file as a second number in its brackets. A version of Spine before 4.0
turns the shorter way, and its angle can be whole rounds away from the first one. The export to such a version takes
the second one, as long as whole rounds part the two.

```
root.rotate(10 -350) curve bezier 1.25 10 1.75 -20 share 0.25 0 0.75 1
```

The states of the handles of a key come last, as Spine names them, each at most once and in this order:

| State | Meaning |
|---|---|
| `automatic` | The handles take their angle from the values of the keys before and after the key. A drag of a handle ends it. |
| `separate` | A drag of one handle of the key leaves the other handle of the key where it is. Without it, the other handle turns to stay in line. |

```
root.rotate(deg 0) curve bezier 0.25 0 0.75 90 automatic
root.translate(px 0 0) separate
```

The handles of a key are its handle out, in its own curve, and its handle in, in the curve of the key before it. The
states change the edits of the Graph, and the pose and the bake do not read them.

`attachment`, `draworder`, `inherit`, `sequence`, `reset` and an event have no curve. A curve or a state on one of them is a
refusal for the count of words. So are a bezier with the wrong count of numbers and the states in another order.

A move of a key in the Dopesheet takes the handles with it, and so does a new value of the key. Each handle keeps its
place in the step and its height from its key, as Spine keeps them.

A key is a chain: the name of a bone, a `slot` or a constraint, a dot, the timeline, and the values in brackets. The
values of a bone go from its setup pose, as Spine gives them. A turn, a place and a shear add to the setup pose, and a
scale multiplies it. A timeline holds the setup pose before its first key.

Where two constraints of different kinds have one name, a key of one gives its kind first. The kind can stand before
the name of each other constraint too. A timeline that one of the two kinds has, such as `wind`, needs no kind.

```
transform sway.mix(0.5)
physics sway.mix(0.25)
```

A physics constraint with a key such as `windGlobal true` has that value global. A key with the word `physics`, the
timeline and no name then goes to each constraint with that value global, as in Spine. `physics reset` brings each
physics constraint to rest.

```
physics wind(-15)
physics reset
```

| Of | Timeline | Values |
|---|---|---|
| a bone | `rotate` | `deg` or `rad` and the turn |
| a bone | `translate`, `scale`, `shear` | x and y; `px` before the place, and `deg` before the shear |
| a bone | `translatex`, `translatey`, `scalex`, `scaley`, `shearx`, `sheary` | one value |
| a bone | `inherit` | a word of `inherit` |
| a `slot` | `attachment` | the name of an attachment, or none |
| a `slot` | `rgba`, `rgb`, `alpha` | a color, a color of 6 digits, or a number from 0 to 1 |
| a `slot` | `rgba2`, `rgb2` | a color and a dark color |
| a `slot` | `draworder` | the places that the `slot` moves in the draw order |
| a `slot` | `deform` | the name of an attachment with vertices, `skin` with its skin, and `offset` with the place of the first value that moves |
| a `slot` | `sequence` | the name of an attachment, `skin` with its skin, a mode, the place of an image, and the seconds of each image |
| an `ik` | `mix` | mix, softness, bendPositive, compress and stretch |
| a `transform` | `mix` | mixRotate, mixX, mixY, mixScaleX, mixScaleY and mixShearY |
| a `path` | `position`, `spacing` | one value |
| a `path` | `mix` | mixRotate, mixX and mixY |
| a `physics` | `inertia`, `strength`, `damping`, `mass`, `wind`, `gravity`, `mix` | one value |
| a `physics` | `reset` | none |
| a `slider` | `time`, `mix` | one value |

A key of `deform` moves the mesh, the path, the `boundingbox` or the clip of one skin, as in Spine. `skin` is `default` where it is absent, and it
comes before `offset`. A linked mesh with `timelines true` moves with the keys of its parent, and one with
`timelines false` moves with keys of its own.

The lines of `vertices` after a key of `deform` give its values, as Spine gives them. Each value adds to x or y of a
vertex of the mesh, from the place of `offset`, 0 where it is absent. For a mesh with weights, each value adds to x or y
of a weight. The values that a key does not give add 0.

A key of `sequence` plays the images of the sequence of its attachment, as in Spine. It starts at the image of the key,
0 where the key gives none. A linked mesh with `timelines true` plays with the keys of its parent. Before the first key,
the attachment shows the image of its `setup`.

```
root.body.sequence(walk loop 0 0.1)
root.body.sequence(walk skin red hold 3)
```

| Mode | The images |
|---|---|
| `hold` | the image of the key |
| `once` | to the last image, where they stay |
| `loop` | to the last image, then again from the first |
| `pingpong` | to the last image, then back to the first, and again |
| `onceReverse`, `loopReverse`, `pingpongReverse` | the same, from the last image to the first |

`draworder` with the names of slots after it is a key of a folder of the draw order, as in Spine 4.3. It names each
`slot` of the folder once, and the first one draws behind the others.

```
draworder root.hair/back root.hair/side root.hair/front
```

The key moves the slots that it names, and each other `slot` keeps its place. The keys with the same slots are one
timeline. They go after the keys of the whole draw order, and a larger folder goes before a folder in it. Such a key has
no curve.

`event <name>` in an animation is a key of the event at that time. It takes the keys `int`, `float`, `string`, `volume`
and `balance`, and each key that it leaves out takes the value of the event.

### The order of the names

An export puts the records of an animation in the order of their names, as Spine does. An export of Spine can have
another order, and its skeleton then has lines of `order` at the start of the animation:

```
animation walk
order bone root.hip root.hip.head root.hip.arm
time 0
root.hip.rotate(deg 10)
end
```

The word after `order` is the kind of the names: `bone`, `slot`, `ik`, `transform`, `path`, `physics`, `slider`,
or one of the next three. `attachment` has the slots of the keys of attachments, and `deform` has the attachments of one
`slot`. `timeline` has the timelines of a bone or a `slot`.

The names of the lines go first, and the others follow them. A name with no key changes nothing. The lines change no
pose.

## Tags

`tag <name> from <frame> to <frame> direction <direction>` names frames of a sheet drawn frame by frame, as Aseprite
names them. The direction is `forward`, `reverse` or `pingpong`.

## The animation state

The animation state plays a skeleton as AnimationState of Spine plays one. It has 15 tracks, and several
animations apply at one time. Track 0 goes over the setup pose, and each other track goes over the tracks under it.

A set of an animation on a track mixes it in from the animation that plays, over the mix duration, as setAnimation of
Spine does. A mix duration of 0 changes the animation at once. An empty animation mixes the track out, as
setEmptyAnimation of Spine does. A turn mixes the short way round.

The alpha of a track gives its share over the tracks under it. With alpha 0, the track has no effect on the pose. A
value that the track does not key stays as the tracks under it give it. An additive entry adds the change of its keys
from the setup pose, as MixBlend add of Spine does. With Hold Previous, the animation before an entry applies whole
while the entry mixes in. The alpha of track 0 is always 1.

The speed of a track multiplies the time of each step, as timeScale of Spine does. An attachment, a draw order, a
deform key and an inherit go in steps. Each takes the value of the track or the entry over it, where that has any
weight.

## The answers

| Answer | Reason |
|---|---|
| `REDDO2D_READ` | the file reads whole |
| `REDDO2D_NO_CELL` | the pool has no cell |
| `REDDO2D_TOO_LARGE` | the file passes 64 MiB |
| `REDDO2D_NOT_TEXT` | the file holds a 0 byte |
| `REDDO2D_NO_HEAD` | a statement comes before `skeleton`, a key before `time`, or a shape before its attachment |
| `REDDO2D_UNKNOWN` | a statement, a key, a word or a timeline has no meaning here |
| `REDDO2D_WORD_COUNT` | a statement or a key has too many or too few words |
| `REDDO2D_NUMBER` | a word is not a number, a truth or a color |
| `REDDO2D_RANGE` | a number is past its range, or a time comes before the time before it |
| `REDDO2D_TEXT_LONG` | a line, a name or a chain passes its bound |
| `REDDO2D_TWICE` | a name comes twice in its kind, or an attachment of a `slot` comes twice in a skin. The same holds for the name of a key that names two constraints |
| `REDDO2D_NAME_UNKNOWN` | a chain or a name names nothing, or a bone comes before its parent |
| `REDDO2D_BLOCK` | a block stays open, or `end` comes at the top |
| `REDDO2D_BUDGET` | a result passes its budget |
| `REDDO2D_TABLE_FULL` | the records of a table pass its bound |
| `REDDO2D_MARKUP` | markup does not close, or an end tag names another element |
| `REDDO2D_UNWRITTEN` | a file does not write |
| `REDDO2D_UNREAD` | a file does not read |
| `REDDO2D_WEB_MISSING` | an export of HTML from a program whose build had no WebAssembly |
| `REDDO2D_FRAME_LARGE` | a frame of the skeleton passes 65,535 pixels on a side, or 67,108,864 pixels in all |
| `REDDO2D_NO_IMAGE` | a region draws shapes and has no image, and an export of data makes the image with Pack alone |
