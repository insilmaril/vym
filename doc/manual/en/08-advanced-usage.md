# Advanced usage

## Quickly sorting branches or postponing actions {#targets}

Sometimes it’s very handy to have a small number of shortcuts to quickly
select a certain branch or move something somewhere and proceed with next
item. This can be used for quick sorting to a number of destination. For
example if used in timeplanning, you could quickly move something to "next
tuesday". The destinations are called *targets* and are marked with

![](images/flag-target.png){width="0.5cm"}

The target flag is toggled with [T]{.kbd}. If you want to "Goto" a target, press
[G]{.kbd}. Similar if you want to "Move" a branch, press [M]{.kbd}. A context menu will
open and lets you select the target.

## Properties of an object {#propwindow}

For any branch you can open a satellite window (see [The Mainwindow and its
satellites](#satellite)): the *property window*:

![](images/propwindow.png){width="8cm"}

### Frame {#frame .unnumbered}

sets the appearance of the frame of a branch. Currently there are

-   No frame

-   Rectangle

-   Ellipse

-   Cloud

The "Include Children" checkmark is used to, well, include the children of
the branch. "Padding" sets the distance between both neighbouring branches
and frame and also the frame and branch itself. The "width" sets the
thickness of the frame.

Two colors can be assigned to background of the frame and frame itself.

### Layout {#layout .unnumbered}

The images belonging to a branch can use different layouts, e.g. floating
freely alongside or being included *within* the branch. For details and
illustration see [Associating images with a branch](#incimg)).

### Link {#link .unnumbered}

The advantage of hiding a link, which is the connection between a branch (or
image) and its parent, is to make the branch itself appear a mapcenter of
its own. Details are in [Hide links of unselected objects](#hidelink)).

## Changing the history: Undo and Redo {#historywindow}

vym keeps track of all changes done in a map. The default number of changes
which can be undone is 75. The complete history can be seen in the
*historywindow*:

![](images/historywindow.png)

A single step back be undone or redone with [CTRL-Z]{.kbd} or [CTRL-Y]{.kbd}, or by
using the buttons in the toolbar or the *historywindow*. Inside the
*historywindow*, you can click on a line to unwind all actions done until
that point in time – or redo all changes by clicking on the last line.

::: hint
You can "paste from the past": Go back in time by e.g. with [CTRL-Z]{.kbd}, then
copy to clipboard by pressing [CTRL-C]{.kbd}.

Now do all actions again, e.g. by [CTRL-Y]{.kbd} or clicking on the last action in
*historywindow*. Now paste from the past with [CTRL-V]{.kbd}.
:::

## Macros

Each function key [F1]{.kbd} to [F12]{.kbd} holds a macro, which is executed on the
current selection if the key is pressed. The default macros change the
colour of a subtree or set the frame of a branch:

![](images/macros.png){width="8cm"}

Each macro is a vym script, which is executed when the associated key is
pressed. The default location of the scripts can be changed in the Settings
menu. More information on using scripts in vym is found in
appendix [Scripts](#scripts).

## Bookmarks

### Open new tabs instead of new windows {#open-new-tabs-instead-of-new-windows .unnumbered}

If you use konqueror as your browser, vym will remember the konqueror
session which was opened first by vym. You can also press [Ctrl]{.kbd} and click
to open the link in a new tab.

vym can also open a new tab in Mozilla or Firefox using the remote
command[^8] of these browsers.

### Drag and Drop {#drag-and-drop .unnumbered}

If you want to keep bookmarks in a map, select a branch where you want to
add the bookmark, then simply drag the URL from your browser to the map.
Also you could use an existing heading as URL: Right click onto the branch
and select "Use heading for URL".

### Directly access bookmark lists of a browser {#directly-access-bookmark-lists-of-a-browser .unnumbered}

Please see the sections [Import](#import) and [Export](#export) about Import
and Export filters.

## Associating images with a branch {#incimg}

The default setting for an image is for it to float "freely". Images can be
positioned anywhere on the canvas, but may end up in the same place as other
parts of the map obscuring that part of the map.

The solution is to insert or include them "into" a branch. This can be done
via the property window (see [Properties of an object](#propwindow)):

-   Include images horizontally

-   Include images vertically

The image is still positioned relative to its parent branch, but the heading
and border of the branch frame adapt to the floating image, see below:
![](images/includeImages.png)

## Modifier Modes

The modifier mode can be selected in the toolbar

![](images/modmodes.png){width="3cm"}

or also using the adjacent keys [L]{.kbd}, [K]{.kbd} and [L]{.kbd}. The selected mode
influences mouse behaviour when the [Shift]{.kbd}-modifier is used:

-   Multiple selection: Press Shift and click to select multiple objects

-   Colorpicker: Pick from another branch and apply to currently selected
    branch

-   XLink: Draw a connecting XLink between two branches. See also
    [XLinks](#xlinks)

-   Move object: Move an object, but when releasing it over another one, do
    not relink. (Useful for positioning branches in other branches for
    presentations.)

-   Move view: Only move view without selecting an object

## Hide links of unselected objects {#hidelink}

Sometimes it would be useful to position a branch freely, just like a
mainbranch or an image. This is possible for all branches, you can use a
mainbranch and hide its connecting link to the mapcenter or hide the link
between a child branch and its parent. This can be used e.g. for legends or
a collection of vymLinks pointing to other maps:

![](images/hiddenlink.png){width="9cm"}

To hide the link between a branch and its parent open the [Properties of an
object](#propwindow) and check "Hide link if object is not selected" on
"Link" tab.

## XLinks

So far all the data in the vym map has been treelike. Using xLinks
("crosslinks") you can link one branch to any other, just like attaching a
rope between two branches in a real tree. This is especially useful in
complex maps, where you want to have crossreferences which can not be
displayed on the same visible area of the *mapeditor* window. The following
example map still fits on one screen, but shows how data can be crosslinked.
In the graphics there is a link from a task (prepare a presentation) to
general information:

![](images/xlink-control.png)

Note that a xLink which points to a branch, that is not visible (because it
is scrolled), is just shown as a little horizontal arrow. In the image above
have a look at the "Screenshot" branch.

### Create a xLink {#create-a-xlink .unnumbered}

Choose the link mode from the modifier toolbar (by clicking the toolbar icon
or pressing [L]{.kbd}). Select the branch, where the xLink should start. Press the
modifier key [Shift]{.kbd} drag the mouse pointer to the branch where the link
should end. (The link is drawn to follow the mouse pointer). When you
release the mouse over a branch the xLink becomes permanent.

### Modify or delete a xLink {#modify-or-delete-a-xlink .unnumbered}

First select the link, either in the tree editor or by clicking the xLink
itself in the mapeditor. A dialogue opens, where you can set colour, width
and also delete the xLink.

You can also move the control points of the link to change the curve and
change the appearance of the xlink by right clicking on one of the control
points:

![](images/xlink-property.png){width="6cm"}

### Follow a xLink {#follow-a-xlink .unnumbered}

In a complex vym map it sometimes comes in handy to be able to jump to the
other end of a xLink. There are several ways to do so:

If the current branch has exactly one outgoing xLink and no other reference
(Url or vymLink), the linked branch will be selected. If multiple xLinks or
other references are available, a popup menu will ask you to select the
reference.

## Adding and removing branches

The context menu of a branch shows some more ways to add and delete data
e.g. you can delete a branch while keeping its children. The children become
linked to the parent of the previously removed branch. Similar branches can
be inserted into existing maps. For keyboard shortcuts also have a look at
the context menu.

## Adding a whole map or a part of a map

Select a branch where you want to add a previously saved map (`.vym`)or a
part of a map (`.vyp`) , then open the context menu and choose *Add → Add
Map (Insert)*. For the import you can choose between *Add Map (Insert)* and
*Add Map (Replace)*: The imported data will be added after the selected
branch.
