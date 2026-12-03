# Scripts

## Overview

vym is fully scriptable. Beginning with version 3.0.0 the scripting engine
is based on QJSEngine, which is a JavaScript engine. Scripts are internally
used for

-   Undo and Redo

-   Macros on function keys

-   Slideshow

Older versions of vym in addition to QJSEngine used the Ruby scripting
engine. This is still available in vym, the commands are on Linux accessible
via DBUS. The Ruby engine is not available on Windows and MacOS.

The scripts within vym are edited using the *script editor*:
[]{#scripteditor}

![](images/scripteditor.png){width="13cm"}

Open the scripteditor by pressing [Alt + S]{.kbd} or from the *View*-menu. The
output of of scripts cans be seen in the script output window with [Alt +
Shift + S]{.kbd}

## Example scripts {#examplescripts}

A set of example scripts is installed together with vym, see the
installation directory and the subfolder `demos/scripts/` and the macros in
the macro tab of the script editor.

### Macro to create a rounded rectangle frame

    //! Helper function to toggle frame background color of a whole subtree

    function toggle_frame_subtree(color, msg)
    {
        map = vym.currentMap();
        branches = map.selectedBranches();
        for (b of branches) {
            // Make sure changes are saved
            b.setFrameAutoDesign(false, false);
            if (b.getFrameType(false) == "NoFrame" ) {
                b.setFrameType (false, "RoundedRectangle");
                b.setFrameBrushColor(false, color);
                vym.statusMessage(msg);
            } else {
                b.setFrameType (false, "NoFrame");
                vym.statusMessage("No frame for subtree");
            }
        }
    }

    //! Macro Ctrl+Shift+F1: Toggle subtree frame background light red
    function macro_ctrl_shift_f1()
    {
        toggle_frame_subtree ( "#ffb3b4", "Subtree frame background light red" );
    }

### Batch script to export all maps as images

This script can be used to export all maps in a directory automatically. If
the script is named `export-image.vys`, call vym with

    $ vym --quit --run export-image.vys *.vym

### Full scripting using ruby and DBUS (deprecated) {#dbus}

Nearly every action in vym can be controlled via DBUS (on Linux machines).
You can have several vym instances running at the same time, e.g. for
production and development. Before controlling one, you need to give it a
name, here "test" is used:

    vym -n test

You can now access vym via DBUS, if you have Qt installed, try
`qdbusviewer`. In the `scripts` directory, which is part of vym, you’ll
find the script `vym-ruby.rb`. This rubyscript provides two classes to
manage and control vym instances. A short script to set the heading of a
branch might be:

    #!/usr/bin/env ruby

    require "#{ENV['PWD']}/scripts/vym-ruby"

    vym_mgr=VymManager.new
    vym=Vym.new(vym_mgr.find('test') )

    vym.select "mc:0"
    vym.setHeading "This is a new heading!"

An full example how this is used is in the automated vym testing:

    test/vym-test.rb

## Executing external commands {#executecommand}

A script can run an external command on the system using the `execute`
command of a map:

    map = vym.currentMap();
    r = map.execute("ls", false, ["-l", "/tmp"]);
    vym.print("Exit code: " + r.exitCode);
    vym.print("Output: "    + r.output);

The parameters are the command to run, a boolean flag whether to run it in
the background, and an optional list of arguments. The command returns an
object with the fields `exitCode` (the exit code of the command) and
`output` (the combined standard output and standard error).

The background flag is **not implemented yet**: passing `true` does not run
the command, but returns a result with a non-zero `exitCode` and an `output`
explaining that background execution is not implemented yet.

::: hint
Executing external commands is a security risk: a malicious map or script
could run arbitrary commands with your privileges. For this reason the
feature is **disabled by default**. It can be enabled in the *Settings* menu
via *Allow scripts to execute external commands*. Only enable it for maps
and scripts you trust.
:::

## Available commands

Start vym with the "command" option to get a listing of available commands:

      vym --commands --quit

The currently available commands are:

-   `addBranch`: selection Branch, returns Void
    -   Parameter 1: Index of new branch (Int, optional)
-   `addBranchBefore`: selection Branch, returns Void
-   `addMapCenter`: selection Any, returns Void
    -   Parameter 1: Position x (Double)
    -   Parameter 2: Position y (Double)
-   `addMapInsert`: selection Any, returns Void
    -   Parameter 1: Filename of map to load (String)
    -   Parameter 2: Index where map is inserted (Int, optional)
    -   Parameter 3: Content filter (Int, optional)
-   `addMapReplace`: selection Branch, returns Void
    -   Parameter 1: Filename of map to load (String)
-   `addSlide`: selection Branch, returns Void
-   `addXLink`: selection BranchLike, returns Void
    -   Parameter 1: Begin of XLink (String)
    -   Parameter 2: End of XLink (String)
    -   Parameter 3: Width of XLink (Int, optional)
    -   Parameter 4: Color of XLink (Color, optional)
    -   Parameter 5: Penstyle of XLink (String, optional)
-   `branchCount`: selection Any, returns Int
-   `centerCount`: selection BranchLike, returns Int
-   `centerOnID`: selection Any, returns Void
    -   Parameter 1: UUID of object to center on (String)
-   `clearFlags`: selection BranchLike, returns Void
-   `colorBranch`: selection Branch, returns Void
    -   Parameter 1: New color (Color, optional)
-   `colorSubtree`: selection Branch, returns Void
    -   Parameter 1: New color (Color, optional)
-   `copy`: selection BranchOrImage, returns Void
-   `cut`: selection BranchOrImage, returns Void
-   `cycleTask`: selection BranchOrImage, returns Void
    -   Parameter 1: True, if cycling in reverse order (Bool, optional)
-   `depth`: selection BranchOrImage, returns Int
-   `exportMap`: selection Any, returns Bool
    -   Parameter 1: Format (AO, ASCII, CONFLUENCE, CSV, HTML, Image, Impress, Last, LaTeX, Markdown, OrgMode, PDF, SVG, XML) (String)
-   `getDestPath`: selection Any, returns String
-   `getFileDir`: selection Any, returns String
-   `getFileName`: selection Any, returns String
-   `getFrameType`: selection Branch, returns String
-   `getHeadingPlainText`: selection TreeItem, returns String
-   `getHeadingXML`: selection TreeItem, returns String
-   `getMapAuthor`: selection Any, returns String
-   `getMapComment`: selection Any, returns String
-   `getMapTitle`: selection Any, returns String
-   `getNotePlainText`: selection TreeItem, returns String
-   `getNoteXML`: selection TreeItem, returns String
-   `getSelectionString`: selection TreeItem, returns String
-   `getTaskPriorityDelta`: selection Branch, returns Int
-   `getTaskSleep`: selection Branch, returns String
-   `getTaskSleepDays`: selection Branch, returns Int
-   `getURL`: selection TreeItem, returns String
-   `getVymLink`: selection Branch, returns String
-   `getXLinkColor`: selection XLink, returns String
-   `getXLinkWidth`: selection XLink, returns Int
-   `getXLinkPenStyle`: selection XLink, returns String
-   `getXLinkStyleBegin`: selection XLink, returns String
-   `getXLinkStyleEnd`: selection XLink, returns String
-   `hasActiveFlag`: selection TreeItem, returns Bool
    -   Parameter 1: Name of flag (String)
-   `hasNote`: selection Branch, returns Bool
-   `hasRichTextNote`: selection Branch, returns Bool
-   `hasTask`: selection Branch, returns Bool
-   `importDir`: selection Branch, returns Void
    -   Parameter 1: Directory name to import (String)
-   `initIterator`: selection Branch, returns Bool
    -   Parameter 1: Name of iterator (String)
    -   Parameter 2: Flag to go deep levels first (Bool, optional)
-   `isScrolled`: selection Branch, returns Bool
-   `loadImage`: selection Branch, returns Void
    -   Parameter 1: Filename of image (String)
-   `loadNote`: selection Branch, returns Void
    -   Parameter 1: Filename of note (String)
-   `moveDown`: selection Branch, returns Void
-   `moveUp`: selection Branch, returns Void
-   `moveSlideDown`: selection Any, returns Void
-   `moveSlideUp`: selection Any, returns Void
-   `move`: selection BranchOrImage, returns Void
    -   Parameter 1: Position x (Double)
    -   Parameter 2: Position y (Double)
-   `moveRel`: selection BranchOrImage, returns Void
    -   Parameter 1: Position x (Double)
    -   Parameter 2: Position y (Double)
-   `nextIterator`: selection Branch, returns Bool
    -   Parameter 1: Name of iterator (String)
-   `nop`: selection Any, returns Void
-   `note2URLs`: selection Branch, returns Void
-   `parseVymText`: selection Branch, returns Bool
    -   Parameter 1: parse XML of VymText, e.g for Heading or VymNote (String)
-   `paste`: selection Branch, returns Void
-   `redo`: selection Any, returns Void
-   `relinkTo`: selection TreeItem, returns Bool
    -   Parameter 1: Selection string of parent (String)
    -   Parameter 2: Index position (Int)
    -   Parameter 3: Position x (Double, optional)
    -   Parameter 4: Position y (Double, optional)
-   `remove`: selection TreeItem, returns Void
-   `removeChildren`: selection Branch, returns Void
-   `removeKeepChildren`: selection Branch, returns Void
-   `removeSlide`: selection Any, returns Void
    -   Parameter 1: Index of slide to remove (Int)
-   `repeatLastCommand`: selection Any, returns Void
-   `saveImage`: selection Image, returns Void
    -   Parameter 1: Filename of image to save (String)
    -   Parameter 2: Format of image to save (String)
-   `saveNote`: selection Branch, returns Void
    -   Parameter 1: Filename of note to save (String)
-   `scroll`: selection Branch, returns Void
-   `select`: selection Any, returns Bool
    -   Parameter 1: Selection string (String)
-   `selectFirstBranch`: selection Branch, returns Bool
-   `selectFirstChildBranch`: selection Branch, returns Bool
-   `selectID`: selection Any, returns Bool
    -   Parameter 1: Unique ID (String)
-   `selectLastBranch`: selection Branch, returns Bool
-   `selectLastChildBranch`: selection Branch, returns Bool
-   `selectLastImage`: selection Branch, returns Bool
-   `selectLatestAdded`: selection Any, returns Bool
-   `selectParent`: selection Branch, returns Bool
-   `selectToggle`: selection BranchOrImage, returns Bool
-   `setFlagByName`: selection TreeItem, returns Void
    -   Parameter 1: Name of flag (String)
-   `setTaskPriorityDelta`: selection Branch, returns Void
    -   Parameter 1: Manually add value to priority of task (String)
-   `setTaskSleep`: selection Branch, returns Void
    -   Parameter 1: Days to sleep (String)
-   `setFrameIncludeChildren`: selection BranchOrImage, returns Void
    -   Parameter 1: Include or don't include children in frame (Bool)
-   `setFrameType`: selection BranchOrImage, returns Void
    -   Parameter 1: Type of frame (String)
-   `setFramePenColor`: selection BranchOrImage, returns Void
    -   Parameter 1: Color of frame border line (Color)
-   `setFrameBrushColor`: selection BranchOrImage, returns Void
    -   Parameter 1: Color of frame background (Color)
-   `setFramePadding`: selection BranchOrImage, returns Void
    -   Parameter 1: Padding around frame (Int)
-   `setFrameBorderWidth`: selection BranchOrImage, returns Void
    -   Parameter 1: Width of frame borderline (Int)
-   `setHeadingConfluencePageName`: selection Branch, returns Void
-   `setHeadingPlainText`: selection TreeItem, returns Void
    -   Parameter 1: New heading (String)
-   `setHideExport`: selection BranchOrImage, returns Void
    -   Parameter 1: Set if item should be visible in export (Bool)
-   `setIncludeImagesHorizontally`: selection Branch, returns Void
    -   Parameter 1: Set if images should be included horizontally in parent branch (Bool)
-   `setIncludeImagesVertically`: selection Branch, returns Void
    -   Parameter 1: Set if images should be included vertically in parent branch (Bool)
-   `setHideLinksUnselected`: selection BranchOrImage, returns Void
    -   Parameter 1: Set if links of items should be visible for unselected items (Bool)
-   `setMapAnimCurve`: selection Any, returns Void
    -   Parameter 1: EasingCurve used in animation in MapEditor (Int)
-   `setMapAuthor`: selection Any, returns Void
    -   Parameter 1:  (String)
-   `setMapAnimDuration`: selection Any, returns Void
    -   Parameter 1: Duration of animation in MapEditor in milliseconds (Int)
-   `setMapBackgroundColor`: selection Any, returns Void
    -   Parameter 1: Color of map background (Color)
-   `setMapComment`: selection Any, returns Void
    -   Parameter 1:  (String)
-   `setMapTitle`: selection Any, returns Void
    -   Parameter 1:  (String)
-   `setMapDefLinkColor`: selection Any, returns Void
    -   Parameter 1: Default color of links (Color)
-   `setMapLinkStyle`: selection Any, returns Void
    -   Parameter 1: Link style in map (String)
-   `setMapRotation`: selection Any, returns Void
    -   Parameter 1: Rotation of map (Double)
-   `setMapTitle`: selection Any, returns Void
    -   Parameter 1:  (String)
-   `setMapZoom`: selection Any, returns Void
    -   Parameter 1: Zoomfactor of map (Double)
-   `setNotePlainText`: selection Branch, returns Void
    -   Parameter 1: Note of branch (String)
-   `setScaleFactor`: selection Image, returns Void
    -   Parameter 1: Scale image by factor f (Double)
-   `setSelectionColor`: selection Any, returns Void
    -   Parameter 1: Color of selection box (Color)
-   `setTaskPriority`: selection Branch, returns Void
    -   Parameter 1: Priority of task (Int)
-   `setTaskSleep`: selection Branch, returns Bool
    -   Parameter 1: Sleep time of task (String)
-   `setURL`: selection TreeItem, returns Void
    -   Parameter 1: URL of TreeItem (String)
-   `setVymLink`: selection Branch, returns Void
    -   Parameter 1: Vymlink of branch (String)
-   `setXLinkColor`: selection XLink, returns Void
    -   Parameter 1: Color of xlink (String)
-   `setXLinkStyle`: selection XLink, returns Void
    -   Parameter 1: Style of xlink (String)
-   `setXLinkStyleBegin`: selection XLink, returns Void
    -   Parameter 1: Style of xlink begin (String)
-   `setXLinkStyleEnd`: selection XLink, returns Void
    -   Parameter 1: Style of xlink end (String)
-   `setXLinkWidth`: selection XLink, returns Void
    -   Parameter 1: Width of xlink (Int)
-   `sleep`: selection Any, returns Void
    -   Parameter 1: Sleep (seconds) (Int)
-   `sortChildren`: selection Branch, returns Void
    -   Parameter 1: Sort children of branch in revers order if set (Bool, optional)
-   `toggleFlagByUid`: selection Branch, returns Void
    -   Parameter 1: Uid of flag to toggle (String)
-   `toggleFlagByName`: selection Branch, returns Void
    -   Parameter 1: Name of flag to toggle (String)
-   `toggleFrameIncludeChildren`: selection Branch, returns Void
-   `toggleScroll`: selection Branch, returns Void
-   `toggleTarget`: selection Branch, returns Void
-   `toggleTask`: selection Branch, returns Void
-   `undo`: selection Any, returns Void
-   `unscroll`: selection Branch, returns Bool
-   `unscrollChildren`: selection Branch, returns Void
-   `unselectAll`: selection Any, returns Void
-   `unsetFlagByName`: selection Branch, returns Void
    -   Parameter 1: Name of flag to unset (String)
-   `clearConsole`: selection Any, returns Void
-   `currentMap`: selection Any, returns Void
-   `currentMapIndex`: selection Any, returns Void
-   `editHeading`: selection Branch, returns Void
-   `loadMap`: selection Any, returns Void
    -   Parameter 1: Path to map (String)
-   `mapCount`: selection Any, returns Void
-   `selectMap`: selection Any, returns Void
    -   Parameter 1: Index of map (Int)
-   `selectQuickColor`: selection Any, returns Void
    -   Parameter 1: Index of quick color [0..6] (Int)
-   `currentColor`: selection Any, returns Void
-   `toggleTreeEditor`: selection Any, returns Void
-   `version`: selection Any, returns Void
