# Main window

The main window is a frame around the view: the menus and tool bars at the top,
the timeline and the playback controls under the view, a panel for the tools at
the side, and the status bar at the bottom.

![Main window](assets/main-window.svg)

A short tour of the window is shown on the first start, and again from
**Help > Tour**.

## The parts

- **Tool bars** — files, compare, window, view, and the tools. When the window
  is too narrow for them all, buttons move into the **»** menu at the end of the
  row.
- **Tab bar** — the open files; see [Files](files.html).
- **View** — the picture; see [View](view.html).
- **Timeline** — the frames of the current file; see [Timeline](timeline.html).
- **Bottom tool bar** — playback, frame, and audio controls; see
  [Playback and frame control](playback.html).
- **Tools** — the panel with the current tool, for example the color picker or
  the magnifier; see [Tools](tools.html).
- **Status bar** — warnings, errors, information, and status indicators. Errors
  are also shown briefly over the image, so one is not missed while looking at
  the picture; warnings stay in the status bar. The status indicator has a
  letter for each group of options that change the picture or the sound, lit
  while one of the group is in use: **V** view, **C** color, **M** compare,
  **F** frame store (lit while a frame is stored, shown or not), **A** audio.
  Its tooltip says which options are in use. Clicking it shows the options,
  grouped by letter, with those in use highlighted; click one to show its
  controls.

## Showing and hiding the parts

Each part can be shown or hidden from the **Window** menu:
**Window > File Tool Bar**, **Window > Compare Tool Bar**,
**Window > View Tool Bar**, **Window > Window Tool Bar**,
**Window > Tools Tool Bar**, **Window > Tab Bar**, **Window > Timeline**,
**Window > Bottom Tool Bar**, **Window > Status Tool Bar**, and
**Window > Tools** for the tools panel. Hiding parts leaves more room for the
view, and the choice is kept between runs. A right click anywhere in the window
shows the same list.

**Window > Resize** sets the window to one of a few common sizes.

Locations: **Window** menu

## Full screen

**Window > Full Screen** (<kbd>U</kbd>) fills the screen with the window,
keeping its parts.

Locations: **Window** menu, **Window** tool bar

## Presentation mode

**Window > Presentation** (<kbd>Ctrl+P</kbd>) fills the screen and hides the
user interface and HUD to show only the view.

Locations: **Window** menu, **Window** tool bar

## Float on top

**Window > Float On Top** keeps the window above other applications, so a small
reference view stays visible while working in something else.

Locations: **Window** menu

## Secondary window

**Window > Secondary** (<kbd>Y</kbd>) opens a secondary window that mirrors the
view, to put on a separate monitor: useful for client review on a calibrated
display.

![Displays tool](assets/displays-tool.svg)

**Tools > Displays** shows the view in a separate window, or full screen on
another monitor.

The **Secondary Window** section opens and closes the window (the check
box in its header), and chooses its **Monitor**: **Window** for a window of its
own, or a monitor to fill. Press <kbd>Escape</kbd> in a full screen window to
return it to a window.

**Zoom** is how the window's view is zoomed. **Fit** shows the whole picture,
whatever the viewport is zoomed to. **Same as viewport** follows the viewport:
the same part of the picture in the middle, zoomed as far past fitting as the
viewport is. The view is not changed from the secondary window itself: the
mouse does nothing to it there, and the shortcuts pressed in it are the main
window's.

The secondary window can also have a color of its own: **Display** and **View**
choose an OpenColorIO display and view for it, in place of the viewport's, such
as a PQ display for an HDR television while the desktop monitor stays as it is.
**Same as viewport** uses the viewport's. **HDR** says whether the window shows
the picture as HDR, and where that comes from: **from display**, a PQ display
being HDR, or **same as viewport**.

**Resolved**, in each section, is the path the picture takes to that place, a
step a line: the input color space and where it came from, the look, the
display and view, the LUT, and **HDR (PQ)** when the screen is told the picture
is HDR. With OpenColorIO off and no display of its own, it says so.

The **Viewport** section has the viewport's color and its
[HDR](view.html#hdr) options, which need the GPU renderer:

- **OCIO**, **Display**, **View** — The same settings as the
  [Color](color.html) tool's.
- **HDR picture** — Whether the picture is shown as HDR: **SDR**, or **PQ** for
  a picture that is PQ encoded. The secondary window's is the same unless it
  has a display of its own.
- **HDR white** — The luminance, in nits, that the white of the interface stands
  for, where the system does not say: on macOS.

Locations: **Window** menu, **Window** tool bar, **Tools** menu

## Help

- **Help > Tour** — the tour of the window, the same one shown on the first
  start.
- **Help > Documentation** — the documentation, in a web browser.
- **Help > Get DJV Studio** — the web site for DJV Studio, the commercial
  version of DJV.
- **Help > About** — the version, when it was built, and the copyright, with
  **Legal Notices** for the licenses of the libraries DJV uses.
- **Help > System Information** — the version and commit, the paths of the
  settings and log files, the operating system and hardware, the graphics device
  and driver, and the versions of the libraries and plugins, with a **Copy**
  button: what to include when reporting a problem.

Locations: **Help** menu
