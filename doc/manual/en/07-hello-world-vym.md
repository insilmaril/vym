# Hello world - vym and other applications

This section is about how vym can interact with other applications. Many
applications can now read and write their data using XML, the eXtensible
Markup Language. vym also uses XML to save its maps, see [vym file
format](#fileformat) for a more detailed description.

So if you make use of another application that understands XML, chances are
good that someone could write import/export filters for vym. Volunteers are
always welcome ;-)

## Import

### Mozilla Firefox bookmarks

Currently vym supports an experimental import of Firefox bookmarks: Firefox
can backup bookmkarks in a file in JSON format. This file can be imported
into an existing vym map.

Future vym versions might be able to export this bookmark map again to JSON,
so that it could be restored in Firefox.

### Freemind and Freeplane

Freemind is no longer actively developed, the project is continued in the
Freeplane project, see also <https://www.freeplane.org/>.

vym supports reading the general structure of a Freeplane map and some of
its flags. Also notes are read.

### Mind Manager

vym has currently a very basic import filter to convert maps created by
*Mind Manager*[^6] into vym maps. Notes and pictures are not converted at
the moment. You can import files with

-   File → Import→ Mind Manager

### Directory structure

vym can read a directory structure. This is mainly for testing vym e.g. to
easily create huge maps used for benchmarks (yes, there is still room to
optimize vym ;-)

## Export

Often you may not want to export the whole map, but just parts of it. For
example you may have additional info you want to talk about in a
presentation, while those parts should not be visible to the audience. To
achieve this you can "hide" parts of the map during exports by setting the
"hide in export" flag.

![](images/flag-hideexport.png){width="0.5cm"}

You can toggle this flag in the toolbar or by pressing [H]{.kbd}. Note that there
is a global option in the settings menu ( [Settings menu](#settings)) to
toggle the use of this flag. By default the flag is enabled.

### Last used format

Repeats the last export action without further dialogs like asking for
directories. The associated export type and filepaths are stored within the
map and thus map specific. Note: Not all export types support this feature
yet.

### Image

vym supports all image formats which are natively supported by the
QT toolkit: BMP, JPEG, PBM, PGM, PNG, PPN, XPM, and XBM. For use in websites
and for sending images by email PNG is a good recommodation regarding
quality and size of the image. vym uses QTs default options for compressing
the images.

### PDF

Exports to Portable Document Format.

### SVG

Exports to Scalable Vector Graphics.

### Open Office

Open Office beginning with version 2 uses the so called "Open Document
Format", which can be written by vym. The options are currently limited, but
it possible to export presentations which can be opened in Open Office
Impress. By selecting

-   File → Export→ Open Office

you get a file dialogue where you can choose the output file and the file
type:

![](images/export-oo.png)

The file types represent various templates, which can be created with some
manual work from an existing Open Office document. The structure of vym map
is then inserted into a template. There are some limitations at the moment:

-   vym can’t take care of page lengths, so you have to check and probably
    reedit in Open Office to avoid text running over the end of a page

-   Images and flags are not used at the moment

-   Notes are just written as plain text, without RichText

-   The full range of templates are not available in all distributions.

Some of the templates make use of *sections* i.e sections insert the
headings of mainbranches as chapters for sections into the presentation.

### HTML (Webpages)

This is the format to use if you wish to create a webpage. To see an example
visit the vym homepage:
[www.InSilmaril.de/vym](http://www.InSilmaril.de/vym) A dialog allows the
user to set various options:

-   **Include image:** If set, vym will create an image map at the top of
    the HTML output. Clicking on a branch in the map will jump to the
    corresponding section in the output.

-   **Colored headings:** If set to yes, vym will colour the headings in the
    text part with the same colours used in the vym map.

-   **Save settings:** If set to yes, vym will save above settings in the
    map.

### A & O – Achievements and Objectives

A specialized form of ASCII export (see next section), which is used for
workreports. Currently it is considered experimental.

### ASCII

Exporting a map as text is somewhat experimental at the moment. Later this
will probably be done using stylesheets. So the output may change in future
versions of vym.

### CSV

Exports map into a Comma Separated Value file, which can be used to import
into all kinds spreadsheet software.

### Taskjuggler

Used to export to Taskjuggler project management software. Currently
considered experimental.

### LaTeX

vym can generate an input file for LaTeX. Currently this is considered as
experimental, there are no options (yet). By selecting

-   File → Export→ LaTeX

you will be asked in a file dialog for the name of the output file. This
file may then be included in a LaTeXdocument using command:

        \include{inputfile.tex}

New in version 2.2.0: You can configure the names of the sections in the vym
config file, depending on your platform e.g. in

        $HOME/.config/InSilmaril/vym.conf

Just add e.g. these entries:

        /export/latex/sectionName-0=chapter
        /export/latex/sectionName-1=section
        /export/latex/sectionName-2=subsection
        /export/latex/sectionName-3=subsubsection
        /export/latex/sectionName-4=paragraph

### Markdown

Used to export to Markdown, see also
<https://daringfireball.net/projects/markdown/> Currently considered
experimental.

### OrgMode

Used to export to Emacs OrgMode, see also <https://orgmode.org/> Currently
considered experimental.

### XML {#xmlexport}

The map is written into a directory both as an image and as an XML file. The
directory is set in a file dialog. If the directory is not empty, you will
be warned and offered choices if you are at risk of overwriting existing
contents.

It is possible to export different maps into the same directory. Each file
generated will have the map’s name as prefix, e.g. `todo.vym` becomes
`todo.xml`, `todo.png`, `todo-image-1.png` and so on. This is useful if, for
example, a website comprises several combined maps that have to be stored in
the same directory.

### Export a part of a map

Select a branch you want to export together with its children, then open the
context menu and choose *Save Selection*. This will create a file with the
suffix `.vyp`, which is an abbreviation for "vym part".

## Connect vym to the cloud {#cloud}

Starting with vym 2.8.16 some exchange with cloud applications is possible.
So far this is limited to cloud applications from the company Atlassian[^7].
You find the related features and settings in the "Connect" settings in the
menubar on top of the main window.

### Confluence

vym so far can

-   Get Confluence user name and insert it into map. (This will create a
    link to the user profile during export to Confluence)

-   Export a map to a Confluence page

-   Get the name of a Confluence page and the space name and use it as
    heading when pasting an URL. (Happens automatically, if Confluence is
    configured)

### JIRA

-   Get description of a JIRA ticket and use it as heading

-   Get additional information, e.g. color branch if ticket is already
    closed

## Connect vym using DBUS

If you don’t know what DBUS is, you probably want to skip this section, this
is about remote controling vym using the DBUS protocol on Linux.

Currently this is used to

-   Run the development tests, see also

    <https://github.com/insilmaril/vym/blob/develop/test/vym-test.rb>

-   Add content from other applications, e.g. paste an email from the mutt
    client, see also

    <https://github.com/insilmaril/vym/blob/develop/scripts/vym-addmail.rb>

For more details see also [Full scripting using ruby and DBUS
(deprecated)](#dbus).
