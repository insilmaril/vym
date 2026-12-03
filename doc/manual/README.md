# vym manual

The user manual is written in Markdown and built with
[Pandoc](https://pandoc.org) (PDF via xelatex, or HTML).

```
doc/manual/
  build.sh            build script (PDF/HTML, one or all languages)
  metadata.yaml       common settings: author, fonts, paper, TOC ...
  latex-header.tex    LaTeX styling for hints, keys and the title page
  html.css            styling for the HTML output
  filters/vym.lua     Pandoc filter for the vym specific markup
  en/                 English manual
    metadata.yaml     title, language
    00-credits.md ... one file per chapter, built in file name order
  tools/              one-time LaTeX -> Markdown migration helpers
```

## Building

```sh
doc/manual/build.sh            # PDF for every language -> tmp/manual/vym.pdf
doc/manual/build.sh html en    # HTML, English only
doc/manual/build.sh all        # PDF and HTML
```

Needs pandoc 3.1 or newer; for PDF also xelatex and the DejaVu fonts
(Debian/Ubuntu: `texlive-xetex texlive-latex-extra fonts-dejavu`).
The `pandoc/extra` Docker image has everything:

```sh
docker run --rm -v "$PWD:/data" --entrypoint /bin/sh pandoc/extra doc/manual/build.sh
```

The version on the title page is read from `src/version.h`. Images are
still taken from `tex/images` and `icons/` (paths in the Markdown are
relative to `tex/`) until the old LaTeX sources are removed.

## Writing

Plain Pandoc Markdown, plus a few conventions:

| Markdown                     | Meaning                                  |
|------------------------------|------------------------------------------|
| `[Ctrl]{.kbd}`               | a key on the keyboard                    |
| `::: hint` ... `:::`         | a highlighted hint box                   |
| `→ ← ↑ ↓`                    | arrows, e.g. menu paths `File → Open`    |
| `## Heading {#some-id}`      | anchor for cross references              |
| `[Mapeditor](#mapeditor)`    | cross reference to a section             |
| `# Heading {.appendix}`      | first chapter of the appendix            |
| `![](images/foo.png){width=8cm}` | image, scaled to page width if no width |

Write "vym" as plain text; the PDF sets it in small caps.

## Translations

Each language gets its own directory (`es/`, `fr/`, ...) with a
`metadata.yaml` and the chapter files. Building `es` produces
`vym_es.pdf`, as before. A po4a/Weblate based workflow is planned.
