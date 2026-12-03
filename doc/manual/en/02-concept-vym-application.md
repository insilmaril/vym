# The Concept of the vym application

## The Mainwindow and its satellites {#satellite}

vym comes with several windows, the central one is called *mainwindow*. It
contains one or more tabs, each of these tabs has a *mapeditor* and
optionally a *tree editor*, representing a different view of the same data:

![](images/mainwindow.png)

The (currently visible) main areas of the mainwindow are the *tree editor*
to the left and the *mapeditor* to the right. Note that both editors
represent the same data and share their selection: Both show the *heading*
"Get valentine surprise".

More windows, each having a special purpose, can be opened and arranged
around or even in the mainwindow. These extra windows are called
*satellites*[^1]. The next image below shows the *mainwindow* together with
the *history window*. The mainwindow itself currently has three parts:
*treeeditor*, *mapeditor* and at the bottom the *noteeditor*

![](images/windows.png)

Most of the time you will work in the *mapeditor* by just adding new
branches, moving around and reordering them. The various ways to do this
will be explained in [Mapeditor](#mapeditor). You can store additional
information e.g. the content of a email easily in a *branch*: Just type or
copy&paste it into the *noteeditor*. Working with notes is explained in
[Noteeditor](#noteeditor)

Here is a list of the available satellite windows, the *dockable* feature is
explained in next section [Dockable windows](#dockable):

-   Branch Property Window (see section [Properties of an
    object](#propwindow))

-   ![](icons/edit-find.pdf){width="0.5cm"} Find window to search for text
    (dockable)

-   ![](../icons/headingeditor.png){width="0.5cm"} Heading editor (dockable,
    features are the same as in the noteeditor, see section
    [Noteeditor](#noteeditor))

-   ![](../icons/history.png){width="0.5cm"} Historywindow (see section
    [Changing the history: Undo and Redo](#historywindow))

-   ![](images/flags/system/note.png){width="0.5cm"} Noteeditor (dockable,
    see section [Noteeditor](#noteeditor))

-   ![](../icons/scripteditor.png){width="0.5cm"} Scripteditor (dockable,
    see section [Overview](#scripteditor))

-   ![](../icons/slideeditor.png){width="0.5cm"} Slideeditor (dockable, see
    section [Slideeditor - presentations](#slideeditor))

-   ![](../icons/taskeditor.png){width="0.5cm"} Taskeditor (dockable, see
    section [Task editor](#taskeditor))

Btw. all satellite windows can be opened by using the menu "View → Show →
*name of the window*" and with keyboard shortcuts, e.g. [CTRL+F]{.kbd} for the
Find window. Each satellite can be closed again by [CTRL+D]{.kbd}.

## Dockable windows {#dockable}

Beginning with vym 1.13.0 some of the windows may be docked and become a
part of an existing window. Or the other way round: Parts of a window may be
"undocked" and become their own independent windows or can be placed in a
different position within the mainwindow. Example: Toolbar above the map
with flags can be placed below or besides of the map, or even float
independantly.

## Toolbars

The toolbars in the mainwindows give quick access to many functions and also
display the state of selected objects in the map. For example a branch may
show certain *flags*, the corresponding flags are also set in the toolbar.

::: hint
Toolbars are *dockable* (see also section [Dockable windows](#dockable)):
You can reposition all toolbars by simply grabbing and dragging them with
the toolbar handle to a new position. For example you can move the
flags-toolbar from its original horizontal position on top of the mapeditor
to a vertical position on the right side. Or just insert it again at its
original position. Also hiding some of the toolbars is possible by
right-clicking on the toolbar handle.
:::

## Menus and Context menus

At the top of each window you will find the menubar. The options provided
there are similar to those you are probably used to from other applications.
Note that many (and even more) options are available via *context menus*.
Those are available if you right-click onto an object in a map (on Mac OS X
Command-Click).

## Maps

The *map* has one or more *mapcenters*. Each mapcenter has *branches*
radiating out from the centre just like the trunk of a tree. Each branch in
turn may have branches again.

![](images/branches.png)

We will call a branch directly connected to the mapcenter a *mainbranch*,
because it determines the position of all its child branches.

If you want to have more than one mapcenter, open the context menu by
right-clicking onto the background of a map and select "Add mapcenter". Or
just press [C]{.kbd}. The mapcenter and the branches all have a *heading*. This is
the text you see in the mapeditor. Usually it should just be one or a few
key words, so that one can easily keep track of the whole map. There are
several ways to quickly edit the heading, see [Modify the
heading](#editheading).

In the toolbar above the mapeditor you see various symbols.

![](images/default-flags.png)

These are called *flags* and can be used to mark branches in the *map*, e.g.
if something is important or questionable. There are also more flags set by
vym automatically to show additional information, e.g. when a note is
attached to a particular branch.

By default some of these flags are set exclusively e.g. when the "thumb-up"
flag is set, then the "thumb down" is reset and vice versa. You can change
this default behaviour in the settings menu (see [Settings
menu](#settings)).
