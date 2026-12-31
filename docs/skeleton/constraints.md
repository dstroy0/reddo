# Constraints

A constraint moves bones by a rule. The rule runs after the keys, in each frame, and thus a few keys give a lot of motion.

| Kind | What it does | Use it for |
|---|---|---|
| IK | points one or two bones at a target | a foot that stays on the ground, a hand on a wheel |
| Transform | gives bones the motion of another bone | a gear, a shadow, two eyes |
| Path | puts bones along a curve | a tail, a chain, a train |
| Physics | gives a bone a spring | hair, cloth, an antenna |
| Slider | applies an animation by a value | a face that turns, a dial |

![The springs of the flag, with the properties of one of them](../images/skeleton_constraint.png)

## New constraints

New IK Constraint, New Transform Constraint, New Path Constraint and New Physics Constraint stand in the Inspector for
the selected bones in setup mode. The next press on a bone, in the tree or in the viewport,
is the target. A path constraint takes a `slot` or a path, and a physics constraint has no target. An ik takes one bone,
or a bone and its child. Each selected bone gets a physics constraint of its own.

A press in empty space makes a new bone there as the target. For an ik, a press on a constrained bone makes the target
at the tip of that bone. The new bone and the constraint undo as one step. A target is not
under a constrained bone of an ik or of a transform constraint.

## The order

The tree shows the constraints in the order in which they apply, and a new one applies last. In setup mode a drag moves
a constraint up or down in the list, and the row Constraints has Reset. Reset puts a constraint after those that move
its target or a bone over its bones. Both write the keys `order`.

## The properties

A constraint shows its properties in the Inspector, in the words of Spine. A press on
the name of a bone or of the target selects it. A mix and each other share shows from 0 to 100, and the statement holds
it from 0 to 1. An ik of two bones has Positive and Softness, and an ik of one bone has Compress.

Scale Y of an ik and of a physics constraint has the words None, Uniform and Volume. With Uniform a bone that stretches
keeps its shape, and with Volume it keeps its area.

The pencil next to a name chooses another bone or target with the next press. The pencil of the bones of a transform or of
a path constraint takes each press. The order of the presses is the order along the path. A second press on a
bone takes it out. The button next to Child takes the second bone of an ik out. Space and Escape end the mode.

In setup mode a change writes the statement of the constraint, and a value at its default has no key there. In animate
mode a value with a timeline takes a change that no key holds. Its key button, `K` and Auto Key key each value of the
timeline. The wheel moves the rows where the Inspector has no room for them.

## The properties of an IK constraint

| Property | What it does |
|---|---|
| Parent, Child, Target | the bones that turn, and the bone that they point at |
| Positive | the side that the joint of two bones bends to |
| Compress | one bone gets shorter where the target is nearer than its tip |
| Stretch | the bones get longer where the target is too far |
| Scale Y | what a longer bone does across its length |
| Softness | the distance before the full reach where two bones start to slow. A knee then does not snap straight |
| Mix | 0 leaves the keys, and 100 gives the whole rule |

## The properties of a path constraint

| Property | What it does |
|---|---|
| Bones, Target | the bones, and the `slot` that shows the path |
| Position | where the first bone is on the path |
| Spacing | the way from a bone to the next one |
| Rotate Offset | a turn that adds to each bone |
| Rotate Mix, Translate X Mix, Y | how much each part of the rule counts |

| Mode | Words |
|---|---|
| Spacing | Length takes the length of each bone. Fixed takes units, and Percent takes a part of the path. Proportional shares the path by the lengths of the bones |
| Position | Fixed takes units, and Percent takes a part of the path |
| Rotate | Tangent turns each bone along the path. Chain points it at the next bone, and Chain Scale also stretches it |

## Transform constraints

A transform constraint has the grid of Spine 4.3. Each line is a property. Its Min and Max on the
target are at the left, and those on the bones are at the right. A drag from a node of one side to a node of the other
side puts a wire there. The same drag takes that wire away. A wire maps the range of its property on the target to the
range of its property on the bones.

A click on a node puts a wire straight across. The wire under the pointer shows its scale in setup mode, and a press on
the wire opens its field. At 100 percent both ranges are as wide. A new scale moves the Max of the target. Where that
property has more than one wire, it moves the Max on the bones.

Local Source reads the target in its own space, and Local Target moves the bones in theirs. Additive adds to the pose of
the bones. Clamp keeps each property inside its range.

With Clamp on, the viewport shows the ranges of the selected constraint. The range of x or of y is a line through the
bone, and both together are a box. The range of a turn is an arc round the origin of the bone. A slider with a bone and
with no Loop shows the range of its bone in the same way.

Under the grid stand the offsets and the mixes. Translate X Offset, Scale X Offset, Shear Y Offset and the others add to what
the target gives. Translate X Mix, Scale X Mix, Shear Y Mix and the others say how much of each property counts. An Y
beside such a row is the same for the other axis.

Match of a transform constraint sets the offsets, so that they hold the first bone at its place on show. Link sliders
moves each mix with one of them. A path constraint has the words of its modes under its spacing, its position and its
rotate mix.

## Physics constraints

| Property | What it does |
|---|---|
| Translate X, Y | the spring follows the place of the bone |
| Rotation, Shear X | it follows the turn of the bone |
| Scale X | it follows the stretch of the bone |
| Limit | the most that one move of the bone counts |
| FPS | the steps of the spring in a second. More steps are more exact, and cost more |
| Inertia | how much of each move the spring takes |
| Strength | how firmly the bone comes back to its pose |
| Damping | how much of its speed the spring keeps. At 100 it never stops, and a low number stops it soon |
| Mass | a heavy bone swings slowly |
| Wind, Gravity | a push across, and a pull down. A number below 0 goes the other way |
| Mix | 0 leaves the keys, and 100 gives the whole spring |

At least one of the first rows must be above 0, or the constraint moves nothing. For a hair or a cloth, start with Rotation 100,
Strength 60 and Damping 85. Give the bones near the end less Strength.

With Global on, the physics constraints with that value share one row of keys, as in Spine. The record Global physics
has those rows and the row of Reset All. It shows with a selected physics constraint, and not with its bone alone. A
key or a change of the value at one constraint goes to each.

Reset brings the selected physics constraints to rest in the viewport and in the Preview. Reset All does so for each
physics constraint. The key button of each of the two puts a `reset` key.

Simulate and Deterministic say how the viewport shows the physics, and the text does not hold them.

- With Simulate, the physics goes on in time, in setup mode too. It follows a play, a drag and a new frame.
- With Deterministic, animate mode shows the physics of a play from the frame 0 to the frame on show. Thus a frame
  has one pose. A long animation takes more time for each frame.
- With no Simulate, animate mode does the same, and setup mode shows no physics.

The ghosts show no physics. The label Limit shines while the limit holds a move.

## Slider constraints

A slider constraint applies an animation to the pose, as in Spine 4.3. New Slider stands in the Inspector for an
animation, and puts a slider of it after the last constraint. The slider shows its animation, Loop, Additive, its bone
and Mix.

- With no bone it shows Frame, the frame of the animation that it applies.
- With a bone it shows Local, the property of the bone, From and To. From has the two ends of the range of the property,
  and To has the first and the last frame that they give. A new end of a range keeps the other three. A slider that
  takes a bone loses the keys of its frame, in the same step of undo.
- The pencil of Animation takes another animation from the tree. The pencil of Bone takes a bone, and the button next to
  it takes the bone out.
- Frame and Mix have a key button in animate mode.
- Clean Up keeps the first keys of the animation of a slider, as it does with `Layered`.

A bone that a slider reads has a crosshair in the tree, as a target has.

## The position of a path constraint

A selected path has a handle for each path constraint whose target it is. The handle is at the position of the
constraint, in the color of its first bone. A drag of the handle changes the position. Past the ends of an open path the position
goes on along the dashed lines. With Ctrl a press passes the handle, and takes a knot under it. In animate mode the new
position is a change, which Auto Key or K keys.

## Copy of the settings

Ctrl with a press on a constraint in the tree puts it into the selection or out of it. Ctrl+C copies the settings of
the constraint that shows its properties, and Ctrl+V gives them to each selected one of the same kind. Each one keeps
its bones, its target and its order. In animate mode the pasted values are changes, which Auto Key or K keys.

## Constraints in the viewport and the tree

A bone that a constraint moves is hollow in the viewport, and each other bone with a length has a fill in its color. In
the tree, a bone has a link for each constraint that moves it, and a target has a crosshair. A press on one of these
annotations selects its constraint. While the pointer is on one, each annotation of the same constraint is lit.

Each constraint has the icon of its kind in the tree, and that of a path constraint has the color of its first bone. A
constraint that moves nothing is dim, with a slash over its icon. The skins on show do not have such a constraint, or
each of its mixes is 0 in the setup pose.

## Key Constrained

Key Constrained of the menu Skeleton keys the selected bones as their constraints leave them, as in Spine 4.3. Thus it
turns the motion of an ik or of a physics constraint into keys. A tool whose values no constraint changed takes no key.
The command has no hotkey at the start.
