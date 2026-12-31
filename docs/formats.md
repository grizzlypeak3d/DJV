# File formats

DJV ships with support for the following formats:

- Images and image sequences: Cineon, DPX, JPEG, OpenEXR, PNG, PPM, Radiance
  HDR, SGI, TGA, BMP, TIFF, WebP (still and animated); HEIC and HEIF on macOS
- Movie codecs: MJPEG, MPEG-2, MPEG-4, AV1, VP9, APV, CineForm, GIF
- Audio codecs: FLAC, MP3, WAV
- Timelines: OTIO, OTIOZ
- Experimental: USD

Different formats may be available depending on how DJV was built, or by using
an external FFmpeg command.

> [!NOTE]
> These are the formats DJV reads. For the formats DJV writes, see
> [Exporting files](export.html). For opening files and moving between them, see
> [Files](files.html).

## FFmpeg

The FFmpeg plugin provides support for movie and audio files. Only a limited set
of codecs is enabled in the open source packages; anything the packaged FFmpeg
cannot decode is read with an external FFmpeg command instead, or you can build
from source.

A file that carries each audio channel as its own mono stream, as broadcast MXF
does, is read as one track with a channel per stream. The **Merge mono audio**
setting in the **FFmpeg** section of the **Settings** tool turns this off, so
only the first stream plays.

The **ffmpeg location** and **ffprobe location** settings take a name or a
location. A name is looked for on the system path and default installation
paths.

![FFmpeg](assets/ffmpeg.svg)

Changes take effect on newly opened files; reload (<kbd>Ctrl+R</kbd>) to apply
them to the current file.

- **Software YUV conversion** - Convert YUV to RGB on the CPU instead of on the
  GPU. Off by default: the decoded YUV frame is uploaded directly and converted
  in the display shader, which is faster and avoids an extra frame copy. Enable
  this to perform the conversion in software before display.
- **Hardware decoding** - Decode video on the GPU (VideoToolbox on macOS,
  Direct3D 11 on Windows, VAAPI or NVDEC on Linux) when the file is compatible.
  Off by default. Files that are not compatible will automatically fall back to
  software decoding. ProRes is hardware decoded only on macOS, and DNxHD, FFV1
  and uncompressed video always use software decoding.
- **Threads** - The number of threads used for decoding. The default, `0`, lets
  FFmpeg choose automatically based on the system.
- **ffmpeg**, **ffprobe** — Where to find the external commands. Leave them as
  the command names to find an installed one automatically. Click the field to
  show the full path, or the folder icon to browse for it.

## Partial image sequences

A sequence does not have to be complete. DJV opens such a sequence and lets you
choose what happens where the frames are not there.

The choice is the **Missing frames** setting in the **Image Sequences** section
of the **Settings** tool:

- **Error** — the frame does not read, and the error is reported in the status
  bar.
- **Hold** — the nearest frame before it is repeated.
- **Black** — a blank frame.
- **Skip** — the missing frames are left out.
- **Gaps** — the missing frames are represented as gaps.

**Error**, **Hold**, and **Black** take effect immediately, including for files
that are already open; a timeline that sets its own policy uses that instead.
**Skip** and **Gaps** apply only to image sequences opened on their own, not to
clips in a timeline, and switching to or from them reopens the file.

A render in progress picks up new frames as they are written, except with
**Skip** and **Gaps**, which only see the frames that were there when the file
was opened; reopen the file to see the new ones.

### Frame step

The **-frameStep** command line option opens every so many frames of the image
sequences it is given, counted from the first frame of each, and does not read
the frames between; with a step of 10, frames 1, 11, 21 and so on. Those frames
are left out as missing frames are: under **Hold**, **Black**, and **Gaps** the
frames that are opened keep their times, and otherwise they play one after the
other, as under **Skip**.

### Frame numbers

Under **Skip** the sequence is shorter than the range it covers, so counting
from the start no longer gives the frame number. DJV shows the number the frame
actually has — in the current time, on the timeline, and when you type a frame
number to go to it. A sequence holding frames 1, 11, 21, 31 and 88 to 90 plays
as seven frames, and the fourth of them reads as frame 31.

Typing a frame number the sequence does not have goes to the nearest frame
before it.

This applies when the timeline plays a single piece of media, including a
sequence split up by **Skip**. For a timeline that cuts between different media,
or uses the same media more than once, the current time and the timeline ruler
show the timeline's own frame numbers.

### Missing frame indicators

Turn on **Indicate missing** to draw a cross over missing frames when the
**Hold** or **Black** options are enabled.

The time in the heads up display also says which frame is being held. The held
frame is in parentheses, for example: `00:00:00:04(3)` is frame 4 with frame 3
shown in its place. A blank frame with nothing held is `(-)`.

### Stating the range

While an image sequence is still rendering, the frames on disk may not cover
its full range. To play it over the full range, set the range manually.

Set the range for an open file with the frame range fields in the
[Files tool](files.html#files-tool), which reopens it over that range. From the
command line use **-frameRange** (or **-fr**), which applies to the first file
opened:

```
djv render.#.exr -frameRange 1-100
```

## Image sequences with audio

Audio can be paired with an image sequence either automatically or manually.

To pair audio automatically, open the **Image Sequences** section in the
**Settings** tool. You can either list the file extensions DJV should look for
(for example, `.wav .mp3`), or provide a specific file name to match.

To pair audio manually, use the menu **File > Open With Audio**.

## Timelines

OTIO timelines are opened like any other file. An `.otio` file references other
pieces of media, and relative paths are relative to the `.otio` file. An
`.otioz` bundle carries the media inside the one file: it is self-contained, so
it can be moved or sent somewhere else, and DJV reads the media from the bundle
itself rather than from disk.

A timeline's layers are those of its first video clip; choosing one applies to
every clip that has it.

## Media references

A clip in an OTIO timeline can carry more than one version of its media as
*media references* — for example a proxy and a full resolution render, selected
by name.

DJV lists the names it finds in the **File > Media References** menu, and in a
menu on the file's row in the **Files** tool once the file has been opened.
Choosing one switches every clip in the timeline to the reference with that
name; clips that do not have one keep the reference they were authored with.
Switching changes only what is read — the layout and zoom stay where they are —
and the **Information** tool and HUD describe the reference being read.

Each file keeps its own choice, so an A/B comparison can put one version against
another — the proxy against the full resolution render of the same timeline. The
**File** menu and the shortcut change the A file; the **Files** tool changes any
of them. The choice is saved with reviews and playlists.

Locations: **File** menu, **Files** tool

**File > Next Media Reference** (<kbd>Shift+M</kbd>) steps to the next name.

To open files with a media reference, use **-mediaReference** on the command
line. It applies to the files opened, not the B file:

```
djv shot.otio -mediaReference Proxy
```

From a script, the `File/MediaReference` command chooses one by name for the A
file, or with **"file"** for the file at that index in the file list:

```
djv shot.otio -command 'File/MediaReference { "key": "Full" }'
```

If a file does not have the name, the log says so and lists the names it has.
OTIO's default reference, `DEFAULT_MEDIA`, is shown as **Default**; either name
works.

## OTIO spatial coordinates

OTIO files can give each clip a bounding box, called the
[spatial coordinates](https://opentimelineio.readthedocs.io/en/stable/tutorials/spatial-coordinates.html),
that describes the area the image occupies on a canvas shared by the whole
timeline. DJV uses these boxes to size and position the images.

The most common use is playing back clips that were rendered at different
resolutions. Give the clips the same box and they are all displayed at the same
size, so the view no longer jumps between them when playback moves from one clip
to the next.

The coordinates are unit-less, so boxes of `0, 0, 1920, 1080` and `0, 0, 16, 9`
describe the same area. DJV works out the size in pixels from the first clip
that has coordinates, together with the resolution the timeline is working at.
The Y axis points up, unlike image coordinates, so a clip with a larger Y value
is displayed higher.

> [!NOTE]
> Clips are not required to have spatial coordinates. In a timeline where only
> some clips have them, the clips without them fill the canvas, and so are
> displayed at the same size as the clips that do.

Clips can also be given different boxes to place them side by side, or to
position a smaller image within a larger frame.

The **OTIO** section in the **Settings** tool controls how the coordinates are
used:

- **None** — Ignore the spatial coordinates. Clips are sized from their own
  resolution.
- **Coordinates** — Use the spatial coordinates where clips provide them. This
  is the default.
- **Normalize** — Use the spatial coordinates, and display clips that do not
  have them at the size of the first clip. Use this to play clips of differing
  resolutions at the same size when the timeline was not authored with spatial
  coordinates.

> [!NOTE]
> The color picker and magnifier report positions in the original image, not the
> canvas, so the pixel coordinates always refer to the media itself.

The authored coordinates are shown in the **Information** tool, along with the
canvas DJV derived from them.

## USD

USD support is currently experimental, and is not included in the packages; it
is available when building from source. When a USD file is opened, DJV renders
it to an image sequence using the Hydra renderer.

DJV picks the rendering camera in this order:

1. The clip name, if the USD file is referenced from an OTIO file
2. The primary camera in the scene
3. The first camera found in the scene
4. A temporary camera generated to frame the scene
