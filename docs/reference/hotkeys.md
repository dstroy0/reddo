# Hotkeys and commands

Each command of reddo is here, with the keys that it has at the start. [Preferences](../window/preferences.md) gives a
command other keys. The last column has the name of the command for [another program](../window/door.md), and its
arguments.

A command of the menu Skeleton works on a skeleton. In animate mode, the keys of the playback go before the others.

## File

| Command | Keys | Name |
|---|---|---|
| New Project | `Ctrl+N` | `new-project [skeleton]` |
| Open Project | `Ctrl+O` | `open-project [skeleton or game]` |
| Save | `Ctrl+S` | `save` |
| Save As | `Ctrl+Shift+S` | `save-as [file]` |
| Package Project |  | `package-project [zip]` |
| Backups |  | `reddo-backups` |
| Export | `Ctrl+E` | `reddo-export` |
| Repeat last export | `Ctrl+Shift+E` | `reddo-export-again` |
| Texture Packer |  | `reddo-texture-packer` |
| Texture Unpacker |  | `reddo-texture-unpacker` |

## Edit

| Command | Keys | Name |
|---|---|---|
| Undo | `Ctrl+Z` | `undo` |
| Redo | `Ctrl+Y` or `Ctrl+Shift+Z` | `redo` |
| Select All | `Ctrl+A` | `select-all` |
| Deselect All | `Shift+D` | `deselect-all` |
| Select Children | `Shift+C` | `select-children` |
| Invert Selection | `Ctrl+I` | `invert-selection` |
| Cut | `Ctrl+X` | `cut` |
| Copy | `Ctrl+C` or `Ctrl+Insert` | `copy` |
| Paste | `Ctrl+V` or `Shift+Insert` | `paste` |
| Paste Special > Paste as Child (Keep World Transform) |  | `paste-as-child-world` |
| Paste Special > Paste as Child (Keep Local Transform) | `Ctrl+Shift+V` | `paste-as-child-local` |
| Rename | `F2` | `rename` |
| Duplicate | `Ctrl+D` | `duplicate` |
| Delete | `Delete` | `delete` |
| Frame Selected | `F` | `frame-selected` |
| Lock View to Selected | `Shift+F` | `lock-view-to-selected` |
| Grid and Snap > Grid and Snap Settings |  | `grid-and-snap-settings` |
| Grid and Snap > Toggle snapping | `\` | `toggle-snapping` |
| Grid and Snap > Push To Grid | `Ctrl+\` | `push-to-grid` |
| Grid and Snap > Align to Grid | `Ctrl+Shift+\` | `align-to-grid` |
| Grid and Snap > Increase Grid Size | `Ctrl+]` | `increase-grid-size` |
| Grid and Snap > Decrease Grid Size | `Ctrl+[` | `decrease-grid-size` |
| Grid and Snap > Move Grid to Handle Position | `Ctrl+;` | `move-grid-to-handle-position` |
| Grid and Snap > Move Grid to Active Object Position | `Ctrl+'` | `move-grid-to-active-object-position` |
| Grid and Snap > Align Grid to Handle Rotation | `Ctrl+Shift+;` | `align-grid-to-handle-rotation` |
| Grid and Snap > Align Grid To Active Object Rotation | `Ctrl+Shift+'` | `align-grid-to-active-object-rotation` |
| Grid and Snap > Reset to World | `Ctrl+/` | `reset-grid-to-world` |
| Grid and Snap > Apply Last Custom Values | `Ctrl+Shift+/` | `apply-last-custom-grid` |
| Play | `Ctrl+P` | `reddo-play` |
| Pause | `Ctrl+Shift+P` | `reddo-pause` |
| Step | `Ctrl+Alt+P` | `reddo-step` |
| Preferences | `Ctrl+,` | `reddo-preferences` |

## Assets

| Command | Keys | Name |
|---|---|---|
| Import Spine Skeleton | `Ctrl+Alt+I` | `import-spine [json or skel]...` |
| Import PSD |  | `import-psd [psd]...` |

## GameObject

| Command | Keys | Name |
|---|---|---|
| Create Empty | `Ctrl+Shift+N` | `create-empty` |
| Create Empty Child | `Alt+Shift+N` | `create-empty-child` |
| Create Empty Parent | `Ctrl+Shift+G` | `create-empty-parent` |
| Light > Freeform Light 2D |  | `freeform-light-2d` |
| Light > Sprite Light 2D |  | `sprite-light-2d` |
| Light > Spot Light 2D |  | `spot-light-2d` |
| Light > Global Light 2D |  | `global-light-2d` |
| Center On Children |  | `center-on-children` |
| Make Parent |  | `make-parent` |
| Clear Parent |  | `clear-parent` |
| Set as Default Parent |  | `set-as-default-parent` |
| Clear Default Parent |  | `clear-default-parent` |
| Set as first sibling | `Ctrl+=` | `set-as-first-sibling` |
| Set as last sibling | `Ctrl+-` | `set-as-last-sibling` |
| Move To View | `Ctrl+Alt+F` | `move-to-view` |
| Align With View | `Ctrl+Shift+F` | `align-with-view` |
| Align View to Selected |  | `align-view-to-selected` |
| Toggle Active State | `Alt+Shift+A` | `toggle-active-state` |

## Component

| Command | Keys | Name |
|---|---|---|
| Rendering > Light 2D |  | `light-2d` |
| Rendering > Shadow Caster 2D |  | `shadow-caster-2d` |
| Rendering > Composite Shadow Caster 2D |  | `composite-shadow-caster-2d` |

## Window

| Command | Keys | Name |
|---|---|---|
| Setup |  | `reddo-setup` |
| Animate |  | `reddo-animate` |
| Dopesheet |  | `reddo-dopesheet` |
| Graph |  | `reddo-graph` |
| Preview |  | `reddo-preview` |
| Weights |  | `reddo-weights` |
| Mesh Tools |  | `reddo-mesh-tools` |
| Animations |  | `reddo-animations` |
| Skins |  | `reddo-skins` |
| Playback |  | `reddo-playback` |
| Color |  | `reddo-slot-color` |
| Ghosting |  | `reddo-ghosting` |
| Metrics |  | `reddo-metrics` |
| Outline |  | `reddo-outline` |
| Timeline |  | `reddo-timeline` |
| Audio |  | `reddo-audio` |
| Problems | `Alt+B` | `reddo-problems` |
| Light Batching |  | `reddo-batching` |
| 2D Profiler |  | `reddo-profiler` |
| Scene | `Ctrl+1` | `reddo-scene` |
| Game | `Ctrl+2` | `reddo-game` |
| Project | `Ctrl+5` | `reddo-project` |
| Console | `Ctrl+Shift+C` | `reddo-console` |
| Pointer |  | `reddo-pointer <x y or to tool or item <command> [--speed <pixels>] or press or release or click [left or middle or right] or drag x y [x y ...] or wheel up or down [notches] or off>` |
| Input |  | `reddo-input <line>...` |

## Help

| Command | Keys | Name |
|---|---|---|
| Keyboard Shortcuts |  | `reddo-keys` |
| Report Issue |  | `report-issue` |
| Show Release Notes |  | `show-release-notes` |
| About |  | `about` |

## Scene

| Command | Keys | Name |
|---|---|---|
| Isolate Selected GameObjects | `Shift+H` | `isolate` |

## Skeleton

| Command | Keys | Name |
|---|---|---|
| Rotate | `C` | `rotate-tool` |
| Translate | `V` | `translate-tool` |
| Scale | `X` | `scale-tool` |
| Shear | `Z` | `shear-tool` |
| Pose | `B` | `pose-tool` |
| Create | `N` | `create-tool` |
| Weights | `G` | `weights-tool` |
| Local Axes |  | `local-axes` |
| Parent Axes |  | `parent-axes` |
| World Axes |  | `world-axes` |
| Constrained Axes |  | `constrained-axes` |
| Set Parent | `P` | `set-parent` |
| Key Edited | `K` | `key-edited` |
| Key Shown | `Ctrl+Shift+L` | `key-shown` |
| Key Shown Hold |  | `key-shown-hold` |
| Key active transform tool | `L` | `key-tool` |
| Key all transforms for selection | `Ctrl+L` | `key-transforms` |
| Key Constrained |  | `key-constrained` |
| Scale X Flip |  | `scale-x-flip` |
| Scale Y Flip |  | `scale-y-flip` |
| Attachment Hover |  | `attachment-hover` |
| Bone Order Up |  | `bone-order-up` |
| Bone Order Down |  | `bone-order-down` |
| Draw Order Top |  | `draw-order-top` |
| Draw Order Bottom |  | `draw-order-bottom` |
| Region - Mesh |  | `region-mesh` |
| Sequence |  | `sequence` |
| Image Path |  | `image-path` |
| Select Slider |  | `select-slider` |
| New Slider |  | `new-slider` |
| Weights Overlay |  | `weights-overlay` |
| Weights Strength +1 |  | `weights-strength-up` |
| Weights Strength -1 |  | `weights-strength-down` |
| Flip Viewport |  | `flip-viewport` |
| Pan Move |  | `pan-move` |
| Zoom Move |  | `zoom-move` |
| Zoom Move Horizontal |  | `zoom-move-horizontal` |
| Zoom Drag Horizontal |  | `zoom-drag-horizontal` |
| Play forward/stop | `D` | `play-forward` |
| Play backward/stop | `A` | `play-backward` |
| Jump to start | `Q` | `first-frame` |
| Jump to last key | `E` | `last-key` |
| Next key | `W` | `next-key` |
| Previous key | `S` | `previous-key` |
| Next frame | `R` | `next-frame` |
| Previous frame | `F` | `previous-frame` |
| Jump 10 frames forward | `Shift+R` | `frames-forward` |
| Jump 10 frames backward | `Shift+F` | `frames-backward` |
| Enable/Disable looping | `Ctrl+R` | `loop` |
| Previous selection | `PageUp` | `previous-selection` |
| Next selection | `PageDown` | `next-selection` |
| Row before | `Alt+Up` | `row-before` |
| Row after | `Alt+Down` | `row-after` |
| Collapse | `Alt+Left` | `collapse` |
| Expand | `Alt+Right` | `expand` |
| Next match | `F3` | `next-match` |
| Previous match | `Shift+F3` | `previous-match` |
| Toggle visibility | `H` | `toggle-visibility` |
| Show All Bones/Slots | `Ctrl+H` | `show-all-bones-slots` |
| Zoom 100% | `Ctrl+F` | `zoom-whole` |
| Fit skeleton | `Ctrl+Shift+F` | `zoom-fit` |
| Simulate |  | `simulate` |
| Deterministic |  | `deterministic` |
| Paste Keys Hold |  | `paste-keys-hold` |
| Select Previous Keys |  | `select-previous-keys` |
| Filter Rotate |  | `filter-rotate` |
| Filter Translate |  | `filter-translate` |
| Filter Translate X |  | `filter-translate-x` |
| Filter Translate Y |  | `filter-translate-y` |
| Filter Scale |  | `filter-scale` |
| Filter Scale X |  | `filter-scale-x` |
| Filter Scale Y |  | `filter-scale-y` |
| Filter Shear |  | `filter-shear` |
| Filter Shear X |  | `filter-shear-x` |
| Filter Shear Y |  | `filter-shear-y` |
| Filter Current Tool |  | `filter-current-tool` |
| Filter RGBA |  | `filter-rgba` |
| Filter RGB |  | `filter-rgb` |
| Filter Alpha |  | `filter-alpha` |
| Filter Attach |  | `filter-attach` |
| Filter Deform |  | `filter-deform` |
| Filter Event |  | `filter-event` |
| Filter Draw Order |  | `filter-draw-order` |
| Filter IK |  | `filter-ik` |
| Filter Transform |  | `filter-transform` |
| Filter Path |  | `filter-path` |
| Filter Physics |  | `filter-physics` |
| Filter Slider |  | `filter-slider` |
| Export JSON |  | `export-json` |
| Export Binary |  | `export-binary` |
| Export GIF |  | `export-gif` |
| Export PNG |  | `export-png` |
| Export APNG |  | `export-apng` |
| Export WEBP |  | `export-webp` |
| Export AWEBP |  | `export-awebp` |
| Export PSD |  | `export-psd` |
| Export JPEG |  | `export-jpeg` |
| Export AVI |  | `export-avi` |
| Export MOV |  | `export-mov` |
| Export WEBM |  | `export-webm` |
| Export MP4 |  | `export-mp4` |
| Export HTML |  | `export-html` |

## Preferences

| Command | Keys | Name |
|---|---|---|
| Zoom |  | `zoom <percent>` |
| Language |  | `language <tag or system>` |
| Opacity > Bar |  | `bar <percent>` |
| Opacity > Editor |  | `editor <percent>` |
| Freeze Lattice |  | `freeze-lattice [on or off]` |
| Spine > Toolbar |  | `toolbar [on or off]` |
| Spine > Rows |  | `rows [on or off]` |
| Spine > Sync |  | `sync [on or off]` |
| Spine > Show slot folders under bones |  | `show-slot-folders-under-bones [on or off]` |
| Spine > Show slot paths |  | `show-slot-paths [on or off]` |
| Spine > Show all skin attachments |  | `show-all-skin-attachments [on or off]` |
| Spine > Only pinned skins |  | `only-pinned-skins [off or on]` |
| Spine > Hide skin names |  | `hide-skin-names [on or off]` |
| Spine > Hide skin bones and constraints |  | `hide-skin-bones [on or off]` |
| Spine > Show inactive skin bones |  | `show-inactive-skin-bones [on or off]` |
| Spine > Hide skeleton names |  | `hide-skeleton-names [on or off]` |
| Spine > Delete confirmation |  | `delete-confirmation [on or off]` |
| Spine > Double click shortcuts |  | `double-click-shortcuts [on or off]` |
| Spine > Auto scroll |  | `auto-scroll [on or off]` |
| Spine > Tooltips |  | `tooltips [on or off]` |
| Spine > Row height |  | `row-height <count>` |
| Spine > Tree indentation |  | `tree-indentation <count>` |
| Spine > Toolbar position |  | `toolbar-position [left or center or right]` |
| Spine > Toolbar position in animate mode |  | `toolbar-position-in-animate-mode [same or left or center or right]` |
| Spine > Toolbar text labels |  | `toolbar-text-labels [automatic or shown or hidden]` |
| Spine > Default curve |  | `default-curve [linear or stepped or bezier or last-chosen]` |
| Spine > Sync mode |  | `sync-mode [graph or dopesheet]` |
| Spine > Backface culling |  | `backface-culling [on or off]` |
| Spine > Background |  | `background <color>` |
| Spine > Background: Checkers |  | `background-checkers <color>` |
| Spine > Background: Gradient |  | `background-gradient <color>` |
| Spine > Background: Size |  | `background-size <count>` |
| Spine > Bone scale |  | `bone-scale <count>` |
| Spine > Breadcrumbs |  | `breadcrumbs <count>` |
| Spine > Fewer ticks |  | `fewer-ticks [off or on]` |
| Spine > Smoothing |  | `smoothing <count>` |
| Spine > Smoothing: Anisotropic filtering |  | `anisotropic-filtering [on or off]` |
| Spine > Smoothing: Keep edges |  | `keep-edges [on or off]` |
| Spine > Highlight attachments |  | `highlight-attachments [on or off]` |
| Spine > Highlight smoothing |  | `highlight-smoothing [on or off]` |
| Spine > Missing images |  | `missing-images [on or off]` |
| Spine > Pixel grid |  | `pixel-grid [on or off]` |
| Spine > Default timeline FPS |  | `default-timeline-fps <count>` |
| Spine > Editor frame rate |  | `editor-frame-rate <count>` |
| Spine > Show FPS |  | `show-fps [on or off]` |
| Spine > Automatic backup |  | `automatic-backup <count>` |
| Spine > Interface animations |  | `interface-animations [on or off]` |
| Spine > Middle mouse pans |  | `middle-mouse-pans [on or off]` |
| Spine > Pan momentum |  | `pan-momentum [on or off]` |
| Spine > Smooth scrolling |  | `smooth-scrolling [on or off]` |
| Spine > Zoom to mouse |  | `zoom-to-mouse [on or off]` |
| Spine > Dopesheet: Box select pause |  | `dopesheet-box-select-pause [on or off]` |
| Spine > Dopesheet: Jump to frame |  | `dopesheet-jump-to-frame [on or off]` |
| Spine > Dopesheet: Jump to key |  | `dopesheet-jump-to-key [on or off]` |
| Spine > Graph: Drag to edit |  | `graph-drag-to-edit [on or off]` |
| Spine > Graph: Jump to frame |  | `graph-jump-to-frame [on or off]` |
| Spine > Graph: Jump to key |  | `graph-jump-to-key [on or off]` |
| Keyboard Shortcuts |  | `keys <command> [keys]` |
