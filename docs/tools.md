# Tools

DJV's features are organized into *tools*. Each tool opens in the panel on the
right side of the main window. More than one can be open at once: they stack in
the panel, one under another, with one scroll bar. Tools can be opened from the
**Tools** menu or the **Tools** tool bar, and each has a default keyboard
shortcut.

| Tool | Shortcut | Purpose |
|---|---|---|
| **Files** | <kbd>F1</kbd> | Manage open files, layers, and comparison |
| **Export** | <kbd>F2</kbd> | Write out images, image sequences, and movies |
| **View** | <kbd>F3</kbd> | View options — grid, background, outline, and more |
| **Color** | <kbd>F4</kbd> | OpenColorIO, LUTs, and color adjustments |
| **Color Picker** | <kbd>F5</kbd> | Sample pixel color values |
| **Magnify** | <kbd>F6</kbd> | Magnify a region of the view |
| **Information** | <kbd>F7</kbd> | View file metadata |
| **Audio** | <kbd>F8</kbd> | Audio output, volume, and sync |
| **Review** | <kbd>F9</kbd> | Markers and drawn annotations — see [Review](reviews.html) |
| **Displays** | <kbd>Shift+F9</kbd> | Where the picture goes: the secondary window, its monitor and color, and the viewport's HDR — see [Secondary window](main-window.html#secondary-window) |
| **Settings** | <kbd>F10</kbd> | Application settings |
| **Messages** | <kbd>F11</kbd> | Application messages |
| **System Log** | <kbd>F12</kbd> | Low-level system log |

The **Files**, **View**, **Color**, **Export**, **Audio**, and **Settings**
tools each have their own page. The remaining tools are described below.

![Tools](assets/tools.svg)

## Information

The **Information** tool displays the metadata of the current file: the file
name and directory, video and audio format details (codec, resolution, pixel
type, sample rate, and so on), and any tags embedded in the file, such as camera
make and model or creation date.

For an OpenEXR file the **Header** section comes first: the data and display
windows with their sizes, the channels, the compression, and the tiles. A file
of several parts, such as render passes, lists each part with its name, and
marks the one the layer shown is read from; a part's other attributes are in
**Metadata**, under "Part N/". The information is the current frame's, since
each frame of a sequence has its own header.

For a movie, the **File**, **Video**, and **Audio** sections add what the file
says of itself and its streams: the container format and bit rate, the codec's
profile and FourCC, the bit depth, field order, chroma siting, rotation, HDR
mastering metadata, the audio's channel layout, and each stream's own tags, such
as its handler and encoder. These are not written into exported files, which
have their own.

Very long values, such as Cryptomatte manifests, are shortened in the tool;
**Copy** copies them whole.

Locations: **Tools** menu, **Tools** toolbar

Open it with **Tools > Information** (<kbd>F7</kbd>).

Use the search box to filter the list to matching entries: each word of the
search is matched on its own against the names and values, so **name duration**
shows both rows. The **Copy** button copies the information, filtered the same
way, to the clipboard.

![Information tool](assets/info-tool.svg)

## Color picker

The **Color picker** tool samples the color of a pixel in the view.

Locations: **Tools** menu, **Tools** toolbar

Open it with **Tools > Color Picker** (<kbd>F5</kbd>).

Pick a pixel with **Ctrl** + left mouse button (the binding can be changed in
the **Mouse** section of the **Settings** tool). The tool shows a color swatch,
the sampled RGBA values, the pixel position, and the current mouse binding.
**Luminance** is the luminance the color stands for, in nits, where that is
known: for a picture that is PQ encoded, and for any picture in an HDR window.
Otherwise it is a dash.

![Color picker tool](assets/color-picker-tool.svg)

## Magnify

The **Magnify** tool shows a magnified view of the area around the picked pixel
— handy for inspecting fine detail.

Locations: **Tools** menu, **Tools** toolbar

Open it with **Tools > Magnify** (<kbd>F6</kbd>).

Pick a pixel with **Ctrl** + left mouse button. The magnification level can be
set from **2X** up to **128X**.

![Magnify tool](assets/magnify-tool.svg)

> [!TIP]
> To inspect exact pixel boundaries, combine the magnifier with the grid: set
> **Magnify** to **Nearest** in the **View** tool, enable the grid, and set the
> grid size to `1` (see [View](view.html)).

## Messages and system log

The **Messages** tool shows application messages such as warnings and errors,
while the **System Log** tool shows a more detailed, low-level log. Both are
useful when reporting a problem (see [Troubleshooting](troubleshooting.html)).

Locations: **Tools** menu, **Tools** toolbar

Open them with **Tools > Messages** (<kbd>F11</kbd>) and **Tools > System Log**
(<kbd>F12</kbd>).

Each tool can **Copy** its contents to the clipboard or **Clear** them, and has
an **Auto-scroll** option to keep the newest entries in view.

## Diagnostics

The **Diagnostics** tool graphs what the application is doing, sampled every few
seconds: the playback rate, dropped frames, and how full the video and audio
caches are; the time to draw each frame; the memory held by images, audio, and
the GPU; and counts of the objects behind them. It is for finding out why
playback is slow or memory is growing, and what to include when reporting one of
those.

Locations: **Tools > Diagnostics**

It has no shortcut by default; one can be assigned in the **Settings** tool.
