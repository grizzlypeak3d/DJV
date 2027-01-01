# Tools

## Tools/ColorPickerSource

What the color is read from. **Display** is the color as it is shown. **Scene**
is the color the picture holds, before OpenColorIO, the LUT, and the display
adjustments; it is not limited to zero and one.

## Tools/ColorPickerSample

How much of the picture the color is the average of, around the pixel that was
picked. More than one pixel gives a steadier reading of a noisy picture, and is
outlined in the view.

## Tools/ColorPickerFormat

How the color is written: as it is, or as the code values of a bit depth.

## Tools/ColorPickerLuminance

The luminance of the color, in nits. For a PQ picture it comes from the code
values, and for an SDR picture from the window's white level.

## Tools/MagnifyTrackView

Track the view position and zoom.

## Tools/ScopesScope

The scope to show, of the whole picture as the viewport draws it:

* Waveform: the luma down each column of the picture.
* RGB Waveform: the red, green and blue channels over one another.
* RGB Parade: the red, green and blue channels side by side.
* Vectorscope: the chroma, with a mark for each of the 75% color bars.
* Histogram: how many pixels have each value, for each channel.

## Tools/Toggle

Toggle the {0} tool.
