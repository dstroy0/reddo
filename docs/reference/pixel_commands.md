# Commands of the pixel studio

Each command of [the pixel studio](../pixel/index.md) is here, with its keys. The last column has the name of the command
for the command line and for a macro, and its arguments. An argument in square brackets can stay away.

## File

| Command | Keys | Name |
|---|---|---|
| New | `Ctrl+N` | `new-sprite [width] [height] [frames]` |
| Open | `Ctrl+O` | `open <file>` |
| Save | `Ctrl+S` | `save` |
| Save As | `Ctrl+Shift+S` | `save-as <file>` |
| Export As | `Ctrl+Alt+Shift+S` | `save-copy-as <file> [scale]` |
| Close | `Ctrl+W` | `close` |
| Import Sprite Sheet | `Ctrl+I` | `import-sprite-sheet <x> <y> <width> <height> [columns]` |
| Export Sprite Sheet > By Rows | `Ctrl+E` | `export-sprite-sheet <image> [data] [columns]` |
| Export Sprite Sheet > By Columns |  | `export-sprite-sheet-columns <image> [data] [rows]` |
| Export Sprite Sheet > Packed |  | `export-sprite-sheet-packed <image> [data]` |
| Exit | `Ctrl+Q` | `exit` |

## Edit

| Command | Keys | Name |
|---|---|---|
| Undo | `Ctrl+Z` | `undo` |
| Redo | `Ctrl+Y` or `Ctrl+Shift+Z` | `redo` |
| Go to State |  | `go-to-state <state>` |
| Cut | `Ctrl+X` or `Shift+Delete` | `cut` |
| Copy | `Ctrl+C` or `Ctrl+Insert` | `copy` |
| Copy Merged | `Ctrl+Shift+C` | `copy-merged` |
| Paste | `Ctrl+V` or `Shift+Insert` | `paste [x] [y]` |
| Paste Special > Paste as New Sprite | `Ctrl+Alt+V` | `paste-as-new-sprite` |
| Paste Special > Paste as New Layer | `Ctrl+Shift+V` | `paste-as-new-layer` |
| Delete | `Delete` or `Backspace` | `delete` |
| Fill | `F` | `fill` |
| Stroke | `S` | `stroke` |
| Rotate > 180 |  | `rotate-180` |
| Rotate > 90 CW |  | `rotate-90-cw` |
| Rotate > 90 CCW |  | `rotate-90-ccw` |
| Flip Horizontal | `Shift+H` | `flip-horizontal` |
| Flip Vertical | `Shift+V` | `flip-vertical` |
| Transform | `Ctrl+T` | `transform [x] [y] [width] [height] [angle]` |
| Transform a Copy |  | `transform-copy [x] [y] [width] [height] [angle]` |
| Move Selection > By Pixels |  | `move-mask <right> <down>` |
| Move Selection > Left | `Left` | `move-mask-left` |
| Move Selection > Right | `Right` | `move-mask-right` |
| Move Selection > Up | `Up` | `move-mask-up` |
| Move Selection > Down | `Down` | `move-mask-down` |
| Move Selection > Left by the Grid | `Shift+Left` | `move-mask-left-grid` |
| Move Selection > Right by the Grid | `Shift+Right` | `move-mask-right-grid` |
| Move Selection > Up by the Grid | `Shift+Up` | `move-mask-up-grid` |
| Move Selection > Down by the Grid | `Shift+Down` | `move-mask-down-grid` |
| Shift |  | `shift <right> <down>` |
| Insert Text |  | `insert-text <text> [x] [y]` |
| New Brush | `Ctrl+B` | `new-brush` |
| New Sprite From Selection | `Ctrl+Alt+N` | `new-sprite-from-selection` |
| Replace Color | `Shift+R` | `replace-color [from] [to] [tolerance]` |
| Invert Color |  | `invert-color` |
| Adjustments > Brightness/Contrast |  | `brightness-contrast <brightness> <contrast>` |
| Adjustments > Hue/Saturation | `Ctrl+U` | `hue-saturation <hue> <saturation> <lightness> [alpha]` |
| Adjustments > Color Curve | `Ctrl+M` or `F10` | `color-curve <from> <to> <from> <to>` |
| FX > Outline | `Shift+O` | `outline [color] [inside] [matrix]` |
| FX > Convolution Matrix | `F9` | `convolution-matrix <weights>` |
| FX > Despeckle |  | `despeckle [width] [height]` |
| Macros > Record Macro |  | `macro-record` |
| Macros > Play Back Last Macro |  | `macro-play [times] [name or file]` |
| Macros > Save Last Macro As |  | `macro-save <file>` |
| Macros > Retain Last Macro |  | `macro-retain <name>` |
| Macros > Macro Keys |  | `macro-keys <macro> [keys]` |
| Macros > Forget Macro |  | `macro-forget <macro>` |

## Sprite

| Command | Keys | Name |
|---|---|---|
| Color Mode > RGB Color |  | `color-mode-rgb` |
| Color Mode > Grayscale |  | `color-mode-grayscale` |
| Color Mode > Indexed |  | `color-mode-indexed [colors]` |
| Duplicate |  | `duplicate-sprite` |
| Sprite Size > Nearest-neighbor | `Ctrl+Alt+I` | `sprite-size <width> <height>` |
| Sprite Size > Bilinear |  | `sprite-size-bilinear <width> <height>` |
| Sprite Size > RotSprite |  | `sprite-size-rotsprite <width> <height>` |
| Canvas Size | `C` | `canvas-size <width> <height> [x] [y]` |
| Rotate Canvas > 180 |  | `canvas-180` |
| Rotate Canvas > 90 CW |  | `canvas-90-cw` |
| Rotate Canvas > 90 CCW |  | `canvas-90-ccw` |
| Rotate Canvas > Flip Canvas Horizontal |  | `canvas-flip-horizontal` |
| Rotate Canvas > Flip Canvas Vertical |  | `canvas-flip-vertical` |
| Crop |  | `crop` |
| Trim |  | `trim` |
| Palette > Load Palette |  | `load-palette <file>` |
| Palette > Save Palette |  | `save-palette <file>` |
| Palette > Presets > Arne 16 |  | `palette-arne16` |
| Palette > Presets > Black and White |  | `palette-black-white` |
| Palette > Presets > C64 |  | `palette-c64` |
| Palette > Presets > CGA |  | `palette-cga` |
| Palette > Presets > DB16 |  | `palette-db16` |
| Palette > Presets > DB32 |  | `palette-db32` |
| Palette > Presets > Endesga 32 |  | `palette-endesga32` |
| Palette > Presets > Game Boy |  | `palette-gameboy` |
| Palette > Presets > Game Boy Pocket |  | `palette-gameboy-pocket` |
| Palette > Presets > NES |  | `palette-nes` |
| Palette > Presets > PICO-8 |  | `palette-pico-8` |
| Palette > Presets > Sweetie 16 |  | `palette-sweetie16` |
| Palette > Presets > ZX Spectrum |  | `palette-zx-spectrum` |
| Palette > Presets > Gray |  | `palette-gray` |
| Palette > Presets > Web Safe |  | `palette-web-safe` |
| Palette > Palette Size |  | `palette-size <colors>` |
| Palette > Color |  | `palette-color <place> [color]` |
| Palette > Select Colors |  | `select-colors [from] [to]` |
| Palette > Palette Editor | `F4` | `toggle-palette-editor` |
| Palette > Set Part > Red |  | `palette-red <red> [from] [to]` |
| Palette > Set Part > Green |  | `palette-green <green> [from] [to]` |
| Palette > Set Part > Blue |  | `palette-blue <blue> [from] [to]` |
| Palette > Set Part > Hue |  | `palette-hue <hue> [from] [to]` |
| Palette > Set Part > Saturation |  | `palette-saturation <saturation> [from] [to]` |
| Palette > Set Part > Value |  | `palette-value <value> [from] [to]` |
| Palette > Set Part > Alpha |  | `palette-alpha <alpha> [from] [to]` |
| Palette > Create Palette from Current Sprite |  | `palette-from-sprite [colors]` |
| Palette > Gradient |  | `palette-gradient [from] [to]` |
| Palette > Gradient by Hue |  | `palette-gradient-hue [from] [to]` |
| Palette > Reverse Colors |  | `palette-reverse [from] [to]` |
| Palette > Sort by Hue |  | `palette-sort-hue [from] [to]` |
| Palette > Sort by Saturation |  | `palette-sort-saturation [from] [to]` |
| Palette > Sort by Brightness |  | `palette-sort-brightness [from] [to]` |
| Palette > Sort by Luminance |  | `palette-sort-luminance [from] [to]` |
| Palette > Sort by Red |  | `palette-sort-red [from] [to]` |
| Palette > Sort by Green |  | `palette-sort-green [from] [to]` |
| Palette > Sort by Blue |  | `palette-sort-blue [from] [to]` |
| Palette > Sort by Alpha |  | `palette-sort-alpha [from] [to]` |

## Layer

| Command | Keys | Name |
|---|---|---|
| Properties > Name | `Shift+P` | `layer-name <name>` |
| Properties > Opacity |  | `layer-opacity <opacity>` |
| Properties > Opacity 25% | `Shift+1` | `layer-opacity-25` |
| Properties > Opacity 50% | `Shift+2` | `layer-opacity-50` |
| Properties > Opacity 75% | `Shift+3` | `layer-opacity-75` |
| Properties > Opacity 100% | `Shift+4` | `layer-opacity-100` |
| Properties > Blend Mode |  | `layer-blend-mode <mode>` |
| Visible | `Shift+X` | `toggle-visibility [layer]` |
| Lock Layer |  | `toggle-lock [layer]` |
| Prefer Linked Cels |  | `toggle-continuous [layer]` |
| Open Group | `Shift+E` | `toggle-group [layer]` |
| New > New Layer | `Shift+N` | `new-layer [name]` |
| New > New Layer Below | `Space+Shift+N` | `new-layer-below [name]` |
| New > New Group | `Alt+Shift+N` | `new-group [name]` |
| New > Layer via Copy | `Ctrl+J` | `layer-via-copy` |
| New > Layer via Cut | `Ctrl+Shift+J` | `layer-via-cut` |
| New > New Tilemap Layer | `Space+N` | `new-tilemap-layer [width] [height]` |
| Delete Layer |  | `delete-layer` |
| Convert To > Background |  | `background-from-layer` |
| Convert To > Layer from Background |  | `layer-from-background` |
| Convert To > Layer |  | `convert-to-layer` |
| Convert To > Tilemap |  | `convert-to-tilemap [width] [height]` |
| Duplicate |  | `duplicate-layer` |
| Merge Down |  | `merge-down` |
| Flatten |  | `flatten` |
| Copy Layer |  | `copy-layer <place>` |
| Move Layer |  | `move-layer <place>` |
| Go to Layer |  | `select-layer <name or place>` |
| Go to Next Layer | `Up` | `next-layer` |
| Go to Previous Layer | `Down` | `previous-layer` |
| Select Layers |  | `select-layers [from] [to]` |

## Frame

| Command | Keys | Name |
|---|---|---|
| Frame Duration | `P` | `frame-duration <milliseconds>` |
| Cel Properties > Opacity |  | `cel-opacity <opacity>` |
| Cel Properties > Position |  | `cel-position <x> <y>` |
| New Frame | `Alt+N` | `new-frame` |
| New Empty Frame | `Alt+B` | `new-empty-frame` |
| Duplicate Cel(s) | `Alt+D` | `duplicate-cel` |
| Duplicate Linked Cel(s) | `Alt+M` | `duplicate-linked-cel` |
| Link Cels |  | `link-cels` |
| Unlink Cel |  | `unlink-cel` |
| Clear Cel |  | `delete-cel` |
| Delete Frame | `Alt+C` | `delete-frame` |
| Tags > New Tag |  | `new-tag <name> [from] [to] [direction] [repeat]` |
| Tags > Set Loop Section | `F2` | `set-loop-section [from] [to]` |
| Tags > Tag Properties |  | `tag-properties <tag> <name> [direction] [repeat]` |
| Tags > Delete Tag |  | `delete-tag [name]` |
| Jump To > First Frame | `Home` | `first-frame` |
| Jump To > Previous Frame | `Left` or `,` | `previous-frame` |
| Jump To > Next Frame | `Right` or `.` | `next-frame` |
| Jump To > Last Frame | `End` | `last-frame` |
| Jump To > Go to Frame | `Alt+G` | `go-to-frame <frame>` |
| Select Frames |  | `select-frames [from] [to]` |
| Select Cels |  | `select-cels [from] [to] [layer] [layer]` |
| Reverse Frames | `Alt+I` | `reverse-frames` |
| Move Frame |  | `move-frame <frame>` |
| Copy Frames |  | `copy-frames <frame>` |
| Move Cels |  | `move-cels <frame> [layer]` |
| Copy Cels |  | `copy-cels <frame> [layer]` |

## Select

| Command | Keys | Name |
|---|---|---|
| All | `Ctrl+A` | `select-all` |
| Deselect | `Ctrl+D` | `deselect-all` |
| Reselect | `Ctrl+Shift+D` | `reselect` |
| Inverse | `Ctrl+Shift+I` | `invert-selection` |
| Rectangle > Replace |  | `select-box <x> <y> <width> <height>` |
| Rectangle > Add |  | `select-box-add <x> <y> <width> <height>` |
| Rectangle > Subtract |  | `select-box-subtract <x> <y> <width> <height>` |
| Rectangle > Intersect |  | `select-box-intersect <x> <y> <width> <height>` |
| Color Range |  | `color-range [color] [tolerance]` |
| Modify > Border |  | `border-selection [pixels]` |
| Modify > Expand |  | `expand-selection [pixels] [square]` |
| Modify > Contract |  | `contract-selection [pixels] [square]` |

## Tool

| Command | Keys | Name |
|---|---|---|
| Selection > Rectangular Marquee | `M` | `rectangular-marquee` |
| Selection > Elliptical Marquee | `Shift+M` | `elliptical-marquee` |
| Selection > Lasso | `Q` | `lasso` |
| Selection > Polygonal Lasso | `Shift+Q` | `polygonal-lasso` |
| Selection > Magic Wand | `W` | `magic-wand` |
| Paint > Pencil | `B` | `pencil` |
| Paint > Spray | `Shift+B` | `spray` |
| Paint > Eraser | `E` | `eraser` |
| Paint > Paint Bucket | `G` | `paint-bucket` |
| Paint > Gradient | `Shift+G` | `gradient` |
| Paint > Blur | `R` | `blur` |
| Paint > Jumble |  | `jumble` |
| Paint > Text | `T` | `text` |
| Shapes > Line | `L` | `line` |
| Shapes > Curve | `Shift+L` | `curve` |
| Shapes > Rectangle | `U` | `rectangle` |
| Shapes > Filled Rectangle |  | `filled-rectangle` |
| Shapes > Ellipse | `Shift+U` | `ellipse` |
| Shapes > Filled Ellipse |  | `filled-ellipse` |
| Shapes > Contour | `D` | `contour` |
| Shapes > Polygon | `Shift+D` | `polygon` |
| View > Eyedropper | `I` | `eyedropper` |
| View > Zoom | `Z` | `zoom` |
| View > Hand | `H` | `hand` |
| View > Move | `V` | `move` |
| View > Slice | `Shift+C` | `slice` |
| Use Tool |  | `use-tool <x> <y> [x] [y]` |
| Use Tool with the Right Button |  | `use-tool-right <x> <y> [x] [y]` |
| Brush > Size |  | `brush-size <pixels>` |
| Brush > Increment Brush Size | `+` or `=` | `brush-larger` |
| Brush > Decrement Brush Size | `-` | `brush-smaller` |
| Brush > Angle |  | `brush-angle <degrees>` |
| Brush > Circle |  | `brush-circle` |
| Brush > Square |  | `brush-square` |
| Brush > Line |  | `brush-line` |
| Brush > Pattern Aligned to Source |  | `brush-pattern` |
| Brush > Custom Brushes > Custom Brush 1 | `Alt+1` | `custom-brush-1` |
| Brush > Custom Brushes > Custom Brush 2 | `Alt+2` | `custom-brush-2` |
| Brush > Custom Brushes > Custom Brush 3 | `Alt+3` | `custom-brush-3` |
| Brush > Custom Brushes > Custom Brush 4 | `Alt+4` | `custom-brush-4` |
| Brush > Custom Brushes > Custom Brush 5 | `Alt+5` | `custom-brush-5` |
| Brush > Custom Brushes > Custom Brush 6 | `Alt+6` | `custom-brush-6` |
| Brush > Custom Brushes > Custom Brush 7 | `Alt+7` | `custom-brush-7` |
| Brush > Custom Brushes > Custom Brush 8 | `Alt+8` | `custom-brush-8` |
| Brush > Custom Brushes > Custom Brush 9 | `Alt+9` | `custom-brush-9` |
| Brush > Custom Brushes > Custom Brush 10 | `Alt+0` | `custom-brush-10` |
| Brush > Custom Brushes > Save Brush |  | `save-brush <slot>` |
| Brush > Custom Brushes > Delete Brush |  | `delete-brush <slot>` |
| Ink > Simple Ink |  | `ink-simple` |
| Ink > Alpha Compositing |  | `ink-alpha-compositing` |
| Ink > Copy Color+Alpha |  | `ink-copy-color-alpha` |
| Ink > Lock Alpha |  | `ink-lock-alpha` |
| Ink > Shading |  | `ink-shading` |
| Options > Opacity |  | `tool-opacity <opacity>` |
| Options > Tolerance |  | `tool-tolerance <tolerance>` |
| Options > Corner Radius |  | `corner-radius <pixels>` |
| Options > Spray Width |  | `spray-width <pixels>` |
| Options > Spray Speed |  | `spray-speed <speed>` |
| Options > Stabilizer |  | `stabilizer <amount>` |
| Options > Pixel-perfect |  | `toggle-pixel-perfect` |
| Options > Contiguous |  | `toggle-contiguous` |
| Options > Pixel Connectivity: 8-Connected |  | `toggle-diagonal` |
| Options > Stop at Grid |  | `toggle-stop-at-grid` |
| Options > Refer Visible Layers |  | `toggle-refer-all-layers` |
| Options > Sample All Layers |  | `toggle-sample-all-layers` |
| Gradient > Linear Gradient |  | `gradient-linear` |
| Gradient > Radial Gradient |  | `gradient-radial` |
| Gradient > No Dithering |  | `dither-none` |
| Gradient > Bayer Matrix 2x2 |  | `dither-bayer-2` |
| Gradient > Bayer Matrix 4x4 |  | `dither-bayer-4` |
| Gradient > Bayer Matrix 8x8 |  | `dither-bayer-8` |
| Selection Mode > Replace Selection |  | `selection-replace` |
| Selection Mode > Add to Selection |  | `selection-add` |
| Selection Mode > Subtract from Selection |  | `selection-subtract` |
| Selection Mode > Intersect Selection |  | `selection-intersect` |
| Color > Foreground |  | `foreground-color <color>` |
| Color > Background |  | `background-color <color>` |
| Color > Switch Colors | `X` | `swap-colors` |
| Color > Previous Foreground Color | `9` | `foreground-previous-color` |
| Color > Next Foreground Color | `0` | `foreground-next-color` |
| Color > Previous Background Color |  | `background-previous-color` |
| Color > Next Background Color |  | `background-next-color` |
| Text > Size |  | `text-size <pixels>` |
| Text > Sans |  | `text-sans` |
| Text > Monospace |  | `text-monospace` |
| Text > Font File |  | `text-font <file>` |
| Text > Bold |  | `toggle-text-bold` |
| Text > Italic |  | `toggle-text-italic` |
| Text > Antialias |  | `toggle-text-smooth` |
| Tileset > Tiles Mode | `Space+Tab` | `toggle-tiles-mode` |
| Tileset > Tile |  | `tile <tile>` |
| Tileset > Flip Horizontal | `Space+X` or `Space+H` | `flip-tile-horizontal` |
| Tileset > Flip Vertical | `Space+Y` or `Space+V` | `flip-tile-vertical` |
| Tileset > Flip Diagonal | `Space+D` | `flip-tile-diagonal` |
| Tileset > Rotate | `Space+R` | `rotate-tile` |
| Tileset > Manual | `Space+1` | `tileset-mode-manual` |
| Tileset > Auto | `Space+2` | `tileset-mode-auto` |
| Tileset > Stack | `Space+3` | `tileset-mode-stack` |
| Slices > New Slice |  | `new-slice <x> <y> <width> <height> [name]` |
| Slices > Delete Slice |  | `delete-slice <name>` |

## View

| Command | Keys | Name |
|---|---|---|
| Play Animation | `Enter` | `play` |
| Zoom > Zoom In | `Ctrl++` | `zoom-in` |
| Zoom > Zoom Out | `Ctrl+-` | `zoom-out` |
| Zoom > Zoom Level |  | `zoom-level <percent>` |
| Zoom > Fit to Screen | `Ctrl+0` | `fit-screen` |
| Center View | `Shift+Z` | `center-view` |
| Scroll View |  | `scroll-view <right> <down>` |
| Run Command | `Ctrl+Space` | `run-command <command> [word]...` |
| Drive the Pointer |  | `pixel-pointer <move or to or press or release or click or drag or wheel or off> [word]...` |
| Type Keys and Text |  | `pixel-input <line>...` |
| Select Sprite |  | `select-sprite <place>` |
| Next Sprite | `Ctrl+Tab` | `next-sprite` |
| Previous Sprite | `Ctrl+Shift+Tab` | `previous-sprite` |
| Extras | `Ctrl+H` | `toggle-extras` |
| Show > Layer Edges |  | `toggle-layer-edges` |
| Show > Selection Edges |  | `toggle-selection-edges` |
| Show > Grid | `Ctrl+'` | `toggle-grid` |
| Show > Auto Guides |  | `toggle-guides` |
| Show > Slices |  | `toggle-slices` |
| Show > Pixel Grid | `Ctrl+Shift+'` | `toggle-pixel-grid` |
| Show > Tile Numbers |  | `toggle-tile-numbers` |
| Show > Brush Preview |  | `toggle-brush-preview` |
| Grid > Grid Settings |  | `grid-settings <x> <y> <width> <height>` |
| Grid > Snap to Grid | `Shift+S` | `toggle-snapping` |
| Tiled Mode > None |  | `tiled-mode-none` |
| Tiled Mode > Tiled in Both Axes |  | `tiled-mode-both` |
| Tiled Mode > Tiled in X Axis |  | `tiled-mode-x` |
| Tiled Mode > Tiled in Y Axis |  | `tiled-mode-y` |
| Symmetry Options > Horizontal Symmetry |  | `symmetry-horizontal` |
| Symmetry Options > Vertical Symmetry |  | `symmetry-vertical` |
| Symmetry Options > Diagonal Symmetry, Down |  | `symmetry-diagonal-down` |
| Symmetry Options > Diagonal Symmetry, Up |  | `symmetry-diagonal-up` |
| Timeline | `Tab` | `toggle-timeline` |
| Preview | `F7` | `toggle-preview` |
| Fullscreen Preview | `F8` | `toggle-fullscreen-preview` |
| Advanced Mode | `Ctrl+F` | `toggle-advanced-mode` |
| Show Onion Skin | `F3` | `toggle-onion-skin` |
