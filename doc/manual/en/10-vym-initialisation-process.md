# vym initialisation process and configuration {#vym-initialisation-process-and-configuration .appendix}

## Settings menu {#settings}

The *Settings* menu allows to configure vym to your needs:

### Set application to open PDF files {#set-application-to-open-pdf-files .unnumbered}

Choose a PDF viewer like `acrobat` or `konqueror` which is installed on your
system.

### Set application to open external links {#set-application-to-open-external-links .unnumbered}

Choose your favourite application, this usually depends on your platform,
e.g.

1.  Windows: `explorer`

2.  Linux: `xdg-open` or `mimeopen`

3.  Mac: `/usr/bin/open`

Defaults should be set by vym automatically.

### Set path for macros {#set-path-for-macros .unnumbered}

Set the default search path for macros, which will be executed when you
press one of the function keys. Each key corresponds to a file
(`macro-1.vys..macro12.vys`) in the search path.

### Set number of undo levels {#set-number-of-undo-levels .unnumbered}

Sets the number of undo/redo levels. The default setting is 75 levels.

### Autosave and autosave time {#autosave-and-autosave-time .unnumbered}

Automatic saving of modified maps can be toggled on or off. The autosave
time is entered in seconds.

### Write backup on save {#write-backup-on-save .unnumbered}

When saving a map called `example.vym`, vym will rename the existing file to
`example.vym~` before writing the `example.vym` itself.

### Edit branch after adding it {#edit-branch-after-adding-it .unnumbered}

If set, the heading of a new branch will be edited immediately after adding
the branch.

### Select branch after adding it {#select-branch-after-adding-it .unnumbered}

If set, a new branch will be selected immediately after adding it. When you
"brainstorm" on a given keyword, you don’t want to go deeper and deeper into
details, but keep the focus on the keyword. So the default setting here is
to *not* select the freshly added branch.

### Select existing heading {#select-existing-heading .unnumbered}

If set and you begin to edit the heading of a branch, the heading text in
the dialog will be selected. Usefully to copy&paste to other applications.

### Delete key {#delete-key .unnumbered}

If set, the [Delete]{.kbd} is enabled to, well, delete objects. This can be
switched off to avoid confusing with the nearby [Insert]{.kbd}-key on PC
keyboards.

### Exclusive flags {#exclusive-flags .unnumbered}

If set, some of the standard flags can only be used exclusively, e.g. the
smileys.

### Use hide flags {#use-hide-flags .unnumbered}

If set, every branch which also has the hide flag set (see
[Export](#export)) will be hidden in exports.

### Note editor is dockable {#note-editor-is-dockable .unnumbered}

If set (default), the note editor can be docked into the main widget.
Changing this setting needs a restart of vym. Details see [Dockable
windows](#dockable).

### Animation {#animation .unnumbered}

If set (default), some animation will be used, e.g. for "snapping back" of
released branches.

### Autolayout {#autolayout .unnumbered}

If set (not on default), vym will try to autolayout mainbranches. Currently
considered experimental and only working under certain circumstances.

## Configuration file

On startup vym will look for a configuration for user specific settings like
window positions, toolbars etc. If this file does not already exist, it will
be created. The file is located in the users home directory. The exact
position depends on the platform:

  **Platform**         **Configuration file**
  -------------------- -------------------------------------------------------------
  Linux                `~/.config/InSilmaril/vym.conf`
  Mac OS X             `/Users/NAME/Library/Preferences/com.insilmaril.vym.plist`
  Windows (registry)   `HKEY_Current_User/Software/InSilmaril/vym`

The file can be edited manually, or on Mac OS X with Property List Editor
(installed with xtools). On windows you can use `regedit.exe`.

## Path to resources

vym will try to find its resources (images, stylesheets, filters, etc.) in
the following places:

1.  Path given by the environment variable `VYMHOME`.

2.  If called with the local option (see [Command line options](#options)
    below), vym will look for its data in the current directory.

3.  `/usr/share/vym`

4.  `/usr/local/share/vym`

## Command line options {#options}

    Usage: vym [OPTION]... [FILE]...
    Open FILEs with vym

    -b           batch         batch mode: hide windows
    -c           commands       List all available commands
    -cl          commandslatex List commands in LaTeX format
    -d           debug         Show debugging output
    -h           help          Show this help text
    -L           load          Load script
    -l           local         Run with resources in current directory
    --locale     locale        Override system locale setting to select
                               language
    -n  STRING   name          Set name of instance for DBus access
    -q           quit          Quit immediately after start for benchmarking
    -R  FILE     run           Run script
    -r           restore       Restore last session
    --recover    recover       Delete lockfiles during initial loading of
                               files
    -s           shortcuts     Show Keyboard shortcuts on start
    -t           testmode      Test mode, e.g. no autosave and changing of
                               its setting
    -v           version       Show vym version

You can also give several filenames at the commandline to let vym open
several maps at once.
