# Texts and bars

![The count of the coins and the bar of the health, over a room](../images/game_texts.png)

```text
font latin.pen 12
draw_gui.player draw_text(self.coins px 8 8)
draw_gui.player draw_healthbar(self.health px 8 24 88 30)
draw_gui draw_text(COINS px 8 8)
```

- `font` takes one font for the whole game, at a size in pixels of the view. It is a `.pen` font or a bitmap font.
- `draw_text` draws one word or one variable at a place of the picture. The view does not move it.
- `draw_healthbar` draws a bar for an amount from 0 to 100, from red to green.
- A line of `draw_gui` can have conditions, and no other action goes there:

```text
draw_gui player.number.equal(0) draw_text(GAME px 130 80)
draw_gui player.number.equal(0) draw_text(OVER px 166 80)
```

A text of two words needs two lines, as a value is one word. `examples/reddo2d/latin.pen` is a font that you can use.

A text that waits for the player, with the name of who talks and a menu of answers, is a step of
[a cutscene](cutscenes.md#talk-with-the-player).

## A bitmap font

A bitmap font is an image with the characters in it, and thus a text can have colors, an outline and a shadow. Programs
such as BMFont and Hiero make one from a font of the system.

1. Put the `.fnt` file and its images into the folder of the game.
2. Write the text of the font with `reddo import title.fnt`.
3. Name the text in the game: `font title.font 32`.

The size of the font on its image gives the sharpest text. [Bitmap fonts](../reference/font_format.md#a-font-in-a-game)
tells how reddo makes the other sizes.
