# The texture packer

Texture Packer in the menu File packs a folder of images into the pages of an atlas. Its Settings are those of the
`pack.json` of Spine. A `pack.json` in a folder of images changes the settings for that folder. Images from a mesh of
the skeleton keep their hull with Polygons, and Grid puts them into cells of one size. An image whose name ends in
`.9.png` keeps its splits and its pads.

Texture Unpacker writes each image of an atlas into a folder. Unpremultiply alpha takes the alpha out of the colors.
