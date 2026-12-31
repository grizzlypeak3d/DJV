# Files

## Opening files

You can open files and folders in three ways:

- From the **File** menu or **File** tool bar
- By dragging and dropping onto the main window
- From the command line

Opening a folder opens every supported file in that folder. From the command
line, **-dirFilter** filters the files by name — a case-insensitive substring,
or a wildcard pattern with "*" and "?" — and **-dirDepth** opens that many
folder levels, the default being one. Example:

```
djv shots -dirFilter "*latest*" -dirDepth 3
```

The **File** menu items:

- **File > Open** (<kbd>Ctrl/Cmd+O</kbd>) and **File > Open With Audio**
  (<kbd>Ctrl/Cmd+Shift+O</kbd>), which pairs an audio file with the one opened
- **File > Recent Files** (<kbd>Ctrl/Cmd+Shift+R</kbd>); see
  [Recent files](#recent-files)
- **File > Reload** (<kbd>Ctrl/Cmd+R</kbd>) reads the current file again from
  disk, for a render that has been written over
- **File > Close** (<kbd>Ctrl/Cmd+E</kbd>) and **File > Close All**
  (<kbd>Ctrl/Cmd+Shift+E</kbd>)
- **File > Export Still** (<kbd>Ctrl/Cmd+Shift+S</kbd>); see
  [Export Still](export.html#still)

Image sequences can be opened from the command line by naming one of the
frames, or with a wildcard for the frame number: "#", a run of "#" that gives
the padding, or the "%04d" form. **-noSequences** opens a frame as the single
image it is. **-frameRange** gives the frames the sequence covers, and
**-frameStep** opens every so many of them; see
[Partial image sequences](formats.html#partial-image-sequences). For example:

```
djv render.#.exr
djv render.####.exr
djv render.%04d.exr
djv render.0001.exr -noSequences
djv render.#.exr -frameRange 1-100 -frameStep 10
```

The native file browser is enabled by default on Windows and macOS. To use DJV's
built-in file browser instead, change the option in the **Settings** tool.

The file browser opens in the folder a file was last chosen from for the same
purpose: media, audio, playlists, reviews, LUTs, OpenColorIO configurations, and
the export folder each have their own, kept between runs.

### The built-in file browser

The built-in file browser has a panel on the left for navigation and a file list
on the right:

- **Drives** — Mounted drives and volumes.
- **Shortcuts** — Common locations such as the home, Desktop, Documents, and
  Downloads folders.
- **Recent** — Recently visited directories.
- **Settings** — Whether the files are shown as a list with their details or as
  tiles of larger thumbnails, the size of the thumbnails, whether image
  sequences are gathered into one item, and whether hidden files are shown.

Above the file list are buttons to go up a directory, navigate back and forward,
reload, and edit the current path, along with a row of *path buttons* for
quickly jumping to any parent directory. Below the list, a search box filters by
name, an extension menu filters by file type, and the sort menu and direction
button order the results.

Image sequences are shown as a single item with their frame range, so a
multi-thousand-frame render appears as one entry rather than thousands. A
sequence with frames missing says how many, for example `1001-1100 (3 missing)`,
so a broken render is seen before it is opened; one rendered on twos says
`(step 2)` instead. The **Information** tool lists which frames are missing.

![File browser](assets/file-browser.svg)

The file list can be driven from the keyboard: the arrow keys move through it,
and <kbd>Return</kbd> opens the selection or enters a directory. When saving, a
file name is suggested, and <kbd>Return</kbd> in the name accepts it.

### Floating the file browser

The file browser normally opens over the main window. Turn on
**Floating window** in the **Settings** tool to open it in a window of its own.
The setting takes effect the next time the browser is opened.

A floating browser closes when a file is chosen, the same as the dialog. Check
**Pin** in the browser to keep it open for a run of files. Whether the browser
is pinned is remembered between sessions.

<kbd>Escape</kbd> closes a floating browser. It is overloaded: the first press
clears the keyboard focus, and the next one closes the browser.

## Recent files

![Recent files](assets/recent-files.svg)

**File** > **Recent Files** lists the files opened recently, the most recent
first; playlists are in **File > Recent Playlists**, and reviews in
**Review > Recent**. Each is listed with a thumbnail and the folder it is in.
Type to search by name or folder; <kbd>Return</kbd> opens the first file found,
and the down arrow moves into the list. Several files can be selected and opened
together. Up to fifty recent files are kept; the **Recent** menu shows the
newest ten. The menu at the bottom switches between a list and tiles of larger
thumbnails, as in the file browser.

**Clear** forgets the recent files, playlists, reviews and the folders the file
browser remembers. **Clear on exit** does the same each time DJV exits, for a
machine that is shared between clients.

> [!NOTE]
> Clearing the recent lists does not remove file names from the log files, which
> cover the current session and the one before it.

## Switching files

To switch between open files, use the **File > Current** menu, the **Tab Bar**,
or the **Files** tool.

Locations: **File** menu, **Tab Bar**, **Files** tool

**File > Next** (<kbd>Ctrl+Page Down</kbd>) and **File > Previous**
(<kbd>Ctrl+Page Up</kbd>) change to the next or previous file.

## Playlists

**File > Save Playlist (.otio)** saves the list of open files as an OTIO file:
the order, each file's in/out points, position, speed, layer, and media
reference, and the A/B comparison. **File > Open Playlist (.otio)** opens one
back into the file list.

A playlist DJV saved opens into the file list however it is opened; any other
`.otio` file plays as a timeline unless opened with **Open Playlist**.

Locations: **File** menu

Media references are saved relative to the playlist's directory when the media
is under it, and as absolute paths otherwise.

## Memory cache

DJV caches frames in memory for smooth playback and scrubbing. The cache is
configured in the **Settings** tool, with separate values for video, audio, and
*read-behind*. Read-behind is the number of seconds cached *before* the current
frame, which keeps scrubbing responsive when moving backward.

Only the current file is cached. Switching files clears the cache and reloads it
for the new file.

The cache sizes are budgets for decoded frames and audio, not a limit on how
much memory DJV uses. The decoders for playback, a second set for the timeline
thumbnails, the thumbnail and waveform caches, the GPU, and the application
itself use additional memory. The **Diagnostics** tool shows the memory held by
images, audio, and the GPU as it changes.

## Layers

For files with multiple layers (such as multi-part OpenEXR), the active layer
can be changed from the **File > Layers** menu or from the **Files** tool.

Locations: **File** menu, **Files** tool

**File > Next Layer** (<kbd>Ctrl+=</kbd>) and **File > Previous Layer**
(<kbd>Ctrl+-</kbd>) step through the layers.

From a script, `File/Layer` chooses one by name or index, e.g.,
`-command 'File/Layer { "layer": "diffuse" }'`, for the A file or, with
**"file"**, the one at that index in the file list (see
[Automation](automation.html)).

## Files tool

The **Files** tool is the central place for managing open files: it sets the
current file, picks active layers, and configures comparison.

Locations: **Tools** menu, **Tools** toolbar

Open it with **Tools > Files** (<kbd>F1</kbd>).

![Files tool](assets/files-tool.svg)

- Current file (the **A** file)
- **B** files (multiple **B** files can be set in tile mode)
- The frame range of an image sequence, which can be edited to open the sequence
  over a different range (see
  [Partial image sequences](formats.html#partial-image-sequences))

Click a file to make it the current file, or drag it to reorder the list. The
order is what a [playlist](#playlists) saves, and what the next and previous
file actions step through.

The list can be driven from the keyboard: the arrow keys browse it,
<kbd>Return</kbd> sets the current file, and <kbd>Delete</kbd> closes one.

## Reviews

Reviews — saved sessions with markers and drawn feedback — have a page of their
own: [Review](reviews.html).
