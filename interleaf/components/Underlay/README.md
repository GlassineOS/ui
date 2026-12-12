# Underlay

A watermark in the paper, in one faint tone behind the content. It is there to be written over. The page says where; the voice chooses the drawing, or none.

```html
<section class="il-card il-has-underlay">
  <span class="il-underlay" aria-hidden="true"></span>
  ... text ...
</section>
```

- **Consumer provides:** a surface with `.il-has-underlay` in the `paper` colour, and inside it the empty underlay.
- **Place:** the lower right corner, cut off at the surface's edge; `data-place="centre"` in the middle; `data-place="pattern"` small and all over.
- **`data-pick`:** as for a decoration (see Decoration).
- **A voice may decline:** Stationery has no pattern, its paper is laid already.
- **Legible by contract:** the tone is the token `underlay`, on which every text colour meant for paper reaches 4.5:1 in every theme and pen. Never set another colour or opacity on it.
- It takes no room and no input, and it never moves.
- **On `paper` only.** On `sheet` the tone can vanish, on leather and kraft it was never measured.
- One underlay to a surface, and not under a table or a code block: their rules and rows are pattern enough.
