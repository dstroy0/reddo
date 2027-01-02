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

The words of the file come from its ruleset, `includes/reddo/reddo2d/rulesets/skeleton.rrs`. A line of the ruleset gives
a word of the file, its key in the program, its type and its default. The program works with the keys, and a change of a
word needs no change of the program. This line says that `rotate` in a file turns a bone:

```text
timeline rotate rotate curves 1
row value 0 number
```

The first `rotate` is the word of the file, and the second is the key.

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
| bytes of a file | 4 GiB less 64 KiB, and 64 MiB in a browser |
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
| `side`, `front` | how far the bone is from its parent to the side of the body and to its front, for [the turn of a motion](../skeleton/motions.md#one-motion-from-each-side) alone | 0 |
| `bar` | `true` for a bone that goes to the side of the body, as the line of the shoulders, for that turn alone | `false` |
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

A `skin` has the attachments that the skeleton shows. [Skins and attachments of a skeleton](skeleton_attachments.md) has each
kind with its keys.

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

An `animation` has a `time` for each of its keys. [Animations of a skeleton](skeleton_animations.md) has each kind of key and
its curves.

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
| `REDDO2D_TOO_LARGE` | the file passes the bytes of a file |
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
