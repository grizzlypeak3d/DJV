# A/B comparison

A/B comparison lets you view two files (or layers) at once — useful for checking
revisions, matching color between shots, or spotting differences between
renders.

## Setting up a comparison

1. Open the files in DJV.
2. The current file is the **A** file. Mark one or more of the others as **B**
   with the **B** button in the **Files** tool, or step through them with
   **Compare > Next** and **Compare > Previous**.
3. Turn on a compare mode (see below).

Locations: **Compare** menu, **Compare** tool bar, **Files** tool

The tool bar button toggles the comparison on or off, and the arrow beside it
picks the compare mode.

**Compare > Next** (<kbd>Shift+Page Down</kbd>) and **Compare > Previous**
(<kbd>Shift+Page Up</kbd>) change the B file to the next or previous one in the
file list.

> [!NOTE]
> The wipe has handles that can be dragged in the viewport. Move the wipe by
> dragging the center, or rotate the wipe by dragging the ring. Hold **Shift**
> while rotating for steps of 45 degrees. **Compare > Wipe Handles** hides the
> handles, leaving the wipe to the mouse binding and the **Files** tool.
> **Alt** + left mouse button drags the wipe from anywhere.

## Compare modes

| Mode | What it shows | Shortcut |
|---|---|---|
| **B** | Only the **B** file | <kbd>Ctrl+B</kbd> |
| **Wipe** | A wipe between **A** and **B**, moved with its dot and turned with its ring | <kbd>Ctrl+W</kbd> |
| **Butterfly** | The same half of **A** and **B**, one mirrored, meeting in the middle |  |
| **Overlay** | **B** layered on top of **A** |  |
| **Difference** | The pixel difference between **A** and **B** |  |
| **Horizontal** | **A** and **B** side by side |  |
| **Vertical** | **A** above **B** |  |
| **Tile** | **A** and **B** as tiles; turning it on makes every other open file a **B** | <kbd>Ctrl+T</kbd> |

The modes without a shortcut can be set in the **Keyboard Shortcuts** section
of the **Settings** tool.

## Difference and gain

**Difference** shows how far apart the two files are at each pixel. **Gain**
multiplies the difference so small changes can be seen; with a value of 16 a
difference of one code value in eight bits shows as grey.

## Same size

Files with different resolutions are drawn at the size of the current file.
Turn **Same size** off to draw each file at its own size.

Locations: **Files** tool

## Sync by

Which frame of each file is shown together:

- **Start of File** — The **B** file is offset so its start aligns with the
  start of **A**.
- **Timecode** — **A** and **B** play at the same timeline time.

Still frames set as **B** files are extended to the length of the **A** file.

Locations: **Compare** menu, **Files** tool

## Comparing against the frame store {#frame-store}

**Compare > Store Frame** (<kbd>Shift+H</kbd>) keeps the current frame in the
frame store and sets it as the **B** file.

While a frame is stored, the status bar indicator's **F** is lit. The Files
tool Compare section shows the file and the time it was stored from.

**Compare > Clear Frame Store** (<kbd>Alt+Shift+H</kbd>) clears the frame store.

Locations: **Compare** menu, **Files** tool

## Comparing multiple layers

Tile mode supports multiple **B** files, which makes it handy for viewing
several layers of a single file at once. Open the file multiple times and set a
different active layer for each instance, then enable **Tile** compare mode,
which makes the other instances **B** files.

![Tile mode](assets/compare-tile.svg)

1. Set the compare mode to **Tile**
2. Set the current file and its layer
3. Pick a layer for each of the **B** files, and add or remove **B** files
