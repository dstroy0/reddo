# DragonBones files

reddo takes the skeletons and the texture atlases of [DragonBones](https://github.com/DragonBones). Each file becomes a
text, and that text becomes the same file again, bit for bit.

```text
reddo import hero_ske.json
reddo export hero.armature out dragonbones
```

| File | Text |
|---|---|
| a skeleton, `<name>_ske.json` | `<name>.armature` |
| a texture atlas, `<name>_tex.json` | `<name>.textureatlas` |

The files of the versions 5.0, 5.5 and 5.6 go in and out.

## A skeleton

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

## A texture atlas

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
