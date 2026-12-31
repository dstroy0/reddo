# Projects and files

`New Project` in the menu File, or Ctrl+N, makes a skeleton with a root bone at the path of the picker.
Its frames a second are those of the setting Default timeline FPS, 1 to 60. `Open Project`, or Ctrl+O, opens a skeleton
or a game. Each project opens in a window of its own, and a file outside the tree opens with its folder as the top.

`Recent` lists the last ten projects that opened, the newest first. A press on one opens it.

`Save As`, or Ctrl+Shift+S, writes the text with its changes to another file. That file opens, and the window of the old
one closes. The old file stays as its last save left it.

`Package Project` writes the skeleton into a ZIP file, with its unsaved changes, its images and its sounds.
The files are those that the nodes Images and Audio show. The view stays as it is.

The top of the ZIP file is the folder that holds all of them. Thus `images ../art` finds its images in the unpacked
files too. Images or sounds at a path from the root of a drive are a refusal, as the unpacked skeleton cannot find them.

From another program, `new-project <file>` and the others of these commands take the path. They do not write over a
file.

## Unsaved changes

A close of the window with unsaved changes asks first, with the words of Spine. They begin with
`Your project has unsaved changes.`
`Continue without saving` closes the window, `Save and continue` saves the file first, and `Cancel` or Escape leaves the
window open.
