# Exporting files

The **Export** tool writes out the current file as a single still image, a
numbered image sequence, or a movie. The tabs at the top choose the kind of
export: **Image**, **Sequence**, or **Movie**.

Locations: **Tools** menu, **Tools** toolbar

Open it with **Tools > Export** (<kbd>F2</kbd>).

![Export tool](assets/export-tool.svg)

- Directory — Where the export is written.
- Render size — Use **Source** for no scaling, or select one of the preset
  widths, or **Width** to set the height automatically from the aspect ratio,
  or **Custom** to set the size manually. Heights that are computed from
  the width are rounded to even numbers for movies.
- Size — Displays the export size.
- Burn in drawings — Export the review drawings (see [Review](reviews.html)).
- File name — The name of the file to write, without its extension. Use `#`
  characters for frame numbers: `render.####` writes `render.0023.exr`.
- Extension — The file format to write.
- Output — Displays the name that will be written.

An export goes into the [queue](#queue) under the export button, and runs in the
background.

## Image

Exports the current frame as a still image.

## Export Still {#still}

**File > Export Still** (<kbd>Ctrl/Cmd+Shift+S</kbd>) writes the current frame
in one step, into the Export tool's directory. It is named after the file and
the current time, for example: `Train-Shaded_01-00-00-03.tif`.

Locations: **File** menu, **File** toolbar

## Sequence

Exports the in/out range as a numbered image sequence.

**Frames** chooses which frames are written: every frame of the in/out range,
or **Markers**, the first frame of each marker in the range. With markers from
**Timeline > Detect Cuts** that is a still for each cut. Each file is named with
its frame's number, and the stills are one export in the queue.

![Export sequence](assets/export-tool-seq.svg)

## Movie

Exports the in/out range as a movie file. The **Preset** chooses the output
format. The presets marked *ffmpeg command* are encoded by the FFmpeg
command line application installed on the system. Where to find the external
FFmpeg is set in the [settings](settings.html). The command presets write video
only.

Movies are written following the Academy Software Foundation
[encoding guidelines](https://academysoftwarefoundation.github.io/EncodingGuidelines/).
The color of 4:2:2 and 4:2:0 movies is co-sited, and centered for Motion
JPEG. The command presets convert with FFmpeg's `zscale` filter when the
installed FFmpeg has it.

The H.264 presets and the VideoToolbox presets write 8-bit 4:2:0. The HEVC
and VP9 command presets and the AV1 preset write 10-bit 4:2:0. HDR movies are
written with the BT.2020 matrix, and HDR10 from the HEVC command preset has
its color co-sited at the top left.

The **Extension** lists the file types the chosen preset can be written to,
for example: CineForm to **.mov**, AV1 to **.mp4** or **.mkv**, FFV1 to
**.mkv**.

The **Audio codec** defaults to **Auto**, which lets the file format choose, or
a specific codec can be selected.

![Export movie](assets/export-tool-movie.svg)

Available extensions depend on how DJV was built. Image and sequence exports
typically support `.exr`, `.png`, `.tif`, and `.tiff`; movie exports typically
support `.mov`, `.mp4`, `.mkv`, and `.m4v`.

Exports use the current layer, playback speed, in/out range, comparison, and
color settings.

## The queue {#queue}

The export button adds to the queue under it, which runs the exports in the
background. Each export uses the settings as they were when it was added. A
finished export can be opened from its row. Quitting while exports are running
will prompt first.

![Export queue](assets/export-queue.svg)

While the exports run, a ring beside the status indicator in the bottom tool bar
shows the progress. The ring stays full until the Export tool is opened, red if
any export failed, and clicking it shows or hides the tool.

Exports run one at a time. H.264, HEVC, and AV1 can use a few gigabytes of
memory at 4K; on a machine short of memory, close the file once its export is
queued, or lower the cache in the [settings](settings.html).
