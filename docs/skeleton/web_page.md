# The page of an HTML export

The page is one file, and it opens from a disk or from a web server. It has the web player of reddo in it. That
player is the engine of reddo2d as WebAssembly. Thus the page draws the skeleton as the editor does, with its meshes, its
constraints and its physics.

- The page starts with the current animation and the current skins. The pinned skins stay on.
- It lists each animation and each skin with `Export` on.
- Its bar has Play and Pause, the timeline, the speed, the animations, the skins and the full screen. The space bar
  plays and pauses too.
- It plays the sound of each event key, at the volume and the balance of the key, and has a button that mutes them. A
  browser lets no page sound before the first press or key. The page has the sounds that an animation with `Export` on
  plays, and a sound that is on no disk refuses the export.
- Background gives the page a color. With Transparent on, the page shows a checkerboard.
- A slow device draws fewer pixels while the animation plays, and a pause draws each pixel.

The page has the text of the skeleton with its comments, and each image that an attachment shows. A person with the
page can take them out of it. The browser needs WebGL, and WebAssembly with its SIMD.

The build of reddo makes the player with clang and `wasm-ld`. A build with no WebAssembly in its compiler refuses the
export.
