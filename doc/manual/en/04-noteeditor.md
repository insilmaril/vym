# Noteeditor

If you want to attach more text to a branch e.g. a complete email, a cooking
recipe, or the whole source code of a software project, you can use the
noteeditor. (The *Headingeditor* has the same features.)

![](images/noteeditor.png)

This editor displays text associated with a branch selected in the
mapeditor. The noteeditor shows different background colours depending on
whether text is associated with a selected branch.

## States

Before you can type or paste text into it, you have to select a branch in
the mapeditor. In the mapeditor a little "notepad" flag will appear next to
the heading of the branch, once you have entered some text in the
noteeditor. This is illustrated in the lower branch on the right hand side:

![](images/branches-flags.png)

## Import and export notes

The note is always saved automatically within the vym map itself.
Nevertheless sometimes it is nice to import a note from an external file or
write it. In the Note Editor use "File→  Import" and "File→  Export" to do
so.

## Edit and print note

Editing works like in any simple texteditor, including undo and redo
functions. You can delete the complete note by clicking the trashcan. Only
the note itself is printed by clicking the printer icon.

## RichText: Colours, paragraphs and formatted text

Notes and also the headings of branches can either use a default font or all
text attributes availabe in RichText, like bold, italic, colors, etc. To
enable the latter, click the RichText button:

![](icons/formatrichtext.pdf){width="0.5cm"}

## Fonts and how to switch them quickly

If you just want to do quick notes and don’t need fully formatted RichText
as mentioned above, you still can select either a fixed font width font or a
variable width font by clicking

![](../icons/formatfixedfont.png){width="0.5cm"}

The fixed font is usually used for emails, source code etc. while the
variable font is used for simple notes, where one doesn’t need fixed
character widths.

In the Settings menu both fonts can be set. The default font can also be
toggled between the fixed and variable font by selecting or deselecting the
"fixed font is default" menu item.

::: hint
Additionally to the default fonts any font installed on your system can be
used. Please note, that the chosen font also will be used for HTML exports,
so if your VYM mind map should be exported to a web page you should only use
fonts which are available generally.
:::

## Find text

The noteeditor itself has no Find function, use Find in the mapeditor, which
will also display occurences of text in notes (see [Find
Function](#findwindow)).

## Paste text into note editor

Often you will paste text into the editor from another application e.g. an
email.
