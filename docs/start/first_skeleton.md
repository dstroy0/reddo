# Your first skeleton

This page makes a robot with two animations. The robot draws with shapes, and thus you need no image files. The whole
skeleton is `examples/tutorial/robot.skeleton`.

A `.skeleton` file is a text. You can write it by hand, and you can make it in the window. Both change the same file. This
page writes the first pose by hand, as the shapes have no tool in the window. It then makes an animation in the window.

## The bones and the shapes

Write this text into `robot.skeleton`:

```text
skeleton robot
x -32
y -64
size 64 72
fps 30
bone body y -24
bone body.head y -18
bone body.arm x 10 y -10 rotation 70 length 14
slot body.shape attachment box
slot body.arm.shape attachment bar
slot body.head.shape attachment ball
skin default
attachment body.shape.box region
rect -10 -14 20 28 color 4a7dffff
end
attachment body.arm.shape.bar region
rect 0 -3 16 6 color 2f56c4ff
end
attachment body.head.shape.ball region
circle 0 -6 9 color ffd35aff
end
end
```

- `x`, `y` and `size` give the frame round the skeleton, in pixels. The y axis goes down.
- `bone body.arm` is a bone under `body`. The dots of the name are the hierarchy.
- `slot body.shape` is a place on the bone `body` that shows one attachment.
- The skin `default` holds the attachments. Each `region` here has a shape and its color.

[The skeleton format](../reference/skeleton_format.md) gives each statement.

## Open it

```sh
reddo robot.skeleton
```

The robot stands in the viewport, in setup mode. The Hierarchy shows its bones and its slots.

1. Press the arm in the viewport. The bone becomes the selection, and the Inspector shows it.
2. Press `C` for the tool Rotate, and drag. The arm turns.
3. Press Ctrl+Z. The arm goes back.

## Make an animation

1. Select Animations in the Hierarchy, and press New Animation in the Inspector.
2. Press `F2` and give the name `wave`. The editor is now in animate mode, with the Dopesheet at the foot.
3. Press Auto Key in the toolbar. Each change now makes a key.
4. Select the arm. At frame 0, press the key button of Rotate. The arm has its first key.
5. Press the ruler of the Dopesheet at frame 8. Turn the arm up with Rotate, or type `-50` into the field under Rotate.
6. Press the ruler at frame 30, and turn the arm back to 70.
7. Press `D` to play. Press `D` again to stop.
8. Press Ctrl+S to save.

![The robot at frame 8, with the three keys in the Dopesheet](../images/tutorial_robot.png)

The text now has the animation:

```text
animation wave
time 0
body.arm.rotate(deg 0)
time 0.2667
body.arm.rotate(deg -120)
time 1
body.arm.rotate(deg 0)
end
```

## Make it better

- Open the tab Graph. Select the keys and press Bezier, and the arm then starts and stops softly. [The
  Graph](../skeleton/graph.md) gives the curves.
- Open Preview in the menu Window. It plays more than one animation at a time. [The Preview](../skeleton/preview.md) gives
  its tracks.
- Export a GIF with Ctrl+E. [Export](../skeleton/export.md) gives each format.

## Use your own art

The statement `images` names a folder of PNG and JPEG files, or one SVG file:

```text
images art
```

The node Images of the Hierarchy then lists the files. A drag of a file into the viewport makes a `slot` and a region for
it. [Images and Photoshop files](../skeleton/images.md) gives more, and [the import from Spine](../skeleton/spine_import.md)
takes a skeleton that you have.

## Next

Put the robot into [your first game](first_game.md).
