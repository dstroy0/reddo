# Skins and attachments of a skeleton

This page has the statement `skin` of [a `.skeleton` file](skeleton_format.md), with each kind of attachment.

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
stops. A clip with no `end` stops after the last `slot`, and so does a clip that names its own `slot`, as in Spine 4.3.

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

A game plays a skeleton live where each region draws strokes or an image, and each mesh moves an image. A
stroke is a `line`, `quad` or `cubic` with a `stroke`, a `dot`, or a `circle` with no `stroke`. The other attachments are
a `boundingbox`, a `point`, a `path` or a `clipping`.

Each `slot` can have a `dark` color. The `slot` of an image can have each `blend`. Its image then mixes with all that the
game draws behind it, as in the runtimes of Spine. The `slot` of a stroke must blend `normal`, as the ends of two strokes
overlap.

A clip cuts each picture from its `slot` to its `end`, and a clip inside it cuts nothing, as in Spine. Its weights and its
`deform` keys move it in each frame. The edge of the cut goes by whole pixels, as in the runtimes of Spine. The shadow of
a picture takes the same cut. A clip whose polygon crosses itself cuts with its hull. A skeleton with a clip and strokes
plays its baked frames.

An image that plays live is a PNG file, and each image of a sequence plays live too. The game draws it in one of two ways:

- As a picture: two triangles of a region, or the triangles of its mesh, in each frame. The runtimes of Spine do the same.
  The draw mixes the pixels of the image as the bake does.
- As strokes: each run of pixels of one color is a stroke. Thus the image keeps the look of its pixels.

In a skeleton with no stroke, each image is a picture. In a skeleton with strokes, an image with no side past 64 pixels
is strokes where its pixels stay square. Each larger image is a picture, and so is an image with wide pixels or two
scales. An image whose `slot` does not blend `normal` is a picture too.

A mesh bends an image by the weights of its vertices. A linked mesh, a mesh with a sequence and a mesh that a key deforms
play live too. The ragdoll takes the image of a region as one circle in its middle.

An image has 4096 pixels a side at most. The pictures of one skeleton have 16 million pixels at most. A skeleton past that
plays its baked frames. So does a skeleton with a group of an SVG file or with a shape that is no stroke. A picture that
has a normal map or a mask does the same to its skeleton.

A dialog, a face, a picture of the screen and a light take their pixels from a page. Thus a skeleton of images that one
of them shows plays its baked frames in the whole game.

The mask of a live sprite is its `boundingbox`. With none, it is the box of the pixels of the first frame of its animation,
as a baked sprite has it. A live skeleton whose box is too large for a baked frame takes the box of the corners of its images.

A `dot` or a `circle` must keep its shape in a live skeleton. Thus its bone, and each bone above it, has no shear. Its scale
across is equal to its scale down, in the setup pose and in each key. A coin that turns by its `scaleX` alone does not play live,
and its baked frames show the ellipse.

The bake keeps the joints of each frame and paints no pixels. Each frame of the game
draws each stroke as a line with round ends. The joints of the line are between two frames and between two steps of the game.

An `ik` of 1 or 2 bones of a skeleton that plays live is also a reach of its ragdoll. The first bone and the end of
the last bone must have points. The second bone of 2 must have a point of its own at its origin. The reach keeps the `softness` and `bendPositive` of the `ik`. Its target bone is the name that a
game gives to `skeleton_bone_state_set`.

A `physics` constraint with a `rotate` above 0 makes its bone loose in the ragdoll, as a scarf or a braid is. The strength of the
body does not hold a loose bone. The body swings it, and it gives no push back to the body. A chain of short loose bones
makes a curve, as each joint between two of them bends 0.6 radians at most.

Hair is a chain of loose bones that moves a part of a mesh. The mesh joins it to the head, and thus it does not swing as
a scarf does. The first bone of the chain keeps its place on the head, and it bends 0.6 radians at most from its place in
the setup pose. Hair keeps its length also where the head moves fast. The bones of hair start 4 units or more from the
origin of the head.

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
