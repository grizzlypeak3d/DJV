# Review file format

A review is a JSON document with the `.djvr` extension. This page describes
version 1 of that format: what a document contains, and what a program reading
one is expected to do. For how reviews are used in DJV, see
[Review](reviews.html).

## Version

Every document carries an integer under `djvReview`:

```
{ "djvReview": 1 }
```

The version is incremented **only** when a document can no longer be read
correctly by an older DJV. Adding a key, or a whole new section, does not change
it, since a reader ignores what it does not recognize.

A document is written as the lowest version that reads everything in it. Version
2 adds strokes that are shapes or text; a document of freehand ink alone is
written as version 1. Version 3 is marker and drawing times that are the
frames' own where those differ from the timeline's (see [Times](#times)); where
they are the same the document is written as version 1 or 2.

A reader that finds a version higher than the one it knows
**refuses the document**, rather than reading part of it. DJV reports this in
the **Messages** tool and leaves the current session untouched.

A document with no `djvReview` key is read as version 1.

## What a reader must do

These rules let a review pass between different versions of DJV.

**Keep an unknown section.** A top-level section the reader does not know is
carried through a load/save cycle untouched. Opening a review in an older DJV
and saving it does not strip what a newer one wrote.

**Read each section on its own.** A section that cannot be read costs that
section and nothing else. In particular it must never cost the `annotations` and
`markers`.

**Do not overwrite what you could not read.** A section that failed to load is
written back exactly as it was found, rather than replaced by the defaults the
application fell back to.

**Skip, but keep, what you cannot place.** An annotation or a stroke in a
coordinate space the reader does not know is not drawn — and not deleted either.
It is written back as it was found, after the items that were understood.

## The document

| Key | Contents |
|---|---|
| `djvReview` | Format version, integer. |
| `app` | The application and version that wrote the document, informational. |
| `created` | When it was written, ISO 8601 UTC. |
| `times` | Whose times the markers and drawings are at; see [Times](#times). |
| `files` | The open sources, in tab order. |
| `compare` | The A/B setup: `aId`, `bIds`, comparison options and time mode. |
| `view` | Viewport framing, pan and zoom. |
| `color` | OCIO, LUT, display, background, foreground, aspect ratio and HUD. |
| `ui` | The open tool panels. |
| `annotations` | Drawings, by source and frame. |
| `markers` | Feedback: comments and named frame ranges, anchored to spans of frames. |

### Files

```
{
  "id": "ca708ac647f6600300000000",
  "path": "shots/sh010/sh010_comp_v004.mov",
  "pathAbsolute": "P:/show/shots/sh010/sh010_comp_v004.mov",
  "audioPath": "shots/sh010/sh010_mix.wav",
  "videoLayer": 0,
  "speed": 24.0,
  "currentTime": { "value": 168.0, "rate": 24.0 },
  "inOutRange": {
    "start":    { "value": 0.0,   "rate": 24.0 },
    "duration": { "value": 476.0, "rate": 24.0 }
  }
}
```

`id` is what the rest of the document refers to a source by: `compare.aId`,
`compare.bIds`, `annotations[].sourceId` and `markers[].sourceId`. Indices are
not used.

Paths are stored twice. `path` is relative to the `.djvr` and is tried first;
`pathAbsolute` is the fallback for media outside the review's folder. Separate
audio uses the same pair, `audioPath` and `audioPathAbsolute`.
**All four are stored with forward slashes**, on every platform, so a document
moves between them unchanged.

When neither form resolves, DJV reports the missing sources and offers to look
for them in a folder you choose.

### Annotations

```
{
  "id": "0eecb7e26602f91b00000000",
  "sourceId": "ca708ac647f6600300000000",
  "space": "image",
  "time": { "value": 168.0, "rate": 24.0 },
  "author": "matthieu",
  "created": "2026-08-26T09:01:00Z",
  "strokes": [
    {
      "color": [1.0, 0.365, 0.02, 1.0],
      "width": 4.0,
      "widthSpace": "image",
      "points": [120.5, 340.0, 121.0, 341.5]
    },
    {
      "kind": "Arrow",
      "color": [1.0, 0.365, 0.02, 1.0],
      "width": 4.0,
      "widthSpace": "image",
      "points": [40.0, 150.0, 150.0, 90.0]
    },
    {
      "kind": "Text",
      "text": "Too dark",
      "textSize": 24.0,
      "color": [1.0, 0.365, 0.02, 1.0],
      "width": 4.0,
      "widthSpace": "image",
      "points": [20.0, 20.0]
    }
  ]
}
```

An annotation belongs to one source and is visible on one frame only.

`kind` says what a stroke is, and what its points are: absent or `"Freehand"`,
ink along the points; `"Line"` and `"Arrow"`, the two ends, the head at the
second; `"Rectangle"` and `"Ellipse"`, two opposite corners of the shape or of
the box it fills; `"Text"`, the top left of the text, with the text in `text`
and its height in image pixels in `textSize`, and `textBackground` `true` where
it is drawn on a plate (dark behind light text, light behind dark); absent is
`false`, and a reader that does not know it draws the text alone. A kind the
reader does not know is refused like a space it does not know: the annotation is
kept verbatim, not drawn as something else. Any stroke with a kind other than
freehand makes the document version 2.

`space` and `widthSpace` are both `"image"` in version 1: points and widths are
in the pixels of the source image. A reader that meets any other value must not
draw the item, and must keep it, per the rules above. An absent space means
`"image"`.

`points` is a flat `[x, y, x, y, ...]` array. A trailing odd value is ignored.

### Markers

```
{
  "id": "b1c2d3e4f5a6b7c800000001",
  "sourceId": "ca708ac647f6600300000000",
  "name": "Intro",
  "range": {
    "start":    { "value": 96.0, "rate": 24.0 },
    "duration": { "value": 48.0, "rate": 24.0 }
  },
  "color": [0.0, 0.6, 0.0, 1.0],
  "text": "Grade is too cold from here.",
  "created": "2026-08-26T09:00:00Z",
  "author": "matthieu"
}
```

One type covers a comment on a frame (a one-frame `range` with `text`), a named
span of frames (a wider `range` with a `name`), and both at once. `name`,
`range`, `text`, `author` and `created` are each optional; a marker with no
`range` speaks about the whole review. The fields map one to one onto
OpenTimelineIO markers.

`sourceId` is the file the marker's frames are frames of, by the file's `id`,
and the marker is shown with that file. It is optional: a marker without one
is shown with every file, as the markers of a document from before DJV 3.9
are.

### Times {#times}

A marker's `range` and an annotation's `time` are about frames of a file.
`times` says whose times they are:

| `times` | Meaning |
|---|---|
| `media` | The frames' own times in their file. Written by DJV 3.9 and later. |
| `timeline` | The times of the timeline the file was played as. |
| absent | `timeline`: the document is from before DJV 3.9. |

The two are the same for a movie, and for an image sequence played with every
frame at its number. They differ for an image sequence played with its missing
frames left out (**Missing frames** set to **Skip** in the **Settings** tool),
which plays only the frames it has, end to end, and for a timeline file that is
a single clip trimmed at its head.

A document whose `times` are `timeline` is read as follows. For a timeline file
the times are converted with the timeline as it plays. For an image sequence
they are taken as frame numbers, since the document does not say whether frames
were being left out when it was written.

### Attribution

`author` is optional on both markers and annotations, and is empty when it is
not known. DJV fills it from the **Author** setting, or when that is empty from
the environment (`USERNAME` on Windows, `USER` elsewhere). It is a label, not an
identity.

Identifiers are 64 random bits plus a counter, so items written independently by
two people do not collide.

## What is not stored

Keyboard shortcuts, style, cache size, and the audio device.
