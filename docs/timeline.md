# Timeline

The timeline is the strip under the view: the frames of the current file, where
the current frame is, the in and out points, what is in the cache, and the
markers. Clicking or dragging in it changes the current frame.

![Timeline](assets/timeline.svg)

The current frame is the red vertical line. The in/out range is represented by
the blue line at the top of the timeline. The cache is represented by the green
and purple lines. Markers, from a review or from an OTIO file, are drawn at
their frames; see [Markers](reviews.html#markers).

## Moving around

- **Change the current frame** — Left mouse button, clicking or dragging
- **Zoom** — Mouse wheel, a pinch, or the <kbd>-</kbd> and <kbd>=</kbd>
  keys, each step twice or half the zoom
- **Frame the whole timeline** — <kbd>Backspace</kbd>, or
  **Timeline > Frame View**
- **Pan** — Middle mouse button

From a script, `Timeline/Zoom` sets the zoom in pixels per second, e.g.,
`-command 'Timeline/Zoom { "value": 100 }'` (see [Automation](automation.html)).

**Timeline > Auto Scroll** keeps the current frame in sight while playing,
scrolling the timeline as it goes. **Timeline > Scroll Bars** shows scroll bars
for a zoomed timeline.

Locations: **Timeline** menu

## Scrubbing

Scrubbing while playing pauses playback while the mouse button is held, and
playback resumes when it is released.
**Timeline > Stop Playback When Scrubbing** stops playback instead.

While playback is stopped, resting the cursor on the timeline shows a preview of
the frame under it. **Timeline > Hover Preview** turns it off.

Locations: **Timeline** menu

## Tracks and media

By default, the timeline is minimized and shows only the first video and audio
track. **Timeline > Minimize** turns that off to show every track.

The video thumbnails and audio waveforms can be shown and sized independently:
**Timeline > Video Thumbnails**, **Timeline > Audio Waveforms**, and their sizes
under **Timeline > Video Thumbnail Size** and
**Timeline > Audio Waveform Size**. **Timeline > Track Media** (<kbd>C</kbd>)
turns both on or off at once. Turning them off saves space and improves
performance.

Locations: **Timeline** menu

## Detecting cuts

**Timeline > Detect Cuts** finds the cuts in the current file and adds a marker
at each, for a movie or image sequence that is a whole edit, and one at the
first frame, so that every clip starts with a marker. It asks first for the
markers' name and color, and remembers them for next time.
**Review > Previous Marker** and **Review > Next Marker** (<kbd>Alt+Left</kbd> /
<kbd>Alt+Right</kbd>) then step from cut to cut; see
[Markers](reviews.html#markers).

It reads every frame in the in/out range, with a progress dialog to cancel it,
while playback carries on. Frames that already have a marker are skipped, so
running it again adds only new cuts. Markers it got wrong can be edited or
deleted like any others.

It finds hard cuts. Dissolves are not found, and flashes or strobing can add
false cuts.

From a script, `-command 'Timeline/DetectCuts'` (see
[Automation](automation.html)); from Python, `tl.detectCuts()` in the tlrender
module (see [Python](python.html)).

Locations: **Timeline** menu

## Comparing timelines

**Timeline > Compare Timelines** shows the timeline of each file being compared
under the current file's. It is off by default. See
[A/B comparison](compare.html).

Locations: **Timeline** menu
