#!/usr/bin/env python3
"""One-time migration helper: convert the LaTeX manual (tex/vym.tex) to
Markdown chapter files for the Pandoc based build in doc/manual.

Usage (from the repository root):
    python3 doc/manual/tools/tex2md.py tex/vym.tex doc/manual/en

The script
  * rewrites the vym specific LaTeX macros (\\hint, \\key, \\vym, arrows,
    \\maximage, the code environment) into constructs Pandoc understands,
  * repairs misplaced or duplicated \\label commands,
  * expands tex/commands.tex into a Markdown list,
  * runs pandoc with tools/tex2md.lua to turn \\ref into readable links,
  * splits the result into one file per top level section.

It is kept in the repository so the Spanish and French manuals can be
migrated the same way. After the migration the Markdown files are the
source; do not re-run this over edited files.
"""
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ARROW_MACROS = {"ra": "→", "la": "←", "ua": "↑", "da": "↓"}
MATH_ARROWS = {
    r"$\longrightarrow$": "→", r"$\longleftarrow$": "←",
    r"$\uparrow$": "↑", r"$\downarrow$": "↓",
}


def balanced(text, start):
    """text[start] == '{'; return index after the matching '}'."""
    depth = 0
    for i in range(start, len(text)):
        c = text[i]
        if c == "\\":
            continue
        if c == "{" and text[i - 1] != "\\":
            depth += 1
        elif c == "}" and text[i - 1] != "\\":
            depth -= 1
            if depth == 0:
                return i + 1
    raise ValueError("unbalanced braces at %d" % start)


def replace_macro(text, name, fn):
    """Replace \\name{arg} (optional spaces before '{') with fn(arg)."""
    pat = re.compile(r"\\" + name + r"\s*\{")
    out, pos = [], 0
    while True:
        m = pat.search(text, pos)
        if not m:
            out.append(text[pos:])
            return "".join(out)
        brace = m.end() - 1
        end = balanced(text, brace)
        out.append(text[pos:m.start()])
        out.append(fn(text[brace + 1:end - 1]))
        pos = end


def arrows(s):
    for k, v in MATH_ARROWS.items():
        s = s.replace(k, v)
    return s


def plain_key(arg):
    arg = arrows(arg).replace("{", "").replace("}", "").strip()
    # sentinel survives pandoc and becomes [..]{.kbd} afterwards
    return "\u27e6" + arg + "\u27e7"


def commands_md(path):
    """Turn the generated tex/commands.tex into a Markdown list."""
    src = open(path, encoding="utf-8").read()
    lines = []
    for chunk in src.split(r"\item ")[1:]:
        name = chunk.split("\\\\", 1)[0].strip()
        rows = re.findall(r"^\s*([A-Za-z ]+):\s*&\s*(.*?)\\\\\s*$", chunk, re.M)
        info, params, cur = {}, [], None
        for key, val in rows:
            key, val = key.strip(), val.strip()
            if key == "Parameter":
                cur = {"n": val.rstrip(":")}
                params.append(cur)
            elif cur is not None and key in ("Comment", "Type", "Optional"):
                cur[key] = val
            else:
                info[key] = val
        head = "-   `%s`: selection %s, returns %s" % (
            name, info.get("SelectionType", "?"), info.get("Return Type", "?"))
        lines.append(head)
        for p in params:
            opt = ", optional" if p.get("Optional", "").lower() == "yes" else ""
            lines.append("    -   Parameter %s: %s (%s%s)" % (
                p["n"], p.get("Comment", ""), p.get("Type", ""), opt))
    return "\n".join(lines) + "\n"


def preprocess(tex):
    body = tex.split(r"\tableofcontents", 1)[1]
    body = body.split(r"\end{document}", 1)[0]
    body = body.replace(r"\newpage", "")
    # drop LaTeX comments (but not \%)
    body = re.sub(r"(?<!\\)%.*", "", body)

    # code environment is plain verbatim; "\$" inside was a typo in output
    def code(m):
        return "\\begin{verbatim}" + m.group(1).replace("\\$", "$") + "\\end{verbatim}"
    body = re.sub(r"\\begin\{code\}(.*?)\\end\{code\}", code, body, flags=re.S)

    body = re.sub(r"\\(ra|la|ua|da)(?![a-zA-Z])\s?",
                  lambda m: ARROW_MACROS[m.group(1)] + " ", body)
    body = arrows(body)
    body = replace_macro(body, "hint",
                         lambda a: "\n\\begin{hint}\n" + a.strip() + "\n\\end{hint}\n")
    body = replace_macro(body, "key", plain_key)
    body = replace_macro(body, "maximage",
                         lambda a: "\n\\includegraphics{" + a.strip() + "}\n")
    body = re.sub(r"\\vym(?![a-zA-Z])(\{\})?", "vym", body)

    # --- label repairs -------------------------------------------------
    # two copies of \label{propwindow} sit next to the target flag image;
    # the real one belongs to "Properties of an object"
    body = re.sub(r"(flag-target\.png\}\s*)\\label\{propwindow\}", r"\1", body)
    body = re.sub(r"(\\subsection\{Properties of an object\})", r"\1 \\label{propwindow}", body)
    body = re.sub(r"\\label\{propwindow\}(\s*\\end\{center\})", r"\1", body)
    # historywindow label hangs after an image: move it to its subsection
    body = body.replace(r"\label{historywindow}", "")
    body = re.sub(r"(\\subsection\{Changing the history: Undo and Redo\})",
                  r"\1 \\label{historywindow}", body)
    # hideexport is a second label on the Export heading
    body = body.replace(r"\label{hideexport}", "")
    body = body.replace(r"\ref{hideexport}", r"\ref{export}")
    # scripteditor label sits inside a center environment
    body = body.replace(r"\begin{center} \label{scripteditor}", r"\label{scripteditor}\begin{center}")

    # appendix marker, picked up by tex2md.lua
    body = body.replace(r"\begin{appendix}", "\\begin{appendixstart}\\end{appendixstart}")
    body = body.replace(r"\end{appendix}", "")

    # help text included verbatim
    body = body.replace(r"\lstinputlisting{help.tex}",
                        "\\begin{verbatim}\n" + open(HELP, encoding="utf-8").read() + "\\end{verbatim}")
    # commands list: placeholder, spliced in after pandoc
    body = re.sub(r"\\begin\{itemize\}\s*\\input\{commands\.tex\}\s*\\end\{itemize\}",
                  "\nVYMCOMMANDSLIST\n", body)
    return body


def split_chapters(md, outdir):
    chapters, cur, fence = [], [], None
    for line in md.splitlines(keepends=True):
        m = re.match(r"^(```+|~~~+)", line)
        if m:
            fence = None if fence and line.startswith(fence) else (fence or m.group(1))
        if fence is None and line.startswith("# ") and cur:
            chapters.append(cur)
            cur = []
        cur.append(line)
    chapters.append(cur)
    os.makedirs(outdir, exist_ok=True)
    for i, ch in enumerate(chapters):
        title = re.sub(r"\{.*\}", "", ch[0][2:]).strip().lower()
        slug = re.sub(r"[^a-z0-9]+", "-", title).strip("-")
        stop = {"the", "of", "and", "to", "on", "a", "an", "x"}
        slug = "-".join([w for w in slug.split("-") if w not in stop][:3])
        name = os.path.join(outdir, "%02d-%s.md" % (i, slug))
        with open(name, "w", encoding="utf-8") as f:
            text = "".join(l if l.startswith("    ") else l.rstrip() + "\n" for l in ch)
            f.write(text.rstrip("\n") + "\n")
        print(name)


if __name__ == "__main__":
    src, outdir = sys.argv[1], sys.argv[2]
    texdir = os.path.dirname(os.path.abspath(src))
    HELP = os.path.join(texdir, "help.tex")
    tex = open(src, encoding="utf-8").read()
    body = "\\begin{document}\n" + preprocess(tex) + "\n\\end{document}\n"
    md = subprocess.run(
        ["pandoc", "-f", "latex", "-t", "markdown-smart", "--wrap=auto", "--columns=76",
         "--lua-filter", os.path.join(HERE, "tex2md.lua")],
        input=body, capture_output=True, text=True, check=True).stdout
    md = re.sub("\u27e6(.*?)\u27e7", lambda m: "[" + m.group(1) + "]{.kbd}", md, flags=re.S)
    # pandoc keeps a stray space from "{\\tt<newline>word}"
    md = re.sub(r"` *([^`\n]+?) *`", r"`\1`", md)
    md = md.replace("$\\sim$`", "`~")
    md = md.replace("these entries\\>", "these entries:")
    md = md.replace("VYMCOMMANDSLIST", commands_md(os.path.join(texdir, "commands.tex")).rstrip())
    split_chapters(md, outdir)
