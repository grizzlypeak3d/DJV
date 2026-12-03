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
the **Graphics** section of the **Settings** tool, start DJV with OpenGL, which
draws whatever is set, and change the setting back:

```
djv -renderer OpenGL
```

The log and **Help > System Information** say what is drawing, and with which
graphics device and driver.

If playback stutters, try turning **Paced playback** off, or on, in the
**Graphics** section of the **Settings** tool; it takes effect at once. It is on
by default on macOS and Windows. The environment variable `FTK_DISPLAY_PACED`,
`0` or `1`, overrides the setting:

```
FTK_DISPLAY_PACED=0 djv
```

On older Macs with AMD graphics, such as the 2013 Mac Pro, playback with Metal
can flash or hitch; choosing **OpenGL** for the **Renderer** in the **Graphics**
section of the **Settings** tool may play more smoothly. The renderer takes
effect the next time DJV is started.

If an image is shown without color management while OCIO is on, the file may
declare a color space that the configuration does not have. The **Color** tool
shows the declared name followed by "(not in the configuration)". Choose the
**Input** color space in the **Color** tool, or assign one to the file's
extension.

## "Open with" on Windows

If choosing DJV in the **Open with** dialog brings the dialog straight back
instead of opening the file, the entry Windows keeps for DJV is naming a version
that has been removed. Windows writes that entry itself the first time a file is
opened with DJV and never revisits it, so it outlives the install it was written
for. Clearing it lets the entry the installer writes take over:

```
powershell -NoProfile -Command "Remove-Item -Recurse -Force 'HKCU:\Software\Classes\Applications\djv.exe'"
```

Then choose DJV from **Open with** again. DJV 3.7.0 and later puts these entries
right itself each time it starts, including the ones **Always use this app**
leaves, so starting DJV once from the Start menu is usually enough. The command
is for when it is not.
