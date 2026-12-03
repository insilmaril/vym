Release notes VYM - View Your Mind
==================================


The lists below shows main changes between the current 3.1 version of vym and
the previous official release 3.0

Main new features in 3.1
------------------------
 * Clone branches
    - Shift-C or "Add XLinked Clone" in the context menu for adding
      branches creates a clone of the selected branch.
    - The clone inherits most of the properties of the original branch,
      including flags and background color, but no notes or scripts.
      The clone is inserted as a child of the original branch, both
      clone and original have a "chain" flag set and are connected by an
      xlink (dashed line). 
    - Clones of clones are not possible
    - Only tasks from original branch are shown in task editor
    - The clone can be moved to another position in the
      map, but the connection to the original branch is maintained. The
      connection can be removed by deleting one end of the xlink or the
      xlink itself.

 * Execute system commands in scripts
    - New scripting command `execute(command, background, args)`. It
      returns an object with `exitCode` and `output` of the command
    - For security reasons this is disabled by default. It can be
      enabled in the Settings menu with "Allow scripts to execute
      system commands"
    - Running commands in the background is not supported yet
 
 * Scripts can be added to a branch similar to a note. A new system flag
   marks branches with a script: clicking the flag runs the script,
   Shift-clicking opens it in the new "Branch" tab of the script editor.
   There the script can be edited, run and deleted; all changes are part
   of the undo history. New scripting commands: `setScript`,
   `getScript`, `hasScript` and `runScript`

 * Get title from Youtube Url using oembed: When a Youtube Url is set
   for a branch, the heading is set to "YT: " followed by the title of
   the video (still experimental)

 * Import of Microsoft OneNote notebooks (.onepkg) and sections (.one)
   via File → Import → OneNote or the script command
   `vym.importOneNote()` (still experimental): sections, section groups,
   pages and subpages become branches, page content becomes rich text
   notes including lists and tables, images become vym images. Drawings
   are skipped for now

 * The manual is also available in Markdown format and can be built
   as PDF and HTML using Pandoc (see doc/manual/README.md)

 * Slovenian translation by Matjaž Jeran

vym 3.1 also includes all bugfixes of the 3.0.x versions, see
release-notes-3.0.md for details.

Feel free to report any bugs or feature requests on
[https://github.com/insilmaril/vym/issues](https://github.com/insilmaril/vym/issues)

Thanks for using vym!

Uwe Drechsel - December 2026

## Unreleased
### Features
 * [#234](https://github.com/insilmaril/vym/issues/234) Import of
   Microsoft OneNote notebooks (.onepkg) and sections (.one), still
   experimental: sections, section groups, pages and subpages become
   branches, page content becomes notes
 * [#236](https://github.com/insilmaril/vym/issues/236) OneNote import:
   notes are rich text with formatting, bullet and numbered lists and
   tables, images become vym images. New script command
   vym.importOneNote()
 * [#237](https://github.com/insilmaril/vym/issues/237) OneNote import:
   verified formatted text and numbered lists, empty lines and black
   text in notes fixed, pages with drawings are imported, drawings are
   skipped (see #238)
 * Slovenian translation by Matjaž Jeran
 * Markdown version of the manual with Pandoc build for PDF and HTML

### Bugfixes
 * Temporary directories of imports are removed again after import
 * [#230](https://github.com/insilmaril/vym/issues/230) Input text box keeps growing with every new entry
 * Selection boxes are updated immediately when changing their colors

## Version 3.0.502
### Features
 * [#221](https://github.com/insilmaril/vym/issues/221) The list of
   keyboard shortcuts in the Help menu can be searched now: While typing
   in the search field, only the lines containing the text are shown,
   "Clear" shows the full list again
 * [#222](https://github.com/insilmaril/vym/issues/222) The exports in
   the File menu are sorted alphabetically now. The text based exports
   are collected in a new submenu "Text", where "Text (ASCII)" is called
   "Plaintext" and "Text with tasks" is called "Plaintext with tasks"
   now. The exports for project planning, OrgMode and Taskjuggler, are
   collected in a new submenu "Projects"
 * [#220](https://github.com/insilmaril/vym/issues/220) Clicking a
   system flag of a branch which is not selected yet no longer just
   selects the branch, but also triggers the related action, e.g.
   opening an URL or running a script. Clicking the flag of a scrolled
   branch now unscrolls it
 * [#214](https://github.com/insilmaril/vym/issues/214) Scripts can be
   embedded into a branch, similar to a note. A new system flag marks
   branches with a script: clicking the flag runs the script,
   Shift-clicking opens it in the new "Branch" tab of the script editor.
   There the script can be edited, run and deleted; all changes are part
   of the undo history. New scripting commands: `setScript`,
   `getScript`, `hasScript` and `runScript`
 * [#219](https://github.com/insilmaril/vym/issues/219) New action in
   the Format menu of the TextEditors to remove the background colors of
   the selected text, e.g. to clean up text pasted from web pages
 * [#157](https://github.com/insilmaril/vym/issues/157) New dialog to
   set the parameters of the selection box: border width, border color
   and background color. Both colors can be set including their opacity

### Bugfixes
 * When moving branches to a target, the view no longer scrolls to the
   destination and back, but stays at the branch which is selected
   afterwards near the original position. A scrolled destination is no
   longer temporary unscrolled while moving
 * Clicking the system flag "Hide object in exported maps" toggles the
   setting again, the flag name was compared without its "system-"
   prefix before
 * Selecting the map background color no longer creates an undo step for
   every color touched while the color dialog is open, but only one for
   the finally accepted color. Cancelling now also restores an existing
   background image, which previously was removed by the preview

