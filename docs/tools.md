# Tools

DJV's features are organized into *tools*. Each tool opens in the panel on the
right side of the main window. More than one can be open at once, stacked in the
panel. Tools can be opened from the **Tools** menu or the **Tools** tool bar,
and each has a default keyboard shortcut. While the panel is hidden with
**Window > Tools**, opening a tool shows the panel again.

| Tool | Shortcut | Purpose |
|---|---|---|
| **Files** | <kbd>F1</kbd> | Manage open files, layers, and comparison |
| **Export** | <kbd>F2</kbd> | Write out images, image sequences, and movies |
| **View** | <kbd>F3</kbd> | View options — grid, background, outline, and more |
| **Color** | <kbd>F4</kbd> | OpenColorIO, LUTs, and color adjustments |
| **Color Picker** | <kbd>F5</kbd> | Sample pixel color values |
| **Magnify** | <kbd>F6</kbd> | Magnify a region of the view |
| **Scopes** | <kbd>Shift+F6</kbd> | Waveform, RGB parade, vectorscope, and histogram |
| **Information** | <kbd>F7</kbd> | View file metadata |
| **Audio** | <kbd>F8</kbd> | Audio output, volume, and sync |
| **Review** | <kbd>F9</kbd> | Markers and drawn annotations — see [Review](reviews.html) |
| **Displays** | <kbd>Shift+F9</kbd> | The secondary window and HDR — see [Secondary window](main-window.html#secondary-window) |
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

The **File** section shows the size of the file. For an image sequence it shows
the frames, any that are missing, and the size of the current frame's file.

For OpenEXR files the **Header** section shows the data and display windows, the
channels, the compression, and the tiles, and lists each part of a multi-part
file. The information is for the current frame.

For movies, the **File**, **Video**, and **Audio** sections show details of the
container and streams, such as the bit rate, codec profile, bit depth, and HDR
mastering metadata.

Very long values, such as Cryptomatte manifests, are shortened in the tool;
**Copy** copies them whole.

Locations: **Tools** menu, **Tools** toolbar

Open it with **Tools > Information** (<kbd>F7</kbd>).

The search box filters the list; each word is matched separately, so
`name duration` shows both rows. The **Copy** button copies the filtered
information to the clipboard.

![Information tool](assets/info-tool.svg)

## Color picker

The **Color picker** tool samples the color of a pixel in the view.

Locations: **Tools** menu, **Tools** toolbar

Open it with **Tools > Color Picker** (<kbd>F5</kbd>).

Pick a pixel with **Ctrl** + left mouse button (the binding can be changed in
the **Mouse** section of the **Settings** tool). The tool shows a color swatch,
the sampled RGBA values, the pixel position, and the current mouse binding.
**Luminance** is shown in nits for PQ encoded pictures and in HDR windows.
The color is kept when the frame or the file changes, until another pixel is
picked or the last file is closed.

**Source** is what the color is read from. **Display** is the color as it is
shown. **Scene** is the color the picture holds, before OpenColorIO, the LUT,
and the display adjustments, and is not limited to zero and one; the HUD
names it **Scene**. The swatch and the luminance are of the display either way.

**Sample** is how much of the picture the color is the average of: the pixel
that was picked, or a block of pixels around it, from 3 x 3 to 21 x 21, which is
outlined in the view while the tool is open. **Values** writes the color as it
is, or as the code values of 8, 10, 12, or 16 bits. All three apply to the
color in the HUD as well.

The color is read from the picture's own pixels with the color settings applied,
so it is the same at any zoom and with any filter, and stays on the pixel that
was picked when the view moves.

![Color picker tool](assets/color-picker-tool.svg)

## Magnify

The **Magnify** tool shows a magnified view of the area around the picked pixel.

Locations: **Tools** menu, **Tools** toolbar

Open it with **Tools > Magnify** (<kbd>F6</kbd>).

Pick a pixel with **Ctrl** + left mouse button. The magnified view is centered
on it, and the pixel, or the block of pixels the color picker averages, is
outlined there. The same click or drag in the magnified view picks the pixel
under the pointer and leaves the view where it is. The magnification level can
be set from **2X** up to **128X**.

![Magnify tool](assets/magnify-tool.svg)

> [!TIP]
> To inspect exact pixel boundaries, combine the magnifier with the grid: set
> **Magnify** to **Nearest** in the **View** tool, enable the grid, and set the
> grid size to `1` (see [View](view.html)).

## Scopes

The **Scopes** tool measures the picture in the view: a waveform, an RGB
waveform, an RGB parade, a vectorscope, or a histogram, chosen with **Scope**.

Locations: **Tools** menu, **Tools** toolbar

Open it with **Tools > Scopes** (<kbd>Shift+F6</kbd>).

The scope is of the whole picture as it is drawn in the view, whatever the zoom:
after the color management, the LUT, and the adjustments in the **Color** tool,
and with a comparison, both pictures as they are arranged.

- **Waveform**: each column of the scope is the luma of that column of the
  picture, from `0` at the bottom to `100` at the top, brighter where more
  pixels have the value.
- **RGB Waveform**: the same for the red, green, and blue channels, drawn over
  one another. Where the three agree the trace is white.
- **RGB Parade**: the three channels side by side.
- **Vectorscope**: each pixel at its chroma, with neutral colors in the middle
  and more saturated ones further out. The boxes mark red, magenta, blue,
  cyan, green, and yellow at 75%, and the circle passes through the furthest.
- **Histogram**: how many pixels have each value, from `0` at the left to `100`
  at the right, for each channel. The tallest bar between the ends fills the
  height.

Values below `0` or above `100` are drawn at the ends. Luma and chroma use the
Rec. 709 weights.

![Scopes tool](assets/scopes-tool.svg)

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

The **Diagnostics** tool graphs the playback rate, dropped frames, cache use,
draw times, and memory use, to help find out why playback is slow or memory is
growing.

Locations: **Tools > Diagnostics**

It has no shortcut by default; one can be assigned in the **Settings** tool.
