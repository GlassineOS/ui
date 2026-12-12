# Decoration

A thing laid on the page: a sticker, a fastener, an ornamented break. The page says what it wants it for and how big; the voice answers with one of its own drawings, or with none. Nothing is written over it.

```html
<span class="il-decoration" data-use="accent" aria-hidden="true"><i></i></span>
<span class="il-decoration" data-use="accent" data-size="small" data-pick="7" aria-hidden="true"><i></i></span>
<span class="il-decoration" data-use="fastener" aria-hidden="true"><i></i></span>
<div class="il-decoration" data-use="divider" aria-hidden="true"><i></i></div>
```

- **Consumer provides:** the empty element with its empty `<i>` (two of the drawing's layers), the use, and for an accent the size.
- **`accent`:** beside a title or a text, or alone in an empty place. 64px high; `data-size="small"` 40px, `"large"` 112px, as wide as the drawing. `.il-decoration--start` and `--end` let text flow beside it; under 560px it stands on its own line.
- **`fastener`:** goes right before a card and holds its top edge, half above it. It sets the card's top padding so that the content starts below it. `--start` and `--end` move it to a side. Not on an admonition, whose label sits on the same edge.
- **`divider`:** the full width of the column, between two parts that have no heading of their own.
- **`data-pick`:** `0` to `11`, which of the voice's drawings. Without it an element takes its parent's place among its siblings, so a row of cards gets a row of different stickers. For a surprise, write a random number once, where the page is made; don't change it while the page is shown.
- **A voice may decline.** The element then takes no room. Lay out the page so that it reads well with any answer and with none, and never name in the text what the picture shows.

| Use | White | Editorial | Stationery | Scrapbook |
|---|---|---|---|---|
| `accent` | large only: a constructed star. Declines the rest | wood engravings in the `accent` colour | pressed flowers, a fern, a wax seal | die-cut stickers, twelve of them, each in its own hues |
| `fastener` | a thumbtack | a ribbon | a brass paperclip | washi tape in four patterns, slightly askew |
| `divider` | dots and a ring | a double rule and a lozenge | a gold rule and leaves | a squiggle, a row of loops, a vine |

- **Decoration only.** It is never a control, never the only sign of anything, and hidden from assistive technology.
- One accent to a screenful is plenty in White, Editorial and Stationery. Scrapbook may take two or three.
