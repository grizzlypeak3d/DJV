# Settings

## Settings/Save

Save the settings. Settings are also saved on exit.

## Settings/Reset

Restore settings to default values.

## Settings/AudioBufferFrames

The size of the audio buffer to request. A value of zero uses the default.

Increase this if the audio breaks up or crackles during playback. Smaller
values reduce the audio latency.

Changes apply once all files are closed, or at the next start.

## Settings/CacheVideo

Memory for decoded video frames.

The total memory used by the application will generally be one to two
gigabytes larger than the cache.

## Settings/CacheAudio

Memory for decoded audio, separate from the video cache.

## Settings/PacedPlayback

Pace playback to the display: while playing, the picture is presented once
each refresh of the display, which keeps the motion even. On macOS and
Windows, with the secondary window on another display, each window is paced
to its own.

On by default on macOS and Windows. Turn it off if playback appears to
stutter.

## Settings/FileBrowserFloating

Show the file browser in a separate window.

Takes effect the next time the file browser is opened.

## Settings/NativeFileDialog

The native file dialog is not available in this build.

## Settings/OTIOSpatial

Use the spatial coordinates in OTIO files to position and size the images.

* None: Ignore the spatial coordinates.
* Coordinates: Use the spatial coordinates where clips provide them.
* Normalize: Use the spatial coordinates, and display clips without them at
  the size of the first clip. Use this to play clips of differing resolutions
  at the same size.

## Settings/OTIOCompat

Enable workarounds for timelines that may not conform exactly to
specification.

## Settings/SeqAudio

Open audio files for image sequences.

* None: Do not open audio files.
* Ext: Find audio files by extension.
* Filename: Specify the file name to open.

## Settings/SeqAudioExtensions

List of audio file extensions to search for.

Example: .wav .mp3

## Settings/SeqAudioFileName

Audio file name to open.

## Settings/SeqMaxDigits

Maximum number of digits allowed in a frame number.

## Settings/MissingFrames

What to show for missing frames in a sequence.

* Error: The frame does not read.
* Hold: Repeat the nearest frame before it.
* Black: A blank frame.
* Skip: Leave it out.
* Gaps: Leave a hole so the gaps show on the timeline.

Skip and Gaps apply to image sequences opened on their own, and reopen the
file.

## Settings/MissingFrameIndicator

Draw a cross over missing frames (Hold and Black).

## Settings/MouseTool

What the left mouse button or a finger does.

## Settings/WheelScale

How much one wheel click zooms, in the viewport and the timeline. The "-" and
"=" keys zoom by a factor of two regardless.

## Settings/PlayEveryFrame

Wait for each frame rather than skip the ones that are not ready in time.
Media that cannot play in real time plays slower, with every frame shown. The
audio is silent.

## Settings/DecodeSize

The size pictures are decoded at for playing: their own, or a half, a quarter
or an eighth of it each way. Smaller pictures take less memory, so more frames
fit in the cache, and some formats decode faster. Automatic is the picture's
own size unless what reads it knows this machine cannot keep up. Exports are
always made at the picture's own size.

## Settings/Author

Who the markers and drawings are by. Leave it empty for the user name of the
account.

## Settings/StartAtZero

Start times at zero instead of the media's start frame or timecode. The
duration does not change.

## Settings/YUVToRGB

Convert YUV to RGB on the CPU when reading.

When disabled, YUV frames are kept and converted on the GPU.

## Settings/HardwareDecoding

Use the GPU to decode video when possible.

Falls back to software decoding automatically when hardware decoding is
unavailable.

Takes effect the next time a file is opened.

## Settings/HardwareDecoding2

Hardware decoding is not available.

## Settings/MergeAudio

Play a file's mono audio streams as the channels of one track. Broadcast
files, such as XDCAM MXF, carry each channel as its own stream.

When disabled, only the first stream plays.

Takes effect the next time a file is opened.

## Settings/DecodeThreads

Number of threads used for decoding. Set to 0 to choose the thread count
automatically.

## Settings/FFmpegCommand

Location of the ffmpeg command, used for files the built-in FFmpeg cannot
decode and for exporting movies.

## Settings/FFprobeCommand

Location of the ffprobe command.

## Settings/ShortcutClear

Clear the shortcut

## Settings/ShortcutsSearch

Search the shortcuts

## Settings/Shortcuts

Click a shortcut to change it. Each action has a primary and a secondary
shortcut.

## Settings/CacheMax

The maximum cache size available for this machine.

## Settings/RendererMetal

The renderer used by the windows. HDR needs Metal.

Starting with "-renderer OpenGL" draws with OpenGL whatever is set here.

## Settings/RendererVulkan

The renderer used by the windows. HDR needs Vulkan.

Starting with "-renderer OpenGL" draws with OpenGL whatever is set here.

## Settings/CommandNotFound

DJV did not find "{0}". A name on its own is looked for on the system path; to
use a command that is not there, give its location.

## Settings/CommandFound

Where DJV found "{0}".
