-- Build-time Pandoc filter for the vym manual.
-- Renders the few vym specific Markdown conventions:
--
--   [Ctrl]{.kbd}        keyboard key
--   ::: hint ... :::    highlighted hint box
--   # Title {.appendix} first appendix chapter (LaTeX: \appendix)
--   → ← ↑ ↓             arrows, made safe for any LaTeX font
--   vym                 set in small caps in LaTeX, like the old \\vym macro
--
-- Works for LaTeX/PDF and HTML output; other formats get plain content.

local latex = FORMAT:match("latex") ~= nil
local html = FORMAT:match("html") ~= nil

local arrows = { ["→"] = "\\rightarrow", ["←"] = "\\leftarrow",
                 ["↑"] = "\\uparrow",    ["↓"] = "\\downarrow" }

local function raw(s) return pandoc.RawInline("latex", s) end

function Span(el)
  if not el.classes:includes("kbd") then return nil end
  local open, close
  if latex then
    open, close = raw("\\vymkey{"), raw("}")
  elseif html then
    open, close = pandoc.RawInline("html", "<kbd>"), pandoc.RawInline("html", "</kbd>")
  else
    open, close = pandoc.Str("["), pandoc.Str("]")
  end
  local out = pandoc.Inlines({ open })
  out:extend(el.content)
  out:insert(close)
  return out
end

function Div(el)
  if not el.classes:includes("hint") then return nil end
  local first = el.content[1]
  if not html and first and (first.t == "Para" or first.t == "Plain") then
    first.content:insert(1, pandoc.Space())
    first.content:insert(1, pandoc.Strong("Hint:"))
  end
  if latex then
    local out = pandoc.Blocks({ pandoc.RawBlock("latex", "\\begin{vymhint}") })
    out:extend(el.content)
    out:insert(pandoc.RawBlock("latex", "\\end{vymhint}"))
    return out
  end
  return el  -- HTML keeps <div class="hint">, style it with CSS
end

function Header(el)
  if latex and el.classes:includes("appendix") then
    return { pandoc.RawBlock("latex", "\\appendix"), el }
  end
end

function Str(el)
  if not latex then return nil end
  local word, rest = el.text:match("^(vym)([%.,:;!?%)]*)$")
  if word then
    return { raw("\\textsc{vym}" .. rest) }
  end
  local found = false
  for ch in pairs(arrows) do
    if el.text:find(ch, 1, true) then found = true end
  end
  if not found then return nil end
  local out, buf = pandoc.Inlines({}), ""
  for _, c in utf8.codes(el.text) do
    local ch = utf8.char(c)
    if arrows[ch] then
      if buf ~= "" then out:insert(pandoc.Str(buf)); buf = "" end
      out:insert(raw("$" .. arrows[ch] .. "$"))
    else
      buf = buf .. ch
    end
  end
  if buf ~= "" then out:insert(pandoc.Str(buf)) end
  return out
end
