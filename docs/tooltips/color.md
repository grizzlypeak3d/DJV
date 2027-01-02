# Color

## Color/OCIO

Toggle whether OCIO is enabled.

## Color/LUT

Toggle whether the LUT is enabled.

## Color/Enabled

Toggle all of the color settings.

## Color/Reset

Reset the color settings to their defaults.

## Color/ResetButton

Reset the color settings to their defaults, choosing which sections to reset.

## Color/ResetButton2

The configuration, the color spaces, and the extension assignments.

## Color/ResetButton22

Everything added to Adjust.

## Color/ResetButton222

Already at its defaults.

## Color/Extension

File name extension to assign a color space to.

## Color/ExtensionColorSpace

Color space to assign to the extension.

## Color/ExtensionAdd

Assign the color space to files with the extension.

The assignments are used when the input color space is "Automatic", and take
precedence over the configuration's file rules.

## Color/ExtensionRemove

Remove the assignment.

## Color/Exposure

Adjust the exposure in stops. Each stop doubles the brightness, and zero
leaves the image unchanged.

## Color/SoftClip

Roll off values approaching white instead of clipping them.

## Color/Input

The color space the file is in.

"Automatic" resolves it for each file: from the extension assignments, then
what the file declares, then the configuration's file rules.

## Color/RowMenu

Change or remove this.

## Color/LUTFile

{0}

The other LUTs are the ones in the same folder. With the keyboard, the up and
down arrows go through them.

Supported LUT formats:

{1}

## Color/LUTInverse

Apply the LUT backwards.

An ICC monitor profile reads from the monitor's code values, so correcting the
display with one takes the inverse.

## Color/LUTAdd

Choose a LUT or a CDL for the look. It is applied before the adjustments.

Supported LUT formats:

{0}

## Color/LookAdd

Add one of the configuration's looks.

## Color/CalibrationAdd

Add a LUT that corrects the display. It is applied last, after the display
and view.

There is one LUT, for the display or for the look.

## Color/AdjustEnabled

Turn the adjustments on and off, to see the picture with and without them.

## Color/AdjustReset

Reset the adjustments.

## Color/LevelsHistogram

How many pixels have each value, for red, green, and blue, as the levels are
given them. Drag the handles under it to set the input low, the gamma, and the
input high. It is drawn across the picture's own range, which is marked at its
ends; a handle whose value is outside is hollow.

## Color/LevelsAuto

Set the input low and high to the lowest and highest values in the frame. A
value that stands far apart from the rest, such as the depth a renderer writes
where there is nothing, is left out.

## Color/LevelsReset

Put the input low, the gamma, and the input high back to their defaults.

## Color/AdjustAdd

Add an adjustment. They are applied in the order they are shown.

## Color/PrevLUT

Change to the previous LUT in the same folder.

## Color/NextLUT

Change to the next LUT in the same folder.

## Color/NewTab

Add a tab of color settings, a copy of the current ones, to change something
and go between the two.

## Color/CloseTab

Close the current tab of color settings.

## Color/PrevTab

Change to the previous tab of color settings.

## Color/NextTab

Change to the next tab of color settings.

## Color/TabsMenu

The tabs, and renaming, duplicating and closing them.
