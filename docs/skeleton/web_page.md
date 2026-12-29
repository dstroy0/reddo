# The page of an HTML export

The page is one file, and it opens from a disk or from a web server. It has the web player of reddo in it. That
player is the engine of reddo2d as WebAssembly. Thus the page draws the skeleton as the editor does, with its meshes, its
constraints and its physics.

![The exported page of a flag in a browser, with its bar and the skin blue](../images/web_page.png)

## Make a page

1. Open the skeleton. Pick the animation and the skin that the page starts with.
2. Press Ctrl+E, and pick `HTML`.
3. Pick the folder, and a color for Background, or Transparent.
4. Press Export. The page has the name of the skeleton, such as `flag.html`.
5. Open the page in a browser. It needs no server.

The command line makes the same page: `reddo export flag.skeleton web/ html`. No skin is current there, and the page
starts with the first skin of its list. `examples/tutorial/flag.skeleton` has its cloth in the skins `red` and `blue`, and
thus its page shows the pole alone until you pick one of them.

## What the page does


- The page starts with the current animation and the current skins. The pinned skins stay on.
- It lists each animation and each skin with `Export` on.
- Its bar has Play and Pause, the timeline, the speed, the animations, the skins and the full screen. The space bar
  plays and pauses too. A list of skins with one skin does not show.
- A press on the timeline pauses, and shows the frame at that place.
- The skeleton fills the page. Another animation or another skin takes a frame of its own.
- Where the system asks for less motion, the page starts paused.
- It plays the sound of each event key, at the volume and the balance of the key, and has a button that mutes them. A
  browser lets no page sound before the first press or key. The page has the sounds that an animation with `Export` on
  plays, and a sound that is on no disk refuses the export.
- Background gives the page a color. With Transparent on, the page shows a checkerboard.
- A slow device draws fewer pixels while the animation plays, and a pause draws each pixel.

## Put it into a web site

Copy the page to the site, and show it in a frame of another page:

```html
<iframe src="flag.html" width="640" height="400" allow="fullscreen; autoplay" title="The flag"></iframe>
```

The button of the full screen shows only where the frame has `fullscreen`. A site whose rules stop scripts in the text of a
page stops this page too.

## What the page holds

The page has the text of the skeleton with its comments, and each image that an attachment shows. A person with the
page can take them out of it. The browser needs WebGL, and WebAssembly with its SIMD.

The build of reddo makes the player with clang and `wasm-ld`. A build with no WebAssembly in its compiler refuses the
export.
