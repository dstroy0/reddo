# Animations from moving images

A GIF, an animated PNG and a file of Aseprite can go straight into a game. The import puts their frames on an image and
writes the atlas that the game plays from:

```bash
reddo import walk.gif
```

That gives `walk.png` with the frames and `walk.atlas` with their places and times. The game takes the atlas:

```text
atlas walk walk.atlas
object player sprite_index walk.walk
```

| File | What the import takes |
|---|---|
| `.gif` | each image, with its time |
| `.apng` | each frame of an animated PNG, with its time. Give a `.png` that moves this end first |
| `.fli`, `.flc` | each frame of a FLIC film |
| `.aseprite`, `.ase` | each frame with its visible layers, the tags, and [the sprite text](../reference/sprite_format.md) too |
| `.sprite`, `.rpx` | the same from a sprite text and from a sprite of [the pixel studio](../pixel/index.md) |

## The animations

- The whole file is an animation with the name of the file.
- Each tag of Aseprite is an animation of its own name. It plays forward, in reverse or there and back, as the tag says.
- A tag with the name of the file or of a tag before it gets a number, as in `walk_2`.
- The first slice with a pivot is the origin of each frame.

An image of a GIF with no time shows for 100 milliseconds, as the browsers show it. A frame of an animated PNG with no
time shows for one millisecond.

## The image

- The import cuts the empty edges off each frame, and the atlas tells where the frame was. Thus the animation does not
  jump.
- Two frames with the same pixels have one place on the image.
- Many large frames can need more images. Those are `walk_2.png`, `walk_3.png` and so on.

## A second import

`walk.import` beside the file has the digests of what the import wrote. A second import writes over those files. Where you
changed the image or the atlas, both stay, and the new ones go beside them as `walk.new.png` and `walk.new.atlas`. The same
goes for a `walk.png` that another program put there.

Other programs also write a sheet with a data file. [Atlases of other programs](../reference/atlas_format.md) and
[Godot files](../reference/godot_format.md#the-animations-for-a-game) have those.

## What an import refuses

- A damaged file, and a GIF with no image in it.
- A file with a side of more than 16384 pixels.
