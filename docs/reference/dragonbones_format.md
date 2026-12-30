# DragonBones files

reddo takes the skeletons and the texture atlases of [DragonBones](https://github.com/DragonBones). A skeleton becomes a
skeleton of reddo with its animations and its images. Each file also becomes a text, and that text becomes the same file
again, bit for bit.

```text
reddo import hero_ske.json
reddo hero.skeleton
reddo export hero.armature out dragonbones
```

The first line gives you two things: a skeleton of reddo with its images, and a text of the file itself. Open the
skeleton in the editor, or use it in a game. The third line writes the file of DragonBones from its text.

| File of DragonBones | What the import writes |
|---|---|
| a skeleton, `<name>_ske.json` | `<name>.skeleton`, `<name>.armature` |
| its texture atlas, `<name>_tex.json` | `<name>.atlas`, and each image in the folder `images` |
| a texture atlas alone | `<name>.textureatlas` |

A file with more than one armature gives a skeleton with the name of each. The import reads the atlas beside the
skeleton. The files of the versions 5.0, 5.5 and 5.6 go in and out.

## The skeleton of reddo

| DragonBones | reddo |
|---|---|
| a bone, with its inherit | a bone |
| a slot with its color and its blend mode | a `slot`. An offset of the color becomes its dark color |
| an image | a region. An image with a skew becomes a mesh of four vertices |
| a mesh with its weights, and a mesh that shares another one | a mesh, and a linked mesh |
| a box, an ellipse or a polygon | a bounding box |
| an IK | an `ik` |
| the frames of an animation, with their curves | keys with the same curves |
| an ease in and out, or a curve of more than one part | keys with a key between them |
| the events, the sounds and the actions of a frame | events. A sound is `soundEvent`, and the start of an animation is `playEvent` |

Two bones can look different in the editor of the two programs:

- A bone that takes no scale from its parent gets the turn that shows the same picture. Where the frames of its turn
  cannot give that, it has more keys than in DragonBones.
- The first bone of an IK of two bones can get a helper bone above it, with the end `-ik-parent`. The IK of Spine moves
  only bones that take the scale of their parent.

These things have no match, and the import gives a note for each:

- An armature inside an armature becomes a point at its place.
- A surface becomes a bone, and it bends no mesh. An animation that blends others stays out.
- A blend mode other than normal, add, multiply and screen becomes the normal one.

The 114 public armatures of DragonBones with no surface have the same pose in reddo. Each vertex of each animation is
within a tenth of a unit of the runtime of DragonBones.

## The text of a skeleton

```text
format dragonbones variant 8
skeleton frameRate 24 name hero version "5.5" compatibleVersion "5.5" :
  armature type Armature frameRate 24 name hero :
    bone name root
    bone length 40 name arm parent root transform.x 12 transform.y -30
    slot name arm parent arm
    skin name default :
      placeholder name arm :
        display name arm_image transform.x 20
      end
    end
    animation duration 24 playTimes 0 name wave :
      bonetimeline name arm :
        rotate duration 12 tweenEasing 0
        rotate duration 12 tweenEasing 0 rotate 30
        rotate duration 0
      end
    end
  end
end
```

`format` is the first statement. `variant 8` is a file with no blanks and no line ends, as DragonBones writes it.

DragonBones gives the members of a thing no fixed order. Thus the text has them in the order of the file. A key that you
add goes to the file at its place in the line.

| Statement | Thing of DragonBones |
|---|---|
| `armature` | an armature |
| `bone`, `slot`, `ik`, `path` | a bone, a slot and the two constraints |
| `skin`, `placeholder`, `display` | a skin, a slot of it, and an image, a mesh, a box or an armature in that slot |
| `animation` | an animation |
| `bonetimeline` with `translate`, `rotate`, `scale` | the frames of a bone |
| `slottimeline` with `attachment`, `rgba` | the frames of the image and of the color of a slot |
| `pose`, `state` | the frames of a bone and of a slot in a file of 5.0 |
| `deform` with `vertices` | the frames of the vertices of a mesh |
| `draworder` with `offsets` | the frames of the order of the slots |
| `frame`, `event`, `action` | the events of an animation |
| `timeline` with `key` | a timeline of 5.6 |

The members of a transform and of a color are keys of their thing: `transform.x`, `transform.skY`, `color.aM`. An empty
one is `transform {}`.

A thing can have more keys after a body. They go into a `set`:

```text
skin :
  placeholder name arm :
    display name arm_image
  end
  set name default
end
```

## The text of a texture atlas

```text
format dragonbones variant 8
atlas width 256 height 128 name hero imagePath hero_tex.png :
  region width 40 height 12 y 1 name arm_image x 1
end
```

`region` is one image of the atlas, with its place in the picture. `frameX`, `frameY`, `frameWidth` and `frameHeight` are
the box of the image before its empty border went away.

The rules for the words, for lists and for a member that the ruleset does not have are those of
[the other engine files](engine_format.md#values).
