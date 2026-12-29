# Texts and bars

![The count of the coins and the bar of the health, over a room](../images/game_texts.png)

```text
font latin.pen 12
draw_gui.player draw_text(self.coins px 8 8)
draw_gui.player draw_healthbar(self.health px 8 24 88 30)
draw_gui draw_text(COINS px 8 8)
```

- `font` takes one `.pen` font for the whole game, at a size in pixels of the view.
- `draw_text` draws one word or one variable at a place of the picture. The view does not move it.
- `draw_healthbar` draws a bar for an amount from 0 to 100, from red to green.
- A line of `draw_gui` can have conditions, and no other action goes there:

```text
draw_gui player.number.equal(0) draw_text(GAME px 130 80)
draw_gui player.number.equal(0) draw_text(OVER px 166 80)
```

A text of two words needs two lines, as a value is one word. `examples/reddo2d/latin.pen` is a font that you can use.
