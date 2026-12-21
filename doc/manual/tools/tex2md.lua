-- Conversion-time filter used by tex2md.py (LaTeX -> Markdown).
-- Not needed for building the manual.

local titles = {}      -- id -> title inlines of the enclosing section
local mark_appendix = false

local function clean_attr(attr)
  attr.attributes["label"] = nil
  return attr
end

-- pass 1: unwrap layout-only divs, mark appendix, collect anchors
local pass1 = {
  Div = function(el)
    if el.classes:includes("appendixstart") then
      mark_appendix = true
      return {}
    end
    if el.classes:includes("center") then
      return el.content
    end
  end,
  Header = function(el)
    el.attr = clean_attr(el.attr)
    if mark_appendix and el.level == 1 then
      el.classes:insert("appendix")
      mark_appendix = false
    end
    return el
  end,
  Image = function(el)
    el.caption = {}
    el.attributes["width"] = (el.attributes["width"] == "\\maximgwidth") and nil
                             or el.attributes["width"]
    return el
  end,
  Span = function(el)
    el.attr = clean_attr(el.attr)
    return el
  end,
}

local function collect(doc)
  local current
  doc:walk({
    Header = function(h)
      current = h.content
      if h.identifier ~= "" then titles[h.identifier] = h.content end
    end,
  })
  -- anchors that are not headers: map to the preceding header
  for _, blk in ipairs(doc.blocks) do
    if blk.t == "Header" then current = blk.content end
    pandoc.walk_block(blk, {
      Span = function(s)
        if s.identifier ~= "" and not titles[s.identifier] then
          titles[s.identifier] = current
        end
      end,
    })
  end
end

local pass2 = {
  Link = function(el)
    if el.attributes["reference-type"] then
      local id = el.attributes["reference"]
      el.attributes["reference-type"] = nil
      el.attributes["reference"] = nil
      local t = titles[id]
      if t then
        el.content = t
      else
        io.stderr:write("tex2md: unresolved reference " .. id .. "\n")
      end
      return el
    end
  end,
}

function Pandoc(doc)
  doc = doc:walk(pass1)
  collect(doc)
  return doc:walk(pass2)
end
