# Review

![Review tool](assets/review-tool.svg)

A *review* is a saved session: the files, the comparison, and the feedback, in a
`.djvr` file that reopens in one step. A review stores:

- The open files, including any separate audio, the active layer, and each
  file's speed, current frame, and in/out range.
- The active tab (the **A** file) and the comparison setup: mode, **B** files,
  wipe, overlay, and the relative/absolute time mode.
- The viewport state: framing, pan, and zoom.
- Color and display state: OCIO, LUT, display, background, foreground, aspect
  ratio, and HUD.
- The interface: the open tool panels.
- The feedback: markers and drawings.

Personal preferences, such as keyboard shortcuts, style, cache size, and the
audio device, are not stored in a review.

**Review > Save** (<kbd>Ctrl/Cmd+Alt+S</kbd>) and **Review > Save As (.djvr)**
write the session to a review; **Review > Open (.djvr)**
(<kbd>Ctrl/Cmd+Alt+O</kbd>) opens one, and **Review > Recent** lists the last
few. Opening a review replaces the current session. File paths are stored
relative to the `.djvr` when possible, so a review can be moved together with
its media; files that cannot be found are reported in the **Messages** tool.

Reviews can also be opened from the command line:

```
djv session.djvr
```

A review written by a newer version of DJV is not opened. The file format is
described in [Review file format](review-format.html).

The window title shows the open review's name, with a trailing `*` while it has
unsaved changes. **Review > Close** closes the review and returns DJV to its
startup state, prompting to save first if there are unsaved changes. Closing the
last open file also closes the review.

While a saved review has unsaved changes, DJV keeps an autosave backup. If the
application does not exit cleanly, the next launch offers to recover them.

Locations: **Review** menu, **Review** tool

## Building a review

The **A** file is the primary source: playback, timing, and the timeline follow
it. Make it the file the review is about, and use **B** files for what it is
compared against:

1. Open the primary source first, so it becomes **A**.
2. Open the files to compare against, and mark them as **B**.
3. Choose the comparison mode: **Tile** for more than one **B** file.
4. Save the review.

**Tile** is the only mode with more than one **B** file; in the other modes
choosing a second **B** file replaces the first.

## Drawing

The **Drawing** section of the **Review** tool draws on the current frame. A
drawing belongs to the file it was made on: it is shown, and marked on the
timeline, with that file, and closing a file removes its drawings.

Selecting a tool turns drawing on, and clicking it again turns it off. The tools
are the pen, line, arrow, rectangle, ellipse, text, eraser, and select; they are
also in the **Review** menu and on the **View** tool bar, whose button shows the
tool that is on. Hold <kbd>Shift</kbd> while dragging to keep lines
and arrows to multiples of 45 degrees, rectangles square, and ellipses round;
**Review > Square and Straight Shapes** does the same without a key.

On a touch screen a finger draws, and two fingers pan and zoom the view. With a
pen, freehand strokes follow the pen pressure, and the eraser end of the pen
erases. Drawings also show on the secondary window as they are made.

Text is written where it is clicked: type, then press <kbd>Return</kbd> to keep
it or <kbd>Escape</kbd> to discard it. Clicking elsewhere also keeps it. It is
edited like a text field, with the arrow keys, <kbd>Home</kbd>, <kbd>End</kbd>,
and <kbd>Shift</kbd> to select. While typing, letter keys go into the text
instead of triggering shortcuts.

The select tool picks a stroke: click it, and drag to move it. Lines, arrows,
rectangles, and ellipses have a handle at each end to drag. While a stroke is
selected, the color and sizes change it, <kbd>Delete</kbd> removes it, and a
double click or <kbd>Return</kbd> edits text. The cursor is a hand while the
select tool is active, and the stroke under it has a faint frame.

![A selected arrow, with its frame and the handles at its two ends](assets/review-handles.svg)

The color, width, and text size apply to the next stroke and to the selected
one. Sizes scale with the picture, so a stroke looks the same on a proxy and on
the full resolution media. **Review > Undo Drawing** (<kbd>Ctrl/Cmd+Z</kbd>) and
**Review > Redo Drawing** (<kbd>Ctrl/Cmd+Shift+Z</kbd>, or <kbd>Ctrl+Y</kbd> on
Windows and Linux) undo and redo strokes, and **Review > Clear Drawing** removes
every stroke on the frame.

Text is drawn on a background so it can be read over any picture.
**Review > Text Background** turns it off and on.

**Review > Onion Skin** shows the drawings on the frames before and after,
faded. The **Review** tool sets how many frames on either side, and whether they
are the neighboring **Frames** or the nearest **Drawings**.

![Onion skin: the previous frame's arrow and text, faded, behind this frame's rectangle](assets/review-onion-skin.svg)

To include the drawings in an export, turn on **Burn in drawings** in the
**Export** tool. Drawings are signed with the **Author** from the settings, or
the user name of the account when that is empty.

Locations: **Review** menu, **Review** tool

## Markers

Feedback is written as *markers*, listed in the **Review** tool. Each marker is
on a frame or a range of frames, with a color, and optionally a name and text.
A marker belongs to the file it was made on: the **Review** tool and the
timeline show the current file's markers, and closing a file removes its
markers.

- **Review > Add Marker** adds a marker on the current frame, and
  **Review > Add Range** one for the timeline in/out points.
- **Review > Previous Marker** and **Review > Next Marker** (<kbd>Alt+Left</kbd>
  / <kbd>Alt+Right</kbd>) go from one to the next.
- Click a marker to go to it, and double click to edit it. The arrow keys move
  through the list, <kbd>Return</kbd> edits, and <kbd>Delete</kbd> removes.
- While editing, the marker's time and name can be changed as well as its text.
  A name is a short label, such as a scene number for a cut found by
  **Timeline > Detect Cuts**.

Markers are drawn on the timeline in their colors.

Locations: **Review** menu, **Review** tool

## Import and export

Markers are standard OpenTimelineIO markers. **Review > Import** opens a `.otio`
timeline as a review, with its markers as the feedback.
**Review > Export Markers (.otio)** writes the current file's markers to a
`.otio` file, with each marker's text in its comment.

Locations: **Review** menu
