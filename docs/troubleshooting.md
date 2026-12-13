# Troubleshooting

If something isn't working, the log is the first place to look.
**Tools > System Log** shows it and has a **Copy** button; the file itself is in
the application support directory, and **Help > System Information** shows the
path.

If DJV fails to start, run it from the command line to see startup errors:

```
djv -log
```

If the application is misbehaving, try resetting the settings:

- Delete the settings file in the application support directory;
  **Help > System Information** shows the path
- Or pass the **-resetSettings** flag on the command line

If the window is blank or drawn wrongly after choosing another **Renderer** in
the **Graphics** section of the **Settings** tool, start DJV with OpenGL and
change the setting back:

```
djv -renderer OpenGL
```

The log and **Help > System Information** show the renderer, graphics device,
and driver in use.

If playback stutters, try turning **Paced playback** off, or on, in the
**Graphics** section of the **Settings** tool. The environment variable
`FTK_DISPLAY_PACED`, `0` or `1`, overrides the setting:

```
FTK_DISPLAY_PACED=0 djv
```

On Linux under X11, the NVIDIA driver times every window's drawing to one
display, the primary one unless told otherwise. With **Paced playback** on:

- One window plays evenly on a display with the same refresh rate as that
  display.
- One window on a display with another refresh rate drops or repeats a frame
  at intervals: every 17 seconds or so with 59.94 Hz beside 60 Hz. The
  driver's `__GL_SYNC_DISPLAY_DEVICE` environment variable names the display
  to use, as `xrandr` lists it:

  ```
  __GL_SYNC_DISPLAY_DEVICE=DP-2 djv
  ```

- With the secondary window open, playback can be uneven in either window,
  whatever the displays' refresh rates.

On older Macs with AMD graphics, such as the 2013 Mac Pro, playback with Metal
can flash or hitch; choosing **OpenGL** for the **Renderer** in the **Graphics**
section of the **Settings** tool may play more smoothly. The renderer takes
effect the next time DJV is started.

If an image is shown without color management while OCIO is on, the file may
declare a color space that the configuration does not have. The **Color** tool
shows the declared name followed by "(not in the configuration)". Choose the
**Input** color space in the **Color** tool, or assign one to the file's
extension.

## Smart App Control and DJV 3.8.0

With Smart App Control on, installing or uninstalling DJV 3.8.0 can show
messages that `UserInfo.dll`, `System.dll` or `InstallOptions.dll` were
blocked; DJV still installs and runs. Uninstalling can leave DJV in the list
of installed apps, with an uninstaller that fails. To remove the entry, run
this in PowerShell as an administrator:

```
Remove-Item -Recurse -Force -ErrorAction SilentlyContinue 'HKLM:\SOFTWARE\WOW6432Node\Microsoft\Windows\CurrentVersion\Uninstall\DJV 3.8.0', 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\DJV 3.8.0'
```

## "Open with" on Windows

If choosing DJV in the **Open with** dialog brings the dialog straight back
instead of opening the file, Windows may have an entry for a version of DJV that
has been removed. Starting DJV once from the Start menu usually fixes it. If
not, clear the entry:

```
powershell -NoProfile -Command "Remove-Item -Recurse -Force 'HKCU:\Software\Classes\Applications\djv.exe'"
```

Then choose DJV from **Open with** again.
