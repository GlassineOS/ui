# Underlay

A watermark in the paper: one motif in one faint tone behind the content. It is there to be written over.

```html
<section class="il-has-underlay">
  <span class="il-underlay" data-motif="flower" aria-hidden="true"></span>
  ... text ...
</section>
```

- **Consumer provides:** a surface with `.il-has-underlay` in the `paper` colour, and inside it the empty underlay with a picture motif: `flower`, `heart`, `star` or `sprig`.
- **Placement:** the lower right corner, cut off at the surface's edge; `.il-underlay--centre` in the middle; `.il-underlay--repeat` small and all over.
- **Legible by contract:** the tone is the token `underlay`, on which every text colour meant for paper reaches 4.5:1 in every theme and pen. Never set another colour or opacity on it.
- It takes no room and no input, and it never moves.
- **On `paper` only.** On `sheet` the tone can vanish, on leather and kraft it was never measured.
- One underlay to a surface, and not under a table or a code block: their rules and rows are pattern enough.
