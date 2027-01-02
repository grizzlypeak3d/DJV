## 3.9.0

Changes:
* Add a Scopes tool: waveform, RGB waveform, RGB parade, vectorscope, and
  histogram.
* The Displays tool has the viewport's OpenColorIO display and view, and
  says the path the picture takes to each display.
* Vulkan is the default renderer on Linux and Windows; OpenGL is used where
  it cannot start.
* Paced playback paces the main and secondary windows each to its own
  display, for displays with different refresh rates (Metal and Vulkan).
* Add a decode size setting: pictures can be decoded at a half, a quarter,
  or an eighth of their size for playing, so more frames fit in the cache
  (#412).
* Movies follow the Academy Software Foundation encoding guidelines more
  closely: 4:2:2 and 4:2:0 color is read and written where the standards
  put it, and the FFmpeg command presets keep their color description with
  FFmpeg 7.1 and later. The HEVC and VP9 command presets and the AV1 preset
  write 10-bit, and HDR movies are written with the BT.2020 matrix.
* The Information tool shows the file's size, and for an image sequence
  the size of the current frame's file (#1000).
* The duration is highlighted in the in/out range's color while it shows
  the range's duration (#989).
* The Color tool is arranged by what each setting is for: OCIO, Input, Look,
  Adjust, and Display. Each section's title says what it does to the picture,
  and for a timeline the input is the current clip's.
* The LUT is chosen from the ones in its folder, and the arrow keys go
  through them. Color > Previous LUT and Next LUT do the same (#694).
* Color adjustments are added one at a time.
* The Color tool has tabs, to switch between different settings.
* With OpenColorIO on, a Pre-Config LUT and the negative are applied to the
  picture as it came, before its input color space. The negative leaves
  what is transparent as it is.
* Every tool fits in a panel 280 points wide.
* A sequence export can write the markers' frames alone, a still for each
  marker (#1001).
* Detect Cuts also marks the first frame, so that every clip starts with a
  marker.
* Markers and drawings stay with their frames when an image sequence's
  missing frames are skipped.
* A marker belongs to the file it was made on, and is shown with that file
  alone. Closing a file removes its markers and drawings.
* The timeline zooms in steps, each twice or half the zoom, and its
  thumbnails and waveforms fade in as they are read.
* The color picker and the HUD show colors to three decimal places (#1015).
* Add audio level meters to the Audio tool (#710).
* The color picker can average a block of pixels, write its values as
  8, 10, 12, or 16-bit code values, and read the scene color, before the color
  management (#951).
* The color picker keeps its color when another file is shown.
* Add View > Normalize, which stretches each channel of the picture by its
  own range, for looking at data such as depth, positions, or object IDs.
* Pictures with 32-bit integer channels are drawn (#1016).
* Add a histogram to the Levels adjustment in the Color tool, with handles to
  drag for the input low, gamma, and high, and an Auto button.
* The color picker shows its luminance only for PQ pictures and HDR windows.
* The Magnify tool outlines the picked pixel, and a pixel can be picked in the
  magnified view (#629).
* Text fields move and delete by word, with Ctrl and the arrow keys,
  Backspace, and Delete (Option on macOS). A double click selects a word and
  a triple click the line (#935).
* Compare > Tile shows all of the open files when it is turned on (#997).
* The file browser opens in the folder last used for the same kind of file,
  so choosing a LUT no longer changes where media is opened from (#694).
* The command line takes an image sequence named with a printf frame number
  ("render.%04d.exr"), "-noSequences" opens a frame as the single image it
  is, and "-frameStep" opens every so many frames of a sequence (#607).
* The cursor is a hand while the Review select tool is active, and the
  stroke under it has a faint frame (#991).
* The drawing tools are on the View tool bar with the mouse tools, and the
  button shows the tool that is on (#991). Closing the Review tool no longer
  turns drawing off.
* A right click anywhere in the main window shows the same menu, of all the
  window's parts.
* While the tools panel is hidden no tool is shown as open, and a tool's
  button shows the panel again.
* The secondary window fits the picture by default. Zoom, in the Displays
  tool, chooses between that and the same view as the viewport. The mouse
  no longer zooms or pans the secondary window (#767).
* Library updates:
    - FFmpeg 9.1
    - OpenColorIO 2.6.0
    - OpenEXR 3.5.5
    - OpenImageIO 3.2.3
    - OpenJPH 0.33.0
    - yaml-cpp 0.9.0
    - pystring 1.2.0
    - SDL 3.4.22
    - FreeType 2.15.0
    - zlib 1.4
    - libjpeg-turbo 3.2.1
    - LibRaw 0.22.3
    - aom 3.15.3
    - SVT-AV1 4.3.1
    - OpenAPV 1.1.3.0
    - minizip-ng 4.2.2
    - lunasvg 3.5.0
    - Native File Dialog Extended 1.4.1

Fixes:
* Fix for image sequences of many thousands of files being slow to list in
  the file browser and to open (#1002).
* Fix for the clipping warning drawing a line along the picture's edge at
  some zooms (#1014).
* Fix for the clipping warning missing black and white pixels beside other
  values with OpenGL (#1015).
* Fix for a pen's side button set to the middle click opening the context
  menu on macOS.
* Fix for a crash showing thumbnails of OpenEXR files with 32-bit integer
  channels (#1016).

## 3.8.1

Changes:
* Library updates:
    - libpng 1.6.59
    - expat 2.11.0
* Images larger than the maximum GPU texture size now report an error when
  opened.

Fixes:
* Fix for straight alpha read as premultiplied from PNG, TIFF, and other image
  formats (#993).
* Fix for no timecode in movies exported with the FFmpeg command line
  presets: H.264, H.265, VP9, and AV1 (#996).
* Fix for GIFs played at the wrong frame rate (#992, #998).
* Fix for CMAKE_INSTALL_LIBDIR being ignored (#1003).
* Fixes for cross-compiling with Python, feather-tk, and tlRender (#1004).
* Fix for errors shown for unreadable movies in a folder (#1005).
* Fix for crushed controls in the file browser when the window was made
  small (#1006).
* Fix for the clipping warning not marking pure black and white at its default
  levels (#1007).
* Fix for a crash opening OpenEXR files with the data window beside the display
  window (tlRender #158).
* Fix for -in, -out, and -seek going to the wrong frames when -speed is given
  (#1011).
* Fix for Smart App Control blocking parts of the Windows installer and
  uninstaller.

## 3.8.0

Changes:
* Add line, arrow, rectangle, ellipse, and text annotations.
* Annotations can be selected, moved, resized, recolored, and deleted.
* Add an onion skin for showing the annotations on the neighboring frames:
  up to five on either side, or the nearest frames with annotations.
* Annotations and markers record an author name, set in the settings.
* A marker's name and frames can be edited in the Review tool.
* Annotations can be burned into exported images and movies.
* Freehand annotations follow pen pressure.
* A pen's eraser can delete annotations.
* Annotations show on the secondary window as they are drawn.
* Annotation widths and text sizes scale with the picture, so they look the
  same at any resolution.
* Exports are queued and run in the background. The file being exported can
  be closed to free up memory (#947).
* A ring beside the status indicator shows the export progress, a finished
  export can be opened from the queue, and the export times are shown
  (#964, #968, #976).
* New GPU renderers for Metal and Vulkan, chosen in Settings > Graphics or
  with the -renderer command line option. Metal and Vulkan support HDR
  displays. Metal is the default on macOS; Vulkan is experimental on Linux
  and Windows. On older Macs with AMD graphics, such as the 2013 Mac Pro,
  OpenGL may play more smoothly.
* Add a Displays tool for controlling a secondary window, including full
  screen and OpenColorIO settings.
* Faster playback of large 10 and 12-bit movies, such as 8K DNxHR.
* Add Timeline > Detect Cuts, for marking the cuts with automatic detection.
* Add a frame store, Compare > Store Frame, for comparing against a stored
  frame (#627).
* Add Playback > Play Every Frame, for media that cannot play in real time:
  playback waits for each frame rather than skipping it, with the audio
  silent (#123).
* Add File > Export Still, for exporting the current frame (#696).
* The documentation now contains an llms.txt for AI assistants.
* Add a frame guide and safe areas, in the View menu and the View tool
  (#962).
* Add a widget to control the compare wipe (#957, #966, #967).
* Add View > Data Window, an outline of an OpenEXR file's data window.
* The Information tool shows the OpenEXR header of every part of a file, for
  the current frame, and more attribute types.
* The Information tool shows a movie's container, codec, and stream details:
  profile, FourCC, bit rate and depth, field order, rotation, HDR mastering
  metadata, and the audio channel layout.
* The Python modules' type stubs describe each class and method, and the
  documentation has them as a Python API reference.
* Read WebP images, still and animated (#867).
* Read HEIC and HEIF images on macOS.
* Movies can be exported as WebM, with AV1, or VP9 through the FFmpeg command
  line (#866).
* Show Display P3 colors on wide-gamut displays with the GPU renderer.
* Faster playback of RGB images, such as PNG sequences and 16-bit RGB
  movies, with NVIDIA graphics.
* With the display scale on Auto, each window adjusts to the display it is on
  (#732).
* The thumbnails in the timeline and the Files tool are shown through the
  color settings, each in its own file's color space.
* The file browser says how many frames a sequence is missing, and the
  Information tool which ones.
* Add a mouse tool option for choosing what the left mouse button does: pan,
  compare wipe, color picker, or frame shuttle.
* The status indicator shows a letter for each group of options (view,
  color, compare, frame store, audio), showing which are in use.
* Add a Start at Zero option to the time units, for starting times at zero
  instead of the media's start frame or timecode (#958).
* Exported JPEG, PNG, and TIFF images include ICC profiles.
* The Export tool offers the FFmpeg command line presets only when the
  installed ffmpeg has their encoder (#949).
* System Information shows the FFmpeg command line's version for writing as
  well as reading (#949).
* The log ends with a line saying how the program ended: a clean exit, an
  error, or a crash with a backtrace.
* The Color Picker shows the luminance in nits.
* Add a Dither view option.
* Double clicking the view frames the image.
* Audio > Volume Up and Volume Down step by 5% (#649).
* The minimum macOS version is 12 (Monterey), on Apple silicon and Intel.
* Library updates:
    - FFmpeg 9.0.2

Fixes:
* Fix for uneven playback: the picture is now paced to the display, each
  frame chosen for the refresh it is shown at; Settings > Graphics > Paced
  playback, on by default on macOS and Windows (#178).
* Fix for jumping one second at 23.976, 29.97, and 59.94 fps landing a frame
  short (#720).
* Fix for jumps past the in or out point wrapping around (#659).
* Fix for an image sequence in a timeline with a different frame rate
  playing at the timeline's rate (tlRender #128).
* Fix for OTIO media referenced by file URLs with a Windows drive letter, as
  Hiero writes them (tlRender #143).
* Fix for the current frame being cut off when it has more than six digits
  (#959).
* Fix for the status indicator's tooltip showing "Compare: Compare" (#969).
* Fix for Close All resetting the compare settings (#970).
* Fix for playlists being listed in the recent files, which opened them as
  one timeline; they are in File > Recent Playlists (#979).
* Fix for Ctrl+Tab not being accepted as a keyboard shortcut (#980).
* Fix for a playlist dropped on the window, or opened with File > Open,
  playing as one timeline; it opens into the file list (#986).
* Fix for playback popping with the GPU renderer on slower graphics cards:
  each frame's picture came a moment after its time.
* Fix for the HUD jumping sideways when a missing frame is shown.
* Fix for file dialogs on Windows hiding under a full screen window, which
  looked like a hang.

## 3.7.7

Fixes:
* Fix for DJV not starting on Windows 11 with Smart App Control on ("Bad
  Image"): the libraries in the Windows packages are signed now.

## 3.7.6

Changes:
* The startup dialog has been replaced with an interactive tour.
* Add a HUD option for showing the LUT name.
* The playlist and review menu items show their file extensions.
* The keyboard shortcuts table has grid lines.
* The aspect ratio types are named in full: Pixel Aspect Ratio (PAR) and
  Display Aspect Ratio (DAR).
* Review files open in DJV from the Finder on macOS.

Fixes:
* Fix for OTIO image sequences being read one frame off when the
  available range does not start at the start frame.
* Fix for the "View/ZoomReset" command not working from the command line.
* Fix for 29.97 non-drop frame timecode being shown as drop frame.
* Fix for images not being centered when switching between files of
  different sizes.
* Fix for the marker list not following the next and previous marker.
* Fix for adding a marker when the Markers section is collapsed.
* Fix for presentation mode staying on when the last file is closed.
* Fix for the image not updating when moving outside the in/out points.
* Fix for review files not opening when dropped on the window.
* Fix for OTIO files with markers from older versions of OpenTimelineIO not
  opening.

## 3.7.5

Changes:
* Add an option for showing multiple timelines in compare mode.
* Movies, PNG, and OpenImageIO files are written as 8-bit or 16-bit depending
  on the image type.
* Export now has options for specifying the width or a custom size.
* Add a tile layout option to the file browser.
* Add a recent files dialog.
* Add options for clearing recent files.
* The reload shortcut is now Ctrl+R, and the recent files dialog is
  Ctrl+Shift+R.
* The Windows packages are signed.

Fixes:
* Fix for the levels of 10-bit and deeper YUV movies read as RGB.
* Fix for playback with audio starting one frame early.
* Fix for thumbnails of files that are overwritten.
* Fix for a crash when a Python script exits on Linux.
* Fix for slow playback and export on Linux when the window is covered.
* Exports round the output movie size to an even number (except for source and
  custom settings).

## 3.7.4

Changes:
* Add a macOS package for Intel.

## 3.7.3

Changes:
* Add GIF export.
* Save window size and position.
* Runtime OpenGL detection.

Fixes:
* Fix for slow movie playback on Macs with AMD graphics.

## 3.7.2

Changes:
* Add PipeWire to the Linux package and Python wheel.

Fixes:
* Fix for the audio buffer size setting.

## 3.7.1

Fixes:
* Fix for ffmpeg/ffprobe error messages in the file browser.
* Fixes for PyPI audio and Wayland support.

## 3.7.0

Changes:
* Settings and logs move to the application support directory.
* System Information shows the settings path, log path, and Linux desktop.
* The Linux package has a desktop entry and icons.
* The HUD shows the file name of the current image of a sequence.
* Opening one image of a sequence starts playback at that image.
* OTIOZ bundle media can be read with the FFmpeg command line.
* The status bar shows the highlighted menu item's tooltip.
* The Python bindings use nanobind.
* Building requires C++20.
* CineForm movies can be read and written.
* Hovering the timeline shows a preview of the frame under the cursor.
* Exposure and soft clip are in the Color section of the Color tool.
* Individual audio channels can be played.
* The status indicator shows the options in use, and clicking one shows
  its controls.
* The cache sizes and the FFmpeg thread count can be set from the command
  line.
* Automatic OCIO input color spaces follow all of the configuration's file
  rules, including the default rule.
* Movies can be exported as APV.
* Movies can be exported from the command line with the Export/Movie
  command, and -offscreen runs without showing the window.
* Added global toggle and reset for color controls.
* The OCIO environment variable is used to initialize the OCIO settings.
* Add a -mediaReference command line option.
* The view's color buffer defaults to RGBA F16.
* Removed custom font settings, a CJK font is now bundled with the application.
* The window title shows the review or file name. Contributed by timurhai.
* The FFmpeg settings show the ffmpeg and ffprobe commands.
* Movies can be exported to Matroska files: FFV1, AV1, H.264, HEVC, and
  VP9 are written to ".mkv".
* Style updates.
* The left and right arrow keys move between the menus.
* The file browser filters by kind of file: images, movies, audio, and so
  on.
* Gestures are supported on touch screens.
* Library updates:
    - FFmpeg 9.0.1
    - OpenAPV 1.1.1.0

Fixes:
* The heads up display no longer reports the color and pixel of a file
  that has been closed.
* A file with a mono audio stream per channel plays all of the channels.
* A still image paired with an audio file lasts as long as the audio.
* Settings fixes for running multiple application instances.
* Clearing the drawing on a compared frame also clears the "B" strokes.
* A tilt wheel no longer zooms the view.
* The window is drawn while it is being resized on macOS and Windows.
* A movie's start timecode is found when a subtitle or other data track
  comes before its timecode track.
* Opening many files at once no longer reads every one of them.
* Color management no longer slows playback when the timeline shows
  thumbnails; a regression in 3.6.0.
* Enlarging with High Quality no longer shows resize artifacts.
* USD support, removed in 3.6.0, is back in source builds.
* High Quality filtering no longer softens pictures shown or exported at
  their own size.
* Audio no longer crackles when playing faster or slower.
* A playlist restores a tiled comparison with all of its files.
* The Settings tool's Reset button also resets the renderer.

## 3.6.0

Changes:
* Add review sessions and annotations, contributed by MattRM2.
* Add playlists.
* Directories can be opened with a wildcard filter and a depth.
* Reloading an image sequence picks up new frames.
* The file list can be reordered by dragging.
* Add Python bindings and a full Python version of DJV as an example.
* Add support for reading camera raw formats (CR3, NEF, ARW, DNG, and others).
* Add support for reading OpenEXR files with HTJ2K compression.
* Automatic OCIO input color spaces, including the OpenEXR "colorInteropID"
  attribute.
* The LUT can be applied inverted for ICC monitor profiles.
* Mouse wheel actions can be remapped for zooming and scrubbing.
* Movie and image sequence exports carry color information.
* Add thumbnails to the file browser.
* The file browser can be opened in a window of its own.
* The file browser can be driven from the keyboard.
* The FFmpegCmd plugin is merged into the FFmpeg plugin as a fallback.
* Add presets for movie exports.
* Movies can be exported with the FFmpeg command line application.
* AV1 support now works on Windows.
* The Information tool shows the file name and directory.
* The color pickers gain a palette of preset colors, and remember which
  tab was used.
* Library updates:
    - OpenColorIO 2.5.2
    - OpenEXR 3.4.15
    - OpenImageIO 3.1.16.0
    - libtiff 4.7.2

Fixes:
* A warning is shown when comparing files that do not overlap in time.
* The color corrections are applied in linear when the OCIO configuration
  names a scene_linear role.
* The keypad's Enter key works like the Return key.
* File information showed a frame rate of zero for movies whose container
  declares it as "0/0".
* Fixes for anamorphic movies.

## 3.5.0

Changes:
* Add support for OTIO multiple media references.
* Add support for OTIO spatial coordinates.
* Add support for partial image sequences.
* Add support for reading SVG files.
* Add audio export.
* Add a "butterfly" compare mode.
* Remove "A" compare mode and make the other compare modes toggles.
* Add support for exporting A/B comparisons.
* Add a gain to the difference comparison, so that differences too small to
  see at their own size can be brought up.
* Group the information tool into video, audio, and file metadata, with the
  video first, and show the format of the file next to the format it is
  decoded to.
* Movie exports carry the start timecode of the range that was exported.
* Add high quality image scaling options.
* Multiple tools can be opened at the same time.
* Add a waveform height option.
* Add an image negative option.
* Add custom aspect ratios.
* Add a center marker option.
* Add more grid and HUD options.
* Add an option for whether the magnify tool tracks the view.
* Multiple files can be opened with the file browser.
* Add the NotoSansCJKsc-Regular font for basic CJK text rendering.
* Add more OpenEXR attributes.
* Add the JPEG file format to export options.
* Add a FFmpeg option to enable hardware decoding for compatible files.
* Add the aom library for AV1 decoding support (macOS and Linux).
* Allow the "Escape" key to be used for keyboard shortcuts.
* Add image I/O library versions to the system information.
* Performance improvements.
* Style updates.
* Library updates:
    - FFmpeg 8.1.2
    - OpenImageIO v3.1.14.0
    - subprocess

Fixes:
* Add the file extensions ".avif" and ".mxf" to the FFmpeg command plugin.
* Fix the duration of movies read with the FFmpeg command plugin.
* Fix metadata with multiple lines overlapping other entries in the
  information tool.
* Fix opening image sequences whose name ends with a hyphen before the frame
  number, e.g. "shot-0001.exr".
* Fix exported image sequences being numbered from zero rather than with the
  frame numbers the export tool shows, which also kept the overwrite warning
  from appearing when exporting a range twice.
* Fix the macOS application not starting after being renamed.
* Fixes for the grid and outline in compare mode.
* Fixes to prevent cache usage exceeding 100%.
* Fixes for log file failures.


## 3.4.2

Fixes:
* Fix for FFmpeg command on macOS.


## 3.4.1

Fixes:
* Build fixes.


Changes:
## 3.4.0

Changes:
* Movies can now be decoded using the ffmpeg command line application.
* Custom fonts can be added to support different languages.
* Add a setting to start playback when opening files.
* Add settings for the thumbnail cache.
* Add text selection to the information, messages, and system log tools.
* Add auto-scroll to the messages and system log tools.
* Move status bar indicators into a popup widget.
* General performance improvements.
* USD support has been removed from the packages, but is still available when building from source.
* Library updates:
    - FFmpeg 8.1
    - SVT-AV1 v4.0.1
    - USD v26.03

Fixes:
* Mouse focus fixes for zooming the viewport and timeline.
* Image sequence fix for the built-in file browser.
* Image sequence fix for files in the same directory with similar names, e.g.,
  "asteroid_V01" and "asteroid_V02".


## 3.3.4

Features:
* Add a button for switching playback loop mode.
* Switch compare mode to "A" if there is only a single file open.

Fixes:
* Fix directory selection for exports.
* Fix flipped export for images and image sequences.
* Fix for YUV->RGB conversion.
* Fix for overlay compare mode.
* Fix for timeline thumbnails shortcuts.
* Fix for window "Float On Top" option.
* Fix for values being clamped to 0.0-1.0 in the color picker tool.
* Fix for contrast control in the color tool.


## 3.3.3

Features:
* Add the escape key for closing the secondary window.

Fixes:
* Fix flipped export.
* Fix tools tooltips.


## 3.3.2

Features:
* Add pixel and mouse binding labels to the color picker and magnifier tools.
* Both the color picker and magnifier update when picking with the mouse.
* Add status bar indicators for displaying when mirroring is enabled.
* Add the version number to the window title.
* Add a command line flag to print the version.
* Add a dialog for displaying system information.

Fixes:
* Fix for keyboard shortcuts search box.
* Fix for window title bar appearing off screen.
* Fix for video levels.


## 3.3.1

Fixes:
* macOS package fixes.


## 3.3.0

Features:
* The built-in file browser can now display image sequences as a single item
  with frame range.
* The command line now accepts file sequences like "render.#.exr".
* The tab key can now be assigned to shortcuts (e.g., Ctrl+Tab and
  Ctrl+Shit+Tab for changing the current file).
* Add the "Extra 1" and "Extra 2" buttons to the mouse settings.
* Add a frame shuttle scale to the mouse settings.
* Changed the default mouse settings: left button = frame shuttle, middle
  mouse button = pan
* Add primary and secondary keyboard shortcuts.
* Add a search box for keyboard shortcut settings.
* Add the OCIO configuration name to the color tool.
* Hide the path for the OCIO and LUT file names in the color tool.
* Add a magnify tool.
* Add grid labels.
* The playback speed can be increased and decreased by pressing forward or
  reverse multiple times.
* Add status bar indicators to display whether color controls, the audio sync
  offset, or the output device are enabled.
* Remove text eliding from the tab bar and HUD file names.
* Library updates:
    - SDL2 release-2.32.10

Fixes:
* Fix compare overlay and difference flipping the image.
* Fix middle and right mouse buttons that were swapped in the settings.
* Fix the mouse settings to only show the "Command" key on macOS.
* Fix for the clipboard that was causing excessive CPU usage on Gnome.
* Fix for compiling on Rocky 8.
* Fix for keyboard shortcuts in the secondary window.


## 3.2.1

Fixes:
* macOS package fixes.


## 3.2.0

Features:
* SDL2 support for window creation and input handling.
* Support for OpenImageIO.
* Signed macOS packages.
* Library updates:
    - tlRender 0.13.0
    - feather-tk 0.5.0
    - OpenTimelineIO v0.18.0
    - OpenColorIO v2.5.0
    - OpenEXR v3.3.6
    - Imath 3.2.1
    - FFmpeg 8.0
    - USD v25.11
    - libpng v1.6.50
    - libjpeg-turbo 3.1.1
    - OpenSSL 3.5.2
    - curl 8_15_0
    - freetype 2-14-1
    - minizip 4.0.10

Fixes:
* Fix application closing when window is minimized.
* Fix outline with alpha blend modes.
* Fix outline rendering underneath grid.
* Fix display scale values.
* Add the units to the audio sync offset label.
* Fix opening file associations on macOS.
* Fixes for keyboard mapping and number pad.
* Fixes for building with CMake 4.x versions.
* Fix for cached frames wrapping around the timeline.


## 3.1.1

Features:
* Make the timeline minimized by default.
* Add sample data for testing.

Fixes:
* Make the default color buffer RGBA_F32.
* More fixes for OpenColorIO settings.


## 3.1.0

Features:
* Add support for the OCIO environment variable and built-in OCIO configurations.
* Add more speed options.
* Add buttons to clear keyboard shortcuts.
* Add a setting for whether the file browser shows hidden files.
* Add position and zoom controls to the view tool, and a zoom control to the tool bar.
* Make the timeline ticks more visible.
* Add a keyboard shortcut (Ctrl+G) for enabling the grid.
* Add a keyboard shortcut (Ctrl+N) for toggling whether OCIO is enabled.
* Add a keyboard shortcut (Ctrl+K) for toggling whether the LUT is enabled.
* Add a Windows NSIS package.
* Use the current playback speed and layer when exporting.
* Add a setting for which mouse button is used for panning, compare wipe, color picker, and frame shuttle.
* Add a setting for scaling the mouse wheel zoom in the viewport and timeline.
* Add a button to manually save the settings.

Fixes:
* Fix for image sequences with uppercase file extensions.
* Fix for building with BMD support.
* Fix for OCIO settings not saving.
* Fix the timeline duration on the bottom tool bar to show the in/out range.
