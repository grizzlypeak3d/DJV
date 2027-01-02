# Color

The **Color** tool covers everything color-related: OpenColorIO settings, LUTs
(look-up tables), and image adjustments such as brightness, contrast, levels,
and exposure.

Locations: **Tools** menu, **Tools** toolbar

Open it with **Tools > Color** (<kbd>F4</kbd>).

Each section is one part of what is done to the picture, and its title says what
that is, so the tool can be read without opening anything:

- **OCIO** — The OpenColorIO configuration, and whether color management is on.
- **Input** — The color space the file is in.
- **Look** — A LUT or CDL, or with OpenColorIO on, one of the configuration's
  looks.
- **Adjust** — Adjustments made for viewing, such as the exposure.
- **Display** — The display and view, and a LUT that calibrates the display.

**Input** and **Display** are there when OpenColorIO is on. For a timeline they
are the current clip's, changing as it plays.

> [!NOTE]
> When any of the color controls are active, a status bar indicator is shown as
> a reminder.

**Color > Enable Color** toggles all of the color settings.
**Color > Reset Color** and the **Reset** button at the bottom of the tool reset
the color settings.

## Tabs

![Tabs](assets/color-tabs.svg)

The **+** at the top of the tool, or **Color > New Color Tab**, copies the
settings into another tab, to change something and go between the two. A tab
keeps everything in the tool, and whatever is changed while it is the current
one, so there is nothing to save. The tabs are there again the next time DJV is
started.

**Color > Previous Color Tab** and **Color > Next Color Tab** change the tab
with the tool closed, to see the picture one way and then the other; they can be
given shortcuts in the **Settings** tool. **Color > Close Color Tab** closes the
current one. Closing asks first when the tab's settings are in no other tab.

A tab is named for its look. The three dots beside the tabs have **Rename**, for
a name of its own, **Duplicate**, **Close**, and **Close Others**.

## OpenColorIO (OCIO)

![OpenColorIO](assets/color-ocio.svg)

The check box in the title turns color management on and off. The OpenColorIO
configuration can be set to a built-in configuration, the **OCIO** environment
variable, or a specific file path. When the **OCIO** environment variable is
set, OCIO is turned on with that configuration by default.

**Color > Enable OCIO** (<kbd>Ctrl+N</kbd>) turns it on and off.

## Input

The **Color space** can be named explicitly, or left at **Automatic** and
resolved for each file from the first of these that applies:

- The file extension assignments in the **Color** tool.
- What the file declares — an OpenEXR file's `colorInteropID` attribute or
  chromaticities, or a movie's color description.
- The configuration's file rules, including its default rule, which matches
  every path. A configuration without file rules uses its `default` role. To
  show files differently from what the configuration says, assign a color space
  to their extension. The built-in configuration uses ACES2065-1 for OpenEXR
  files that don't declare a color space.

The section's title says what was resolved and where it came from. Files being
compared are each shown through their own input color space, and the clips of a
timeline are each resolved from their own media: the title is for the clip at
the current frame, or **Per clip** when several tracks that differ make up the
picture. The log records how each file's color was decided, the clips of a
timeline included, in the **Messages** tool.

**Extensions** assigns a color space to a file name extension.

## Look

![Look](assets/color-look.svg)

Without OpenColorIO the look is a LUT or CDL file, from **Add LUT**. The check
box turns the LUT off and on, and the three dots at the end of the row have the
rest:

- **Inverse** — Apply the LUT backwards. An ICC monitor profile reads from the
  monitor's code values, so correcting the display with one takes the inverse.
- **Choose File** — Choose a LUT from another folder.
- **Remove** — Take it away.

The LUT's name is a list of the LUTs in the same folder. Choosing another shows
it straight away, and with the keyboard the <kbd>Up</kbd> and <kbd>Down</kbd>
arrows go through them. **Color > Previous LUT** and **Color > Next LUT** do the
same with the tool closed; they can be given shortcuts in the **Settings** tool.

**Color > Enable LUT** (<kbd>Ctrl+K</kbd>) turns the LUT on and off.

With OpenColorIO on, the look is one of the configuration's, from **Add OCIO
Look**. A LUT that was already chosen stays, applied before the input color
space.

### Supported LUT formats

The following LUT formats are supported:

- flame: .3dl
- lustre: .3dl
- ColorCorrection: .cc
- ColorCorrectionCollection: .ccc
- ColorDecisionList: .cdl
- Academy/ASC Common LUT Format: .clf
- Color Transform Format: .ctf
- cinespace: .csp
- Discreet 1D LUT: .lut
- houdini: .lut
- International Color Consortium profile: .icc
- Image Color Matching profile: .icm
- ICC profile: .pf
- iridas_cube: .cube
- iridas_itx: .itx
- iridas_look: .look
- pandora_mga: .mga
- pandora_m3d: .m3d
- resolve_cube: .cube
- spi1d: .spi1d
- spi3d: .spi3d
- spimtx: .spimtx
- truelight: .cub
- nukevf: .vf

Different formats may be available depending on how DJV was built.

## Adjust

![Adjustments](assets/color-adjust.svg)

Adjustments are for looking at the picture: lifting the shadows to check them,
say. **Exposure** is there to begin with, and **Add** adds the others one at a
time. They are applied in the order they are listed:

- **Offset** — Add a constant value to each channel.
- **Brightness** — Scale the overall brightness.
- **Contrast** — Increase or decrease contrast around the midpoint.
- **Saturation** — Adjust color intensity, from grayscale up to oversaturated.
- **Hue** — Rotate the hue, in degrees.
- **Levels** — Remap the tonal range: **In low** and **In high** are the black
  and white points of the input, and **Out low** and **Out high** of the output.
  See [Levels histogram](#levels-histogram) below.
- **Gamma** — A midtone adjustment, between the levels' input and output.
- **Exposure** — Adjust the image in stops; each stop doubles the brightness.
- **Soft clip** — Roll off values approaching white instead of clipping them,
  which helps preserve detail in bright highlights.

The check box in the title turns the adjustments off and on, to see the picture
with and without them, and the arrow at the end of the title resets them. The
three dots at the end of a row reset or remove that one.

A slider marks its default value with a vertical line. Double click the slider
to reset it. In a narrow tool the sliders make way for the values.

To invert the picture, see **Negative** in the [View tool](view.html).

### Levels histogram

![Levels histogram](assets/color-levels.svg)

With **Levels** added, a histogram of the frame is shown over the adjustments:
how many pixels have each value, for red, green, and blue, as the levels are
given them. Drag the three handles under it to set **In low**, **Gamma**, and
**In high**; what the low and high leave out is in shadow.

The histogram is drawn across the picture's own range, which is marked at its
ends, so it fills the width for a picture whose values are not zero to one,
such as depth or object IDs. A handle whose value is outside that range sits at
the end and is hollow. **Auto** sets the low and high to the lowest and highest
values in the frame, and **Reset** puts the three handles back.

A value that stands far apart from the rest is left out of the range, and is
counted at the end of the histogram: the depth a renderer writes where there is
nothing, say, which can be ten billion beside depths of a few tens.

## Display

![Display](assets/color-display.svg)

The display and view are the viewport's. The secondary window can be given a
display and view of its own in the **Displays** tool; see
[Secondary window](main-window.html#secondary-window).

**Add Calibration LUT** adds a LUT that corrects the display. It is applied
last, after the display and view. There is one LUT, for the look or for the
display.
