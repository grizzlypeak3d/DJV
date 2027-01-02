# View

## View/Frame

Frame the view to fit the image.

## View/ZoomReset

Reset the view zoom to 1:1.

## View/ZoomIn

Zoom the view in.

## View/ZoomOut

Zoom the view out.

## View/Zoom

View zoom.

## View/Center

Center the view.

## View/Red

Show the red channel.

## View/Green

Show the green channel.

## View/Blue

Show the blue channel.

## View/Alpha

Show the alpha channel.

## View/Normalize

Stretch each channel of the picture to fill zero to one by its own range: its
lowest value becomes zero and its highest one. For looking at data such as
depth, positions, or object IDs. The alpha is a channel like the others. The
ranges are found for each frame.

## View/Negative

Show the image as a negative.

## View/MirrorHorizontal

Mirror the image horizontally.

## View/MirrorVertical

Mirror the image vertically.

## View/Dither

Dither the picture when the window is 8-bit, which can help with banding.

Only applies to the final display; not the color picker, magnifier, or
exports.

## View/AspectRatio_0

Set the aspect ratio to the default.

## View/AspectRatioCustom

Set the aspect ratio to custom entry {0}.

## View/AspectRatioEntry

Set the aspect ratio to {0} {1}.

## View/AspectRatioType

Pixel aspect ratio: the shape of a pixel, applied to the stored resolution.
Also called the lens squeeze factor.

Display aspect ratio: the finished shape of the image.

## View/MouseToolMenu

Choose the mouse tool or the drawing tool.

## View/MouseTool

Mouse tool: {0}. What the left mouse button or a finger does.

## View/MouseToolCommand

Set the mouse tool: {0}.

## View/Outline

Toggle the outline.

## View/Grid

Toggle the grid.

## View/CenterMarker

Toggle the center marker.

## View/FrameGuide

Toggle the frame guide.

## View/FrameGuideAspect

The frame's aspect ratio, as a ratio or a number: 16:9, 1.85, or 2.39:1 say.

## View/FrameGuideMask

How dark the picture outside the frame is.

## View/SafeAreas

Toggle the action and title safe areas.

## View/SafeAreaAction

The action safe area, a fraction of the frame.

## View/SafeAreaTitle

The title safe area, a fraction of the frame.

## View/DataWindow

Toggle the data window outline from OpenEXR files.

## View/ClippingWarning

Cover pixels at the ends of the display range or outside it: red at the top,
magenta at the bottom.

## View/ClippingWarningMode

What is compared with the range.

* Any Channel: flags a pixel when any of red, green, and blue is at an end of
  it or outside it.
* All Channels: flags it only when all three are.
* Luminance: compares the brightness of the pixel.

## View/ClippingWarningLow

Pixels at or below this are covered in magenta.

## View/ClippingWarningHigh

Pixels at or above this are covered in red.

## View/HUD

Toggle the HUD / information display.

## View/HDRPicture

How the picture is encoded, SDR or PQ. Choose PQ for a PQ movie with
OpenColorIO off, or with a PQ display such as Rec.2100-PQ. On a display
showing HDR, a PQ picture is then shown as HDR. Needs the Metal or Vulkan
renderer.

## View/HDRWhite

How bright the interface's white is beside a PQ picture, in nits. Used on
macOS; Windows sets this itself, and on Linux it is 203, the HDR reference
white.

## View/SecondaryWindow

Open the secondary window: a second view of the picture.

## View/SecondaryMonitor

Show the secondary window as a normal window or full screen on a second
monitor. Pressing Escape in the secondary window exits full screen.

## View/SecondaryZoom

Fit the picture to the secondary window, whatever the viewport shows of it, or
zoom and position it the same as the viewport.

## View/SecondaryHDR

Whether the window shows the picture as HDR. With a display of its own, it is
HDR for a PQ display; otherwise it is the same as the viewport's HDR picture.

## View/DisplayColorDisplay

The OpenColorIO display for {0}. "Same as viewport" uses the viewport's;
choose another to color {1} on its own, for example a PQ display for an HDR
monitor while the viewport stays sRGB. With OpenColorIO off, choosing a
display turns it on for {1} alone.

## View/DisplayColorView

The OpenColorIO view of {0}'s display.

## View/DisplayColorResolved

The path the picture takes to {0}: the input color space and where it came
from, the look, the display and view, the LUT where it is applied, and
whether the screen is told the picture is HDR.

## View/ViewportDisplay

The OpenColorIO display for the viewport. The same setting as the Color
tool's.

## View/ViewportView

The OpenColorIO view of the viewport's display. The same setting as the Color
tool's.
