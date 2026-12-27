# Settings

Locations: **Tools** menu, **Tools** toolbar

Open it with **Tools > Settings** (<kbd>F10</kbd>).

Settings are stored as a JSON file in the application support directory:
**~/Library/Application Support/DJV** on macOS, **%APPDATA%\DJV** on Windows,
**~/.config/DJV** on Linux. The path is shown in **Help > System Information**.

The **Settings** tool is divided into collapsible sections:

- **Cache** — Memory cache sizes for video, audio, and read-behind (see
  [Files](files.html#memory-cache)).
- **File Browser** — Whether to use the native or built-in file browser, and
  whether the built-in one opens in a window of its own (see
  [Files](files.html#the-built-in-file-browser)).
- **Image Sequences** — How audio is paired with image sequences, what happens
  where a sequence is missing frames (see
  [File formats](formats.html#partial-image-sequences)), and **Scan lines**,
  which reads only every 2nd or 4th line of OpenEXR files compressed with None,
  RLE, or ZIPS, and repeats it over the others, so that large frames keep up in
  playback at a lower vertical resolution. A frame read while playback is stopped
  on it is read whole, as are the frames of an export (a stored comparison frame
  stays as it was stored); frames already cached are shown as they were read.
- **OTIO** — How the spatial coordinates in OTIO files are used to size and
  position images, and whether to enable workarounds for timelines that do not
  conform exactly to specification (see
  [File formats](formats.html#otio-spatial-coordinates)).
- **Mouse** — Mouse button bindings and scaling (see below).
- **Playback** — Whether playback starts automatically when a file is opened,
  and whether to [play every frame](playback.html#play-every-frame).
- **Review** — The author the markers and drawings are signed with; empty for
  the user name of the account (see [Review](reviews.html)).
- **Audio** — The size of the buffer the audio device is given. Increase this if
  the audio breaks up during playback.
- **Keyboard Shortcuts** — All keyboard shortcuts (see below).
- **Style** — Interface colors, scale, and whether tooltips are shown. The
  **Auto** scale follows the display.
- **Graphics** — The renderer: **OpenGL**, or Metal on macOS and Vulkan on Linux
  and Windows, which HDR needs. Metal is the default on macOS, and OpenGL on
  Linux and Windows, where Vulkan is experimental. The renderer takes effect the
  next time DJV is started. **Paced playback** shows the picture once each
  refresh of the display while playing, for smoother motion; it is on by default
  on macOS and Windows.
- **Time** — Default time units (frames, seconds or timecode), and whether times
  count from the start (see [Time units](playback.html#time-units)).
- **FFmpeg** — Built-in FFmpeg decoding options, and where to find the external
  FFmpeg command, used for what the packaged FFmpeg cannot decode (see
  [File formats](formats.html#ffmpeg)) and for the movie export presets marked
  *ffmpeg command* (see [Export](export.html)).
- **USD** — Options for the experimental USD renderer (see
  [File formats](formats.html#usd)).

Use the button at the bottom of the tool to save the settings manually.

## Mouse

![Mouse settings](assets/mouse-settings.svg)

The **Mouse** section maps mouse buttons (and optional modifier keys) to
different actions.

**Tool** chooses what the left mouse button, or a finger on a touch screen,
does: pan, compare wipe, pick, or frame shuttle. Bindings with modifier keys
keep working while a tool is chosen, and **None** uses the bindings alone. The
tool is also in the **View** menu and the view tool bar. Choosing a tool turns
off any [drawing](reviews.html) tool, and the other way around.

## Keyboard shortcuts

![Keyboard shortcuts](assets/keyboard-shortcuts.svg)

Each action can have a primary and a secondary shortcut, in the two columns of
the table. To set one, click it in the table and press the new key combination;
to remove it, click it and then the clear button beside it. A shortcut that
conflicts with another is shown in red, and only the first of them in the menus
runs. The arrow keys move between the shortcuts and <kbd>Return</kbd> edits the
current one. The search box finds an action by name.

> [!NOTE]
> On macOS some shortcuts use the **Command** key instead of **Ctrl**.

## Fonts

DJV includes its own fonts, with a fallback for Chinese, Japanese, and Korean,
so file names in those languages display without any setup.
