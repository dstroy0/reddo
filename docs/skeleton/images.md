# Images and Photoshop files

![The node Images of the tree with its files, and a selected file in the Inspector](../images/images_node.png)

## The node Images

The node Images of the tree lists the images of a folder. Browse takes another folder, and Refresh reads the folder again. Limit
scanning keeps a very large folder from a long read. The icon of a file is green where an attachment uses it, and orange
where none does.

- A drag of an image into the viewport makes a `slot` with a region at that place.
- A drag onto a bone makes a `slot` on the bone, and a drag onto a `slot` or a skin placeholder puts the region there.
- A drag onto an attachment gives it that image.
- Set Parent does the same with the next press. The selected files go together.

## The files of the images

The images are PNG, JPEG and WebP files, and an attachment names its image with no end. Where two files have one name, the
PNG goes first, then the `.jpg`, the `.jpeg` and the `.webp`. An animated WebP gives its first frame.

A region or a mesh whose image is not there shows a red picture at the size of the image. With `Missing images` off, that
picture is black. A bake to files, a game and an export refuse such a skeleton.

With Backface culling, the viewport does not draw a region or a triangle of a mesh that shows its back. A scale below 0
turns an image to its back.

## Import PSD

`Import PSD` in the menu Assets makes a skeleton from a PSD or PSB file of Photoshop, as in Spine. The
skeleton goes beside the file, and a PNG file for each layer goes into the folder `images` there. Each layer has a `slot`
and a region at its place, in the order that the layers draw.

The origin is the first guide of each direction, or the middle of the image where the file has no guide. A second import
writes over the images of the first one. An image that you changed stays.

The tags of Spine in the names of the layers and the groups work here too, such as `[slot:name]`, `[skin]`, `[bone]`,
`[folder]`, `[mesh]`, `[merge]`, `[scale:0.5]` and `[ignore]`. A layer that the layer under it clips
goes into the image of that layer. Two layers with one name and no tag are a refusal, as each image needs a name of its
own.

Two smart objects of one source with the same pixels share one image, that of the lower layer. A layer with a `path` tag
of its own keeps its own image, and so does one whose image the open skeleton uses already.

| Tag | What it does |
|---|---|
| `[bone]`, `[bone:name]` | a bone at the layer or the group |
| `[slot]`, `[slot:name]` | a `slot` of that name. The layers of a group share it |
| `[skin]`, `[skin:name]` | the images go into a skin |
| `[folder]`, `[folder:name]` | the images go into a folder of that name |
| `[path:name]` | the name of the image file |
| `[name:pattern]` | gives the names of the group a pattern, as `hero-*` |
| `[mesh]`, `[mesh:name]` | a mesh in place of a region, or a linked mesh of that mesh |
| `[merge]` | the group becomes one image |
| `[overlay]` | the layer goes into each image under it |
| `[scale:number]`, `[rotate:number]`, `[pad:number]` | changes the image, and the attachment turns the change back |
| `[trim]`, `[trim:canvas]`, `[trim:mask]` | cuts the image to its pixels, not at all, or to its mask |
| `[origin]` | the middle of the layer is the origin of the skeleton |
| `[bones]`, `[slots]` | give each layer of a group a bone or a `slot` |
| `[!bone]`, `[!slot]`, `[!bones]`, `[!slots]`, `[!name]`, `[!path]` | keep what a group gives off a layer |
| `[ignore]` | leaves the layer or the group out |

The command opens the pane Import PSD, with the file, the scale, the padding, `Trim whitespace` and `Ignore hidden
layers`. The scale and the padding take math, as each number field does. Import makes the skeleton, and it opens in a
window of its own.

## Into the open skeleton

With `New project` off, the import goes into the open skeleton, as one step of undo. That skeleton gets each bone,
`slot`, skin and attachment that it does not have, by their names. Its bones and its animations stay. An attachment that
it has stays too, and `Replace attachments` puts the new one in its place. A mesh with deform keys or a linked mesh stays.

The images go into the folder that the skeleton names. `Delete previous PNG files` deletes each image of the last import
that this one does not write, but not an image that you changed. A folder that this leaves empty goes too.

An import puts the statement `psd` into the skeleton, with the path of the file and the settings ([the skeleton format](../reference/skeleton_format.md)).
The Inspector of the node Images then has a line for each PSD file. Its button `Sync` imports the file again with those
settings, after a change in the image editor. A press on the path opens the pane Import PSD with the file and its
settings. The path of a file that is not there is orange. In the tree, each image that the last import wrote has an icon
of layers.

## The command line

The file needs 8 bits for each channel, in RGB or in gray. From another program, `import-psd <psd>` takes
`--scale <number>`, `--pad <pixels>`, `--no-trim`, and `--hidden` for the layers that do not show. `--delete`, `--into` and
`--replace` are the three checks above. An image has a padding of 1 pixel where no option gives another.
