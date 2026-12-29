# Slots and the draw order

![The color picker of a slot, with the bar of the hue and the bar of the alpha](../images/slot_color.png)

## Color and blending

A press on the row of a `slot` in the tree shows the properties of the `slot` in the Inspector, as in Spine. Color opens
the picker with a bar for the alpha, and its field takes eight hex digits. The left half of its button shows the color
with its alpha, and the right half shows the color alone.

Tint Black gives the `slot` a `dark` color with a button of its own. It changes the color keys of the `slot` in each
animation too, `rgba` to `rgba2` and `rgb` to `rgb2`, and back. Blending opens the four blends. Tint
Black and Blending belong to the setup pose, and animate mode locks them.

With several slots selected, the Inspector shows the first of them, and each change goes to all of them. A change of the
alpha leaves the color of each `slot`, and a change of the color leaves its alpha.

In animate mode a new color is a change that no key holds. The key button next to the color keys it, and so do `K` and
Auto Key. With Alpha of Separate on, the color and the alpha take keys apart, `rgb` and `alpha`. Each
property of a `slot` changes each selected `slot`. Two color buttons then show, each with its key button: the left for the alpha and the right for the color.

## The attachment on show

Each attachment in the tree has a paperclip icon, as in Spine. The icon of the attachment that its `slot` shows is bright.
A press on the icon of another attachment shows that one, and a press on the bright icon hides the attachment. A `slot`
shows one attachment or none. In setup mode the press writes `attachment` of the `slot` statement, as one step of undo.

In animate mode the press is a change that no key holds, and the viewport shows it. Auto Key keys it at once, and K keys
it with the other changes. The row of each `slot` has a key button there. A press on it keys the attachment that the
`slot` shows at the frame on show, and a key with empty brackets shows none. The colors of the button are those of a deform.

## Set Parent

Set Parent of a `slot` takes the next press on a bone too, and so does a drag of the `slot` onto a bone. Each selected
`slot` goes to the bone, and its attachments keep their places in the world. A `slot` takes a number after its name
where the bone has that name already.

## The draw order

Draw Order has a row for each `slot`, as in Spine. A `slot` higher in the list draws on top of those below. A drag moves
a `slot` up or down in the list. The keys `+` and `-` move the `slot` of the selection by one place, and with Shift by 5.
In setup mode the `slot` statements take the new order, and each key of the draw order keeps its order
(`dopesheet_order.c`).

In animate mode a move is a change that no key holds. The key button of Draw Order keys the order on show, and so do `K`
and Auto Key. The key has a `draworder` statement for each `slot` that moves, and one with 0 for the order of the setup
pose. The list shows the order at the frame on show, and the Dopesheet has one row for it.

A folder of slots has a key button of its own there, as in Spine 4.3. It keys the order of the slots of the folder
alone, and the keys of the whole draw order go first. A change of the other slots then waits for its own key. `K` and
Auto Key key a change inside a folder with keys as a key of that folder. Each other change becomes a key of the draw
order. The Dopesheet has a row for each folder with keys, such as Draw Order: hair.

## Folders of slots

The folders of the slots stand under Draw Order: `slot root.hair/long/strand` is the `slot` `strand` in `hair` and
`long`. The folder of a `slot` does not depend on its bone.

Under its bone a `slot` shows its own name. The view setting
Show slot folders under bones puts the folders there too. A folder then shows under each bone that has a `slot` in it.
The view setting Show slot paths shows the folder there as a part of the name, in a dimmer color. Both start off.

A drag of a folder, and + and - with a folder selected, move
each `slot` in it in the draw order. In animate mode a drag changes the order alone, and a key can part a folder too.
