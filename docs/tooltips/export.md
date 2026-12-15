# Exporting files

## Export/QueueOpen

Open the exported file.

## Export/QueueTotal

How long the finished exports on the list took, added up. Failed and cancelled
exports are not counted.

## Export/QueueClear

Remove the exports that have stopped from the list.

## Export/RenderSize

"Source" is the size of what is being exported, with no scaling. The presets
and "Width" scale to a width, with the height following the aspect ratio,
rounded to an even number for movies.

"Custom" is a width and height typed in, used as they are.

## Export/Size

The size the export comes out at.

## Export/Width

The width the export comes out at, used as it is. A movie's codecs need even
numbers; the export says if the codec cannot take the size.

## Export/Height

The height the export comes out at, used as it is. A movie's codecs need even
numbers; the export says if the codec cannot take the size.

## Export/BurnDrawings

Write the drawings into the picture, on the frames they are on.

## Export/ImageExport

Add an export of the current frame to the queue.

## Export/SequenceExport

Add an export of the in/out range as an image sequence to the queue, or of
the markers' frames in it when those are the frames chosen.

## Export/SequenceFrames

The frames that are written: every frame of the in/out range, or the first
frame of each marker in it, a still for each. Each file is named with its
frame's number.

## Export/MovieFileType

The file type to write. Only the types the preset can write are listed.

## Export/MoviePreset

What to export. The command line presets use the FFmpeg application and its
encoders, and write video only: the movie has no audio, whatever the file had.

## Export/MovieExport

Add an export of the in/out range as a movie to the queue.

## Export/IndicatorClick

Click to show or hide the export tool.

## Export/QueueRemove

Remove the export from the list.

## Export/QueueCancel

Cancel the export.

## Export/ImageFileName

The output file name. Frame numbers are specified with # characters (e.g.,
render.####.tif). Numbers are unchanged (e.g., shot_v001.jpg).

## Export/SequenceFileName

The output file name. Frame numbers are specified with # characters (e.g.,
render.####.tif).

## Export/MovieFileName

The output file name.

## Export/AudioCodecSilent

This preset's format has no audio; only the picture is exported.

## Export/AudioCodecCommandLine

The command line presets write video only; the exported movie has no audio.
The presets above them, with the built-in encoders, write audio too.

## Export/AudioCodec

How to encode the audio; "Auto" leaves it to the format.

## Export/AudioCodecNoAudio

The file being exported has no audio.
