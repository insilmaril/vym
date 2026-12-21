# Mapeditor

## Start a new map

After vym is started you will see the *mainwindow* with two parts: the
*mapeditor* and the *tree editor*. Usually you will work in both windows,
but at the moment we will just need the mapeditor.

Select the mapcenter "New map" in the middle of the mapeditor by
left-clicking with the mouse. It will be highlighted yellow to show that is
selected. There are several ways to add a new branch to the center:

-   Using the mouse: Open the context menu by clicking with the right mouse
    button (CTRL-Click on Mac) onto the mapcenter and choose Add → Add
    branch as child

-   Press [Ins]{.kbd} or [A]{.kbd}

A new branch will appear and you will be able to type the heading of the
branch. Finish adding the new branch by pressing [Enter]{.kbd}.

Sometimes it comes in handy to be able to add a new branch above or below
the current one.

-   Use [Shift-A]{.kbd} to add a branch above the selected one or...

-   [Ctrl-A]{.kbd} to add one below.

It is also possible to add a branch in such a way, that the current
selection becomes the child of the new branch, which is like inserting it
*before* the selection. This can be done using the context menu.

::: hint
To delete a branch press [CTRL-X]{.kbd}. If enabled in the Settings menu (see
[Settings menu](#settings)), you can also use the [Del]{.kbd} key.
:::

## Navigate through a map

### Select branches {#select-branches .unnumbered}

To select branches you can use the left button of your mouse or also the
arrow keys. Depending on the *orientation* of a branch tap [←]{.kbd} or [→]{.kbd} to
move nearer to the mapcenter or deeper down into the subtree You can also
use [Home]{.kbd} and [End]{.kbd} to select the first and last branch.

You can also select branches in the *tree editor*. Once this editor is
active, you can also use [↑]{.kbd} and [↓]{.kbd}, which have a slightly different
meaning than in mapeditor: don’t forget to click back into mapeditor to
continue working there.

There is also a *selection history:* Use [CTRL-I]{.kbd} and [CTRL-O]{.kbd} to go back to
previous or later selections.

### Panning the view of a map {#panning-the-view-of-a-map .unnumbered}

While adding more and more branches the size of the map may become larger
than the mapeditor window. You can use the scrollbars on the right and the
bottom of your mapeditor window to scroll the view up or down or left or
right. It is easier to just scroll using the left mouse button: Click
anywhere on the *canvas* itself. Choose an empty space somewhere between the
branches. The mouse pointer will change from an arrow to a hand, now move or
drag the visible map to show the desired part.

If you select branches using the arrow keys, the map will scroll to ensure
that the selected branch is always visible.

### Zooming the view of a map {#zooming-the-view-of-a-map .unnumbered}

Working with huge maps, the *zoom*-function comes in handy: You can use

-   from the menu: View → Zoom in, View → Zoom out, View → reset Zoom.

-   the toolbar buttons

    ![](images/zoom-buttons.png){width="3cm"}

Clicking the crossed magnifying lens icon will reset the zoomed view to its
original size. The keyboard shortcuts for zooming are [+]{.kbd} and [-]{.kbd}. [,]{.kbd}
resets the zoom and [.]{.kbd} centers view on selection.

Alternatively you can *zoom using the mouse*: Press [CTRL]{.kbd} while using the
scrollwheel. With [CTRL]{.kbd} and middle-mouse you reset the zoom.

### Find Function {#findwindow .unnumbered}

Choose Edit → Find or just press [CTRL+F]{.kbd} to open the Findi Window. The
image below shows the Find Window above the noteeditor and the mapeditor:

![](images/find-window.png)

The text you enter here will be searched in all the branch headings and also
in the associated notes. Just click on one of the results shown to select
the found heading or an occurance in a note. In above example we searched
for "opensuse", which had a number of occurences in this map, e.g. in the
note of "HowTo check into in editors on Factory" branch.

Press [CTRL+F]{.kbd} again to hide the widget once it’s no longer needed. Or you
could also undock it (see [Dockable windows](#dockable)).

### Keep the overview – scroll a part of the map {#keep-the-overview-scroll-a-part-of-the-map .unnumbered}

A very big subtree of a map e.g. a branch with hundreds of child branches
would make it very hard to keep an overview over the whole map. You can hide
all the children of a branch by *scrolling* it – in other software also
called *folding*. Think of the whole subtree as painted onto a broadsheet
newspaper. You can scroll or fold the paper to a small roll, leaving just
the headline visible.

To scroll or unscroll a branch and its children,

-   press the [S]{.kbd}

-   press the middle-mouse button or

-   choose the scroll icon from the toolbar.

If you select parts of a scrolled branch e.g. using the find function or by
using the arrow-keys, it will unscroll temporary. This is shown as a scroll
with a little hour glass. If the temporary unscrolled part is no longer
needed, it will be hidden again automatically. It is also possible to
unscroll all branches using "Edit→ Unscroll all scrolled branches".

You can also hide parts of the map while exporting it e.g. to a webpage or a
presentation, see [Export](#export) for details.

## Modify and move branches

### Modify the heading {#editheading .unnumbered}

You can edit the heading by selecting the branch and then

-   pressing [Enter]{.kbd}

-   double-clicking with left mouse.

Just type the new heading (or edit the old one) and press [Enter]{.kbd}. You can
also open the *heading editor* by pressing [E]{.kbd} or clicking

![](images/headingeditor.png)

in the toolbar. The *heading editor* allows you to enter richtext, just like
the *note editor* does for notes (see section [Noteeditor](#noteeditor)).

### Move a branch {#move-a-branch .unnumbered}

The easiest way to move a branch is to select it with left-mouse and drag it
to the destination while keeping the mouse button pressed. Depending on the
branch it will be

-   moved to the destination or

-   *linked* to a new *parent* (mapcenter or branch)

If you drag the branch over another one or over the mapcenter, you will
notice that the link connecting it to the old parent will be changed to lead
to the new parent which is now under your mousepointer. If you release the
button now, the branch will be relinked.

If you release the button in the middle of nowhere, the result will depend
on the type of branch you are releasing:

-   A mainbranch is directly connected to the mapcenter. It will stay on its
    new position.

-   An ordinary branch will "snap" back to its original position [^2].

Thus you can easily rearrange the layout of the mainbranches to avoid
overlapping of their subtrees. There is another convenient way to move
branches, especially if you want to *reorder* a subtree: You can move a
branch up or down in a subtree by

-   pressing [↑]{.kbd} and [↓]{.kbd}

-   selecting Edit → Move branch

-   clicking on the toolbar buttons:

![](images/move-buttons.png){width="1.5cm"}

There is yet another way to move branches: If you press [Shift]{.kbd} or [Ctrl]{.kbd}
while moving with the mouse, the branch will be added above or below the one
the mouse pointer is over. This can also be used to reorder branches in a
map.

Another special way to move or select branches are *targets*, see [Quickly
sorting branches or postponing actions](#targets). Branches with targets use
this flag:

![](images/flag-target.png){width="0.5cm"}

## Colours and Images - Using the right side of your brain

### Change colour of a heading {#change-colour-of-a-heading .unnumbered}

You can also use colours to add more information to a map, e.g. use red,
green and more colours to prioritize tasks. Again you can

-   use the menu and choose e.g Format → Set Color

-   use the toolbar

    ![](images/color-buttons.png){width="3cm"}

The first button (black in the graphic above) shows the current colour.
Clicking on it let’s you choose another colour. You can also "pick" another
colour by selecting a branch with the desired colour and using the "pick
colour" button. Both of the icons showing a palette actually apply the
current colour to the selected branch. While the first one just colours the
heading of the selection, the last one also colours all the children of the
selected branch.

A very useful function is the *pick color modifier* of the mouse: Select the
branch which should get the new colour, then press [Shift]{.kbd} and simultanously
click with left-mouse on another branch to copy its colour to the currently
selected subtree. If you only want to color the branch, not the whole
subtree, press [Shift]{.kbd}+[Ctrl]{.kbd} simultanously.

### Use flags {#use-flags .unnumbered}

vym provides various flags. They are usually displayed in the toolbar on top
of the mapeditor window. (Note: Like all toolbars you can also move them to
the left or the right side of the window or even detach them. Just grab the
very left "dotted" part of the toolbar with your left-mouse button.)

![](images/default-flags.png)

If you have a branch selected, you can set any number of flags by clicking
them in the toolbar. The toolbar buttons change their state and always
reflect the flags set in the selected branch. So, to remove a flag from a
branch, select the branch and then click the highlighted flag on the
toolbar.

vym uses three kinds of flags:

-   *System Flags* are set by vym to indicate e.g. that there is additional
    information in a note (more on this in [Noteeditor](#noteeditor)) or
    that there is a task associated (see the [Task editor](#taskeditor))

-   *Standard Flags*

-   *User Flags*

Standard flags can be toggled by clicking in the toolbar

![](images/default-flags.png)

User flags are similar, but can be added to their own toolbar when clicking
the edit icon

### Images {#images .unnumbered}

The easiest way to add an image to a branch is by dragging it e.g. from a
webbrowser to the mapeditor while a branch is selected there.

You can also add an image to a branch by opening the context menu of the
branch. Right click the selected branch, choose "Add Image". A dialog window
enables you choose the image to load. [^3] While an image is selected in the
dialog, a preview of the image is displayed. It is also possible to select
multiple images.

You can position the image anywhere you want, just drag it with left mouse.
To relink it to another branch, press [Shift]{.kbd} while moving it. To delete it,
press [Del]{.kbd}.

If you right-click onto an image, a context menu will open which let’s you
first choose one of several image formats. Then a file dialog opens to save
the image.

::: hint
This is used to "export" the image as separate file. As part of the map it
always will be saved anyway in the map itself! You can also cut and copy
images.
:::

Note that it is not possible to add objects to an image, which would make
working with the map much more complex if e.g. images could be linked to
images.

The option "**Use for export**" controls the output of exports e.g. to HTML:
If set to no, the image won’t appear in the *text* part of the output. This
is useful for large images or if images are used as a kind of frame e.g. the
famous cloud symbol around a part of the map. Those shouldn’t appear in the
middle of the text.

Resizing images has been added to /vym in version 1.13.20. Later versions
will include more functionality like changing its z-value (put it into
background) etc.

### Frames {#frames .unnumbered}

Various types of frame can be added to a branch in the *property window*
(see [Properties of an object](#propwindow)), e.g. ellipses, rectangle and
cloud. The frames can optionally also include the children of the the framed
branch, thus allowing even to "put boxes of contents into other boxes".
Alternatively, you can use use images as frames:

![](images/frames.png)

## Design of map background and connecting links

The design of the background of a map and also of the links connecting
various parts of the map can be changed by

-   Selecting Format from the menu

-   Right clicking on the canvas, which will open a context menu

### Background  {#background .unnumbered}

The colour is set (and also displayed) as "Set background colour".
Alternativily you can set a background image, though this is not recommended
in general. Working on the map becomes slow and the image currently cannot
be positioned freely.

### Link colour {#link-colour .unnumbered}

Links connecting branches can be coloured in one of two ways:

-   use the same colour for the heading and for the branch link line.

-   use *one* colour for all links and choose different colours for the
    branch headings text. The default colour for branch link lines is blue.

The latter can be set with "Set link colour". Check or uncheck the "Use
colour of heading for link" option to toggle between the two designs for
your map.

### Link style {#link-style .unnumbered}

vym offers four different styles for the appearences of links:

-   Line

-   Parabel

-   Thick Line

-   Thick Parabel

The "thick" styles only apply to links starting at the mapcenter, link lines
for the rest of the map are always painted "thin".

## Links to other documents and webpages

vym supports two kind of external links:

-   Documents, viewed with an external webbrowser. Examples are `.pdf` and
    `.html` files. References are called *URLs* and marked with the globe
    flag:

    ![](images/flag-url.png){width="0.5cm"}

-   vym maps, viewed in vym itself. References are called a *vymlinks* and
    marked with the vym flag:

    ![](images/flag-vymlink.png){width="0.5cm"}

### How to create an URL

Use one of the following:

-   Drag and drop URL from a webbrowser

-   Use the "URLs and vymlinks toolbar:

    ![](images/flag-urlnew.png){width="0.5cm"}

-   Keyboard shortcut: Press [U]{.kbd} or right-click onto a branch to open the
    contextmenu then choose "References→ Edit URL". If you want to use a
    file dialog to conveniently choose a local file you can use [U]{.kbd}. Also
    drag and drop from a browser can be used to create a new branch with an
    URL.

-   Context menu: Right click onto branch, in the context menu there is also
    an option to open all URLs found in the selected subtree of the map.
    That’s useful to simultanously open a collection of URLs in the
    webbrowser, especially if the browser can open them in tabs.

After an URL was entered, a little globe will appear in the branch. By
clicking on the globe in the toolbar or the context menu an external
browser[^4] will be launched. You can also press [Ctrl]{.kbd} while clicking the
globe, to open the URL in a new tab.

For more information on working with bookmarks and webbrowsers see section
[Bookmarks](#bookmarks).

If your vym installation supports accessing external tools like JIRA or
Confluence, vym might update the branch after retrieving information from
the tool, e.g. replacing the complete URL of a Confluence by its concrete
page name.

### How to create a vymlink

Creation is possible both from the "URLs and vymlinks" toolbar or from the
context menu of a branch:

![](images/flag-vymlinknew.png){width="0.5cm"}

A file dialog opens where you can choose the map. Clicking this flag beside
the branch heading, in the toolbar or in the context menu of a branch will
open the map in another tab (see [Multiple maps](#tabs) for working with
multiple maps). To delete an existing link, just right click the branch and
select "Delete vym link" or alternatively press both [Shift]{.kbd}[Ctrl]{.kbd} while
clicking the vymlink.

::: hint
Open a linked map in background by pressing [Ctrl]{.kbd} while clicking on the
icon in the map
:::

In the context menu there is also an option to open all vymlinks found in
the selected subtree of the map. That’s useful to simultanously open a
collection of related maps[^5].

## Multiple maps {#tabs}

You can work on multiple maps at the same time. Each new map is opened in
another *tab*. The available tabs are shown just above the mapeditor. You
can use the normal cut/copy/paste functions to copy data from one map to
another.

## Brainstorming

When brainstorming you collect quickly a number of thoughts or ideas,
without sorting, discussing or otherwise spending any amount of time on a
particular idea.

vym helps you to quickly create mapcenter, either by pressing [C]{.kbd} or
clicking the

![](images/newmapcenter.png){width="0.5cm"}

If you want to place the new mapcenter at a specific position, you could
also open the context menu by right-clicking on the background and selecting
"Add mapcenter".

Once you are done adding new items, you can start to sort them and arrange
them by moving and relinking them to create a new map.

::: hint
If you have enabled "Automatic Layout" in the Settings menu, the new parts
will move around to avoid overlapping
:::
