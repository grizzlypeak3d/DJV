# View

The view displays the current file. You can pan, zoom, or *frame* the view so
the image fills the available space.

Default view controls:

- **Pan** — Middle mouse button
- **Zoom** — Mouse wheel, or the **-** and **=** keys
- **Frame view** (fit image to view) — **Backspace**
- **Wipe** (in compare mode) — **Alt** + left mouse button
- **Color picker** — **Ctrl** + left mouse button
- **Frame shuttle** (scrub frames by dragging) — Left mouse button
- **Scrub frames** — **Ctrl** + mouse wheel

View controls can be remapped in the **Mouse** section of the **Settings** tool.

## Framing and zoom

The view can be framed (fit to the view), reset to 1:1, or zoomed in and out
from the **View** menu and the zoom control on the **View** tool bar. A double
click, or a double tap on a touch screen, frames it too.

- **View > Frame** — <kbd>Backspace</kbd>
- **View > Zoom Reset**, 1:1 — <kbd>0</kbd>
- **View > Zoom In** / **View > Zoom Out** — <kbd>=</kbd> / <kbd>-</kbd>
- **View > Center** — <kbd>\</kbd>

Locations: **View** menu, **View** tool bar, **View** tool

## Mouse tool

What the plain left mouse button, or a finger on a touch screen, does in the
view: nothing of its own, or one of the tools under **View > Mouse Tool**:

- **View > Mouse Tool > Pan View** — Drag to move the picture.
- **View > Mouse Tool > Compare Wipe** — Drag to move the wipe between A and B;
  see [A/B comparison](compare.html).
- **View > Mouse Tool > Pick** — Pick colors, as the **Color Picker** tool does;
  see [Tools](tools.html).
- **View > Mouse Tool > Frame Shuttle** — Drag left and right to move through
  the frames.

Bindings with modifier keys keep working while a tool is chosen. The tools are
also on the **View** tool bar, and the bindings are in the **Mouse** section of
the **Settings** tool; see [Settings](settings.html).

The drawing tools of the **Review** tool take the plain left button in a mouse
tool's place, and are on the same button of the **View** tool bar: it shows the
tool that is on, and turns it off. See [Reviews](reviews.html).

Locations: **View** menu, **View** tool bar, **Settings** tool

## Color channels

Individual color channels can be isolated to inspect them.

Locations: **View** menu, **View** tool

Shortcuts:

- **View > Red Channel** — <kbd>R</kbd>
- **View > Green Channel** — <kbd>G</kbd>
- **View > Blue Channel** — <kbd>B</kbd>
- **View > Alpha Channel** — <kbd>A</kbd>

## Mirror

**View > Mirror Horizontal** (<kbd>H</kbd>) and **View > Mirror Vertical**
(<kbd>V</kbd>) flip the image.

Locations: **View** menu, **View** tool

## Options

![Options](assets/view-options.svg)

- **Channels** — Show the color image, or only the red, green, blue, or alpha
  channel.
- **Normalize** — Stretch each channel of the picture to fill zero to one by its
  own range: its lowest value becomes zero and its highest one. For looking at
  data such as depth, positions, or object IDs. The alpha is a channel like the
  others; **Alpha blend** says what is done with it. The ranges are found for
  each frame, so they can change from one frame to the next. It is not applied
  to movies decoded as YUV.
- **Negative** — Show the image as a negative.
- **Mirror** — Mirror the image horizontally or vertically.
- **Minify** — Filter used when the image is scaled down (**Nearest**,
  **Linear** or **High Quality**).
- **Magnify** — Filter used when the image is scaled up (**Nearest**, **Linear**
  or **High Quality**). Use **Nearest** to see individual pixels without
  smoothing.
- **Video levels** — How video levels are interpreted: from the file, full
  range, or legal range.
- **Alpha blend** — How the alpha channel is blended: none, straight, or
  pre-multiplied.
- **Color buffer** — The view's bit depth. The default, **RGBA F16**, keeps
  color values above white and below black. **RGBA U8** is the fastest, and
  clamps them. Exports are not affected.
- **Dither** — Dither the picture when the window is eight bit, to hide banding
  (see [Bit depth](#bit-depth)). Exports are not affected. Off by default.

**High Quality** looks smoother than **Linear** when the image is scaled well
down or up, but costs more. If playback drops frames, try **Linear**, or a lower
**Color buffer**.

## Bit depth

With Metal or Vulkan on macOS and Windows, the window is drawn with sixteen bit
float, so a display with a ten bit panel shows smooth gradients even in SDR. On
Linux this is only the case with HDR, and with OpenGL the window is always eight
bit.

In an eight bit window, **Dither** in the [options](#options) can hide banding
in gradients.

## HDR

DJV can show a PQ encoded picture, such as an HDR10 movie, as HDR on a display
that is showing HDR. HDR support is experimental.

It needs:

- Metal or Vulkan, chosen for **Renderer** in the **Graphics** section of the
  **Settings** tool. OpenGL cannot show HDR.
- A display with HDR turned on in the system's display settings. On Linux this
  needs a Wayland session.
- **HDR picture** set to **PQ** in the **Viewport** section of the **Displays**
  tool.

With OpenColorIO on, choose a PQ display and view, such as
**Rec.2100-PQ - Display**. The secondary window can have a PQ display of its own
in the **Displays** tool, so an HDR television can be used beside an SDR
desktop.

On macOS, **HDR white** sets how bright a PQ picture is compared with the
interface. Windows provides this itself, and on Linux it is 203 nits.

The [Color picker](tools.html#color-picker) shows the luminance of a pixel in
nits.

HLG pictures and HDR metadata are not supported; a movie's mastering metadata is
shown in the **Information** tool.

## Aspect ratio

The pixel aspect ratio can be left at the file's default or overridden. Up to
three custom aspect ratios can be defined.

**Default** uses the aspect ratio the file declares, which de-squeezes an
anamorphic movie. Each custom entry has a value, typed as a ratio or a number
(`16:9`, `2.39`), and a type:

- **Display Aspect Ratio (DAR)** — The value is the finished shape of the image,
  so 2.39 shows it at 2.39:1 whatever the file says.
- **Pixel Aspect Ratio (PAR)** — The value is the shape of a pixel, applied to
  the stored resolution, and the file's own is ignored. On a camera this is the
  lens squeeze factor.

> [!TIP]
> To see an anamorphic image as it is stored, set a custom entry to
> **Pixel Aspect Ratio (PAR)** with a value of **1**.

The custom entries start as **View > Aspect Ratio > 16:9 DAR**,
**View > Aspect Ratio > 1.85:1 DAR** and **View > Aspect Ratio > 2.39:1 DAR**,
and are changed in the **View** tool.

Locations: **View** menu, **View** tool

![Aspect ratio](assets/view-aspect-ratio.svg)

## Background

The view background color can be customized.

Locations: **View** tool

![Background](assets/view-background.svg)

## Grid

**View > Grid** (<kbd>Ctrl+G</kbd>) shows a grid over the view, to identify
areas of the image.

Locations: **View** menu, **View** tool

![Pixel grid](assets/view-pixel-grid.svg)

![Pixel grid](assets/view-pixel-grid2.svg)

The grid can also help you inspect individual pixels. To do so:

- Set **Magnify** to **Nearest**
- Enable the grid
- Set the grid cell mode to `Cell Size`
- Set the grid size to `1`
- Set the grid labels

## Outline

**View > Outline** draws an outline around the image, to make transparent
regions easier to distinguish from the background.

Locations: **View** menu, **View** tool

![Outline](assets/view-outline.svg)

## Center marker

**View > Center Marker** shows a marker at the center of the view to help with
alignment and framing. Its size, line width, and color can be customized.

Locations: **View** menu, **View** tool

![Center marker](assets/view-center-marker.svg)

## Frame guide and safe areas

**View > Frame Guide** outlines the frame of another aspect ratio within the
picture and masks the rest, such as 2.39:1 in a 16:9 picture. **Aspect** takes a
ratio or a number, `16:9`, `1.85`, or `2.39:1`. **Mask** sets how dark the
picture outside the frame is.

**View > Safe Areas** outlines the action and title safe areas, of the frame
guide when it is on, and of the picture otherwise.

Locations: **View** menu, **View** tool

## Data window

**View > Data Window** outlines the data window of an OpenEXR file, the pixels
it holds, which can be smaller or larger than the picture. The outline follows
each frame. Its line width and color can be customized.

Locations: **View** menu, **View** tool

## Clipping warning

**View > Clipping Warning** covers pixels at the ends of a range or outside it
in a warning color: red at the top of the range, magenta at the bottom. **Mode**
sets what is compared: **Any Channel**, **All Channels**, or **Luminance**. The
range is checked on the displayed values, after color management. The default
range of 0 to 1 marks what is at the display's black or white, or past them; set
it to 0.062 and 0.922 to mark what is outside the video legal range (16 to 235
out of 255).

Locations: **View** menu, **View** tool

## HUD

The heads-up display (HUD) overlays useful information on top of the view:
**View > HUD / Information Display** (<kbd>Ctrl+H</kbd>).

Locations: **View** menu, **View** tool

![HUD](assets/view-hud.svg)

- **File name** - Name of the current file.
- **Information** - Video (**V**) and audio (**A**) format of the current file.
  When the picture was decoded at a smaller size than the file's, that size
  follows in parentheses, as in `(decoded at 2048x1080)`.
- **Cache** - Video (**V**) and audio (**A**) cache fill (%)
- **Time** - Current frame, actual playback speed, and the number of frames
  dropped during playback. Where a frame is missing, the frame shown in its
  place follows in parentheses, as in `00:00:00:04(3)` (see
  [File formats](formats.html#missing-frame-indicators)).
- **View zoom** - Current view zoom.
- **Color picker** - Color and position of the picked pixel. Shown as **-** when
  the pointer is not over an image.
- **Render** - Size the image is rendered at, and the pixel aspect ratio when it
  is not square.

Each item can be placed in any corner of the view, or set to **None** to hide
it.

![HUD options](assets/view-hud-options.svg)
