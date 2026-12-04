# Python

The libraries DJV is built from have Python bindings, and the DJV application
itself can be run, scripted and extended from Python.

## Installing

```
pip install DJV-viewer
```

That installs DJV with its Python modules for Python 3.12 or newer, on Linux,
macOS and Windows. `djv` on the command line runs the application. The pip
install has the same codecs as the packages: see
[Download and install](install.md#pip).

[Building](#building) from source gives the modules with everything compiled in.

## The modules

Four modules make up the stack:

- **feather_tk** — the [feather-tk](https://github.com/darbyjohnston/feather-tk)
  user interface toolkit: widgets, layouts, observables, and the application
  classes.
- **tlrender** — timelines, players, and file I/O, with the timeline and
  viewport widgets in the `tl.ui` submodule.
- **djv** — DJV itself: the data models in the `djv.models` submodule — files,
  settings, color, audio, viewport, and tools — and the application's widgets in
  the `djv.ui` submodule — the viewport with its HUD and color picking, and the
  color, view, settings, export, and magnify widgets.
- **opentimelineio** — the standard OTIO package.

The conventional imports:

```
import opentimelineio as otio
import feather_tk as ftk
import tlrender as tl
import djv
```

## API reference {#reference}

Each module comes with type stubs, `.pyi` files beside it, which list every
class, method and property with its signature and its description. The
descriptions are the comments in the C++ headers, which the bindings follow
closely. Editors read the stubs for completion and for help on hover, and so
does a coding agent working in a project that has the modules installed. In
Python itself, `help()` shows the signatures only: the descriptions are in the
stubs.

The same stubs, to read here:

- [feather_tk](python/feather_tk.pyi.txt) — the toolkit: images, observables,
  widgets and the application classes
- [tlrender](python/tlrender.pyi.txt) and
  [tlrender.ui](python/tlrender.ui.pyi.txt) — timelines, players, file I/O and
  rendering, and the timeline and viewport widgets
- [djv.models](python/djv.models.pyi.txt), [djv.ui](python/djv.ui.pyi.txt) and
  [djv.app](python/djv.app.pyi.txt) — DJV's models, widgets and application

About two thirds of the entries have a description. Most of the rest are fields
and constructors whose names say what they are, and the headers are the full
reference for those:
[feather-tk's](https://github.com/grizzlypeak3d/feather-tk/tree/main/lib/ftk),
[tlRender's](https://github.com/grizzlypeak3d/tlRender/tree/main/lib/tlRender)
and [DJV's](https://github.com/grizzlypeak3d/DJV/tree/main/lib/djv).

## Building {#building}

Enable Python in `etc/Config/local.cmake`:

```
set(DJV_PYTHON ON CACHE BOOL "")
```

The bindings compile against Python 3.12 or newer. They are built for Python's
stable ABI, so one build imports into any Python from 3.12 on. The launcher
below runs them with the version CMake found.

## Running

The build writes a launcher that knows the interpreter and the module paths:

```
./build-Release/bin/djv-python render.mov
```

On Windows it is a batch file under the configuration directory,
`build-Release\bin\Release\djv-python.cmd`, and it reads the libraries from the
install prefix rather than the build tree: there is no rpath there, so the
install has to have been run. The install gets a copy at `bin/djv-python`
(`bin\djv-python.cmd` on Windows) that finds everything beside itself. The
application takes an input file and the C++ application's options — see `-h` for
the list. The ones useful for scripting:

- **-compare**, **-compareMode** — open a comparison "B" file and set the mode.
  The audio, playback, directory, and color options match the C++ application;
  `djv-python -h` lists them.
- **-settingsFile**, **-logFile** — the settings and log files, which default to
  the same directory as the C++ application: `Documents/DJV/djv-python.json` and
  `.log`. Pointing these elsewhere keeps a test run out of the real settings.
- **-resetSettings** — reset the settings to their defaults.
- **-listCommands**, **-command** — the command registry, the same one the C++
  application has: every menu action is a named command, `-listCommands` prints
  them, and `-command "Playback/Seek { \"frame\": 100 }"` runs one after
  startup.
- **-exit** — start the user interface and exit without showing a window.
- **-screenshot** — write a screenshot of the window to a file and exit.

## The application

The application is available in Python as `djv.app.App`. The example in
`examples/python` starts the application and adds to it:

- `main.py` starts the application.
- `App.py` derives from the application and adds a tool and a command.
- `NotesTool.py` is the tool.

The menus, tool bars, playback, and models all come from the application; the
Python code only adds to them. Starting it:

```
context = ftk.Context()
tl.ui.init(context)
app = App.App(context, sys.argv)
if app.hasCmdLineHelp:
    sys.exit(0)
app.run()
```

The application is set up in steps, which a derived class can override:
`_modelsInit`, `_observersInit`, `_inputFilesInit`, `_uiInit`, and
`_mainWindowInit`, in that order. Register tools in `_uiInit`, and add menu items
in `_mainWindowInit`:

```
class App(djv.app.App):
    def _uiInit(self):
        djv.app.App._uiInit(self)
        info = djv.models.ToolInfo()
        info.name = "Notes"
        info.icon = "Info"
        self.getToolsModel().addTool(info)
        self.getToolWidgetFactory().addTool("Notes", NotesTool)

    def _mainWindowInit(self):
        djv.app.App._mainWindowInit(self)
        self.getCommandsModel().add("Notes/Clear", "Clear the notes.", weak(self._clearNotes))
        self._clearAction = ftk.Action("Clear Notes", weak(self._clearNotes))
        self.getMainWindow().getMenuBar().getMenu("Tools").addAction(self._clearAction)
```

A tool derives from `djv.app.IToolWidget`, which provides the title row and the
close button, and sets its content with `setWidget`. The factory creates the
tool each time it is opened:

```
class NotesTool(djv.app.IToolWidget):
    def __init__(self, context, app, mainWindow, parent=None):
        djv.app.IToolWidget.__init__(
            self, context, app, mainWindow, "Notes", "Info", "NotesTool", parent)
        self._edit = ftk.LineEdit(context)
        self.setWidget(self._edit)
```

Widgets written in Python can draw, handle the keyboard and mouse, and be drag
and drop sources or targets.

A command added to the commands model runs from the command line like the
application's own:

```
djv-python -command "Notes/Clear"
```

The models and the main window are reached through the application:

```
filesModel = app.getFilesModel()
viewport = app.getMainWindow().getViewport()
```

## Models and observers

The DJV models hold the state, and the widgets observe it. A widget changes a
model through its setters, and updates itself from an observer, not from its own
callback, so that every other view of the same state stays in step:

```
selfWeak = weakref.ref(self)
self._playerObserver = tl.PlayerObserver(
    app.observePlayer,
    lambda value: selfWeak()._playerUpdate(value))
```

- Keep the observer object by assigning it to `self`; a discarded observer
  disconnects.
- Capture `self` weakly in callbacks. A strong capture forms a cycle the garbage
  collector cannot see, so the objects are never destroyed and the settings are
  never saved. `weak()` in `App.py` wraps a bound method for use as a callback.

Option values are copies. To change one, read it, change a field, and assign it
back:

```
options = filesModel.compareOptions
options.compare = tl.Compare.Wipe
filesModel.compareOptions = options
```

## More examples {#modifying}

Smaller examples are in feather-tk's and tlRender's own `examples/python`
directories. The Python test suites, `tests/CorePyTest` and `tests/UIPyTest` in
feather-tk, `tests/tlRenderPyTest` in tlRender, and `tests/djvPyTest` here, also
show working use of most of the bound API. They run with
`python -m unittest discover tests`, or through CTest as `feather_tk-test`,
`tlrender-test`, and `djv-python-test`. `tests/capture/python.json` runs the
DJV example itself: it opens the Notes tool, types into it, and runs the
command, and CTest runs it as `djv-python-example`.
