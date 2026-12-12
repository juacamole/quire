# quire

markdown notes to a single HTML file. Every `.md` becomes a section, every folder a node in the file tree, the CSS gets inlined. No JS, no dependencies.

## features

- headings h1–h6, lists, quotes, fenced code, images
- inline code, links, `*emphasis*`, `**strong**`
- markdown syntax stays visible, dimmed
- note links become section anchors: `b.md`, `../b.md`, `b.md#heading`, `#heading`. They stay relative, so the same notes also work in GitHub's preview
- one note shown at a time, plain CSS `:target`

Tech stack: C, POSIX.

## requirements

- a C compiler with C23 `#embed`: gcc 15+ or clang 19+
- make, optional

## usage

```sh
make                                              # or: make debug (asan + ubsan)
quire <dir> [style.css] > out.html
quire notes > notes/index.html                    # built-in default theme
quire notes mytheme.css > notes/index.html
```

Write the output inside the notes folder: images are not copied, their paths stay relative to it.

Heading ids are page + `--` + heading, so `## Scaled dot-product` in `ml/attn.md` is `#ml-attn--scaled-dot-product`.

## themes

`style/default.css` is the default theme, built into the binary and used when no css is given. It is commented block by block. Copy it and change what you want. Blocks marked `needed` hold the layout.

License: MIT
