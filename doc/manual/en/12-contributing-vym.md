# Contributing to vym

So far I’d say I have written 98% of the code on my own. No surprise, that
vym exactly fits my own needs. Nevertheless I would like to encourage all
users of vym to contribute. Maybe not only with feature requests, but also
with code, new import/export filters, translations etc. In this appendix
I’ll try to show how easy it is to expand the things you can do already with
vym. I really look forward to hear from you!

## Getting help

### Frequently asked questions {#frequently-asked-questions .unnumbered}

Please refer to the FAQ available on the vym website:

<http://www.InSilmaril.de/vym/faq.html>

### Mailinglists {#mailinglists .unnumbered}

There are several mailinglists: `vym-forum` is the vym users forum to
discuss various questions, while `vym-devel` is intended for people
interested in contributing to vym. The third list is `vym-trans` to
coordinate translations. You can view the archives and subscribe at

<https://sourceforge.net/mail/?group_id=127802>

### Contacting the author {#author .unnumbered}

Especially for support questions please try the mailinglists first. If
everything else fails you can contact the author Uwe Drechsel at

<vym@InSilmaril.de>

## How to report bugs

Please file bugs and issues in github:

[https://github.com/insilmaril/vym/issues]( https://github.com/insilmaril/vym/issues)

I build vym regulary for openSUSE and Windows, so you may report it against
a recent version there, even if you use another Operating System. Please
don’t forget to tell me what you are using:

-   the exact steps needed to reproduce the bug

-   the version and build date of vym (see the Help → About vym)

-   hardware and Operating System

## Compiling from the sources

### Getting the sources {#getsources}

You find the latest code of vym in the `develop` branch on Github:

[https://github.com/insilmaril/vym]( https://github.com/insilmaril/vym)

### The Qt toolkit

Qt is C++ toolkit for multiplatform GUI and application development. It
provides single-source portability across MS Windows, Mac OS X, Linux and
many more. Qt is also available for embedded devices. Qt is a product of the
Qt Company. For more information see

<https://www.qt.io>

### Compiling vym

Make sure you have installed your Qt environment properly, see the Qt
documentation for details. You need to have the Qt command `qmake` in your
`PATH`-environment, then run

    $ qmake
    $ make  
    $ make install

The last command `make install` needs root-permissions. Of course it may be
omitted, if you just want to test vym. For testing you should also use the
"-l" (local) option on startup (see [Command line options](#options)).

## vym file format {#fileformat}

vym maps usually have the suffix "`.vym`" and represent a compressed archive
of data. Actually the widely used "zip" format is used[^9].

If you want to have a closer look into the data structure map called
"mapname.vym", just edit the XML data by using the `vivym` script or by
uncompressing manually. In a shell on Linux or Mac OS you can do this by
calling

    $ unzip mapname.vym

This will create directories named `images` and `flags` in your current
directory and also the map itself, usually named `mapname.xml`. The XML
structure of vym is pretty self explaining, just have a look at
`mapname.xml`.

This XML file can be loaded directly into vym, it does not have to be
compressed. If you want to compress all the data yourself, use

    $ zip -r mapname.vym .

to compress all data in your current directory.

## New features

There are lots of features which might find their way into vym. Together
with vym you should have received a directory with several example maps. You
find them by clicking Help → Open vym example maps.

There you will find the map `vym-projectplan.vym`. It lists quite a lot of
things to be done in future. If you have more ideas, open enhancement
tickets team at <https://github.com/insilmaril/vym/issues>

## New languages support

In order to add a new language to vym you need the sources (see [Getting the
sources](#getsources)) and an installation of Trolltechs QT. A part of QT
are the development tools, from those tools especially the translation tool
"Linguist" is needed.

In some Linux distributions the development tools are in an extra package,
e.g. on SUSE LINUX you should have installed:

    libqt5-devel.rpm
    libqt5-devel-doc.rpm
    libqt5-devel-tools.rpm

If you don’t have Qt in your system, you can get it from
[https://qt.nio](https://qt.io) You can translate the text in vym itself by
performing the following steps:

-   Let’s assume now your encoding is "NEW" instead of for example "de" for
    german or "en" for english

-   Copy the file `lang/vym_en.ts` to l`ang/vym_NEW.ts` (The code itself
    contains the english version.)

-   Add `lang/vym_NEW.ts` to the TRANSLATIONS section of vym.pro

-   Run Linguist on `vym_NEW.ts` and do the translation

-   Run `lrelease` to create `vym_NEW.qm`

-   Do a make install to install the new vym and check your translation

If you feel brave, you can also translate the manual. It is written in
LaTeX, you just have to change the file tex/vym.tex. (Linguist and Qt are
not needed, but it is useful to know how to work with LaTeX and esp.
pdflatex to create the PDF.)

Please mail me every translation you have done. I can also give you a
developer access to the project, if you want to provide translations
regulary.

## New export/import filters

vym supports various kinds of filters. Data can be written directly,
inserted into templates or it can be written as XML data and then processed
by XSL transformations.

Most of the import/export functionality is available in the classes
ImportBase and ExportBase and subclasses. All of them can be found in
`imports.h` and `exports.h`.

### Direct import/export {#direct-importexport .unnumbered}

An example for a direct export is the XML export. This method touches the
implementation of nearly every object of vym, so whenever possible you
should better use a XSL transformation instead.

If you still want to know how it is done, start looking at
`MapEditor::saveToDir` in `mapeditor.cpp`.

### Templates {#templates .unnumbered}

Templates have been introduced to export to opendoc format used e.g. by
Open Office. While I read the spec ($>$ 500 pages) about the format[^10] I
had the feeling that I did not want to write the export from scratch. It
would be too complex to adapt the styles to your own wishes, e.g. the
layout.

Instead I analyzed existing Open Office documents. I found out that there
are lots of redundant bits of information in a standard presentation, for
example each list item is contained in its own list. In the end I came up
with the default presentation style, which still could be simplified, just
in case you have free time…

The existing templates are still work in progress, before you spend too much
time developing your own style, please contact me. Basically the following
steps are needed to build your own style:

1.  Create an example in Open Office. Use a title, authors name, page
    heading etc. which you can easily grep for in the output file.

2.  Unzip the Open Office document into a directory.

3.  The main file is called `content.xml`. All data is in one single line.
    You can split the XML tags using the script `scripts/niceXML`, which is
    part of the vym distribution.

4.  Copy the output of `niceXML` to `content-template.xml`.

5.  Looking closer you will find lots of unused definitions, for example of
    styles. You can delete or simply ignore them.

6.  Try to find your title, authors name. vym will replace the following
    strings while exporting:

      ------------------------- ----------------
      `<!– INSERT TITLE –>`     title of map
      `<!– INSERT AUTHOR–>`    author
      `<!– INSERT COMMENT –>`   comment
      `<!– INSERT PAGES–>`      content of map
      ------------------------- ----------------

    The content itself is generated in a similar way by inserting lists into
    `page-template`. Here the following substitutions are made:

      ----------------------------- -----------------------------------------------------------------------------------------
      `<!– INSERT PAGE HEADING–>`   heading of a page (mainbranch or child of mainbranch, depending on the use of sections)
      `<!– INSERT LIST –>`         all children of the branch above
      ----------------------------- -----------------------------------------------------------------------------------------

Currently images are exported and notes just will appear as text without
formatting and colours.

[^1]: The advantage of having separate window instead of integrating them in
    a combined workspace is flexibility in arranging the windows. For
    example I usually have the *noteeditor* "behind" the *mapeditor*. On
    Linux my windowmanager (KDE) allows me to enter text into a small
    visible corner of the *noteeditor* without clicking the mouse button to
    move focus to the window, so that it receives input from keyboard. I
    just push the mouse around to set the window focus, a concept which is
    useful also working with <http://www.gimp.org>.

[^2]: In newer versions of vym the "snap back" is animated. Animation can be
    configured, see section [Settings menu](#settings)

[^3]: Supported image types are: PNG, BMP, XBM, XPM and PNM. It may also
    support JPEG, MNG and GIF, if specially configured during compilation
    (as done when vym is part of SUSE LINUX).

[^4]: The browser can be changed in the Settings Menu (see [Settings
    menu](#settings)).

[^5]: Technical note: Internally vym uses absolute paths, to avoid opening
    several tabs containing the same map. When a map is saved, this path is
    converted to a relative one (e.g. `/home/user/vym.map` might become
    `./vym.map`. This makes it fairly easy to use multiple maps on different
    computers or export them to HTML in future.

[^6]: Mind Manager is a commercial i.e. non free, software application by
    Mindjet for Windows and the Mac. Both names are registered trademarks by
    Mindjet. For more information see their website at <http://mindjet.com>

[^7]: Atlassian, Confluence and JIRA are registered trademarks

[^8]: <http://www.mozilla.org/unix/remote.html>

[^9]: zip is meanwhile available on all major platforms, including
    Windows 10: either in the file explorer or on the command line e.g.  as
    part of the "tar" command

[^10]: <http://www.oasis-open.org/>
