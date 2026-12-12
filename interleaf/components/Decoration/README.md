# Decoration

A thing laid on the page: a sticker, a fastener, an ornamented break. The layout makes room for it, and nothing is written over it.

```html
<span class="il-decoration" data-motif="star" aria-hidden="true"><i></i></span>
<span class="il-decoration il-decoration--fastener" data-motif="fastener" aria-hidden="true"><i></i></span>
<div class="il-decoration il-decoration--divider" aria-hidden="true"><i></i></div>
```

- **Consumer provides:** the empty element with its empty `<i>` (two of the drawing's layers) and the motif's name.
- **Pictures:** `flower`, `heart`, `star`, `sprig`, 64px; `.il-decoration--small` 40px, `.il-decoration--large` 112px. `.il-decoration--start` and `--end` let text flow beside it; under 560px it stands on its own line.
- **Fastener:** goes right before a card and holds its top edge, half above it. It sets the card's top padding so that the content starts below it. `--start` and `--end` move it to a side. Not on an admonition, whose label sits on the same edge.
- **Divider:** the full width of the column, between two parts that have no heading of their own.
- The canvas of a motif is the same in every voice, so switching the voice moves nothing.

| Motif | White | Editorial | Stationery | Scrapbook |
|---|---|---|---|---|
| pictures | geometry with its construction lines, a flat offset | wood engraving in the `accent` colour | pressed and gilt, a wax seal | die-cut stickers, smiling |
| `fastener` | a thumbtack | a ribbon | a brass paperclip | dotted washi tape, slightly askew |
| divider | dots and a ring | a double rule and a lozenge | a gold rule and two leaves | a squiggle and a heart |

- **Decoration only.** It is never a control, never the only sign of anything, and hidden from assistive technology.
- One picture to a screenful is plenty in White, Editorial and Stationery. Scrapbook may take two or three.
