# Building from source

DJV is built with CMake. The required dependencies can either be built with the
*super build* script, or, on Linux, provided by system packages.

Build options go in `etc/Config/local.cmake`, which is not tracked by git. For
example:

```
# Enable full codec support.
set(TLRENDER_FFMPEG_MINIMAL OFF CACHE BOOL "")

# Enable USD (Universal Scene Description) support. Building USD also
# requires Python 3.
set(TLRENDER_USD ON CACHE BOOL "")
```

For the number of build jobs, export `CMAKE_BUILD_PARALLEL_LEVEL`.

Precompiled headers are on by default: the standard library headers are
compiled once per library rather than once per file. To build without them,
set `ftk_PCH` to `OFF` in `local.cmake`, or export `FTK_PCH=OFF`.

## Linux

Requirements: Git, CMake 3.31, and pkg-config.

### Debian and Ubuntu

Install the system packages:

```
sudo apt-get install build-essential git cmake pkg-config xorg-dev libglu1-mesa-dev mesa-common-dev mesa-utils libasound2-dev libpulse-dev libva-dev libdrm-dev libwayland-dev wayland-protocols libxkbcommon-dev libegl1-mesa-dev libdecor-0-dev
```

The Wayland packages are optional; without them SDL is built with X11 only and
runs through XWayland on a Wayland desktop.

### Rocky 9

```
sudo dnf install git pkgconf-pkg-config libX11-devel libXrandr-devel libXinerama-devel libXcursor-devel libXi-devel mesa-libGL-devel pipewire-devel libva-devel libdrm-devel wayland-devel wayland-protocols-devel libxkbcommon-devel mesa-libEGL-devel libdecor-devel
```

Rocky 9 comes with CMake 3.26, but OpenTimelineIO needs 3.31 or later. Install
a newer CMake with pip (or the installer from cmake.org), and put it on the path
ahead of the system's:

```
pip3 install --user "cmake<4"
export PATH=$HOME/.local/bin:$PATH
```

### Rocky 8

```
sudo dnf install git pkgconf-pkg-config libX11-devel libXrandr-devel libXinerama-devel libXcursor-devel libXi-devel mesa-libGL-devel pipewire-devel libva-devel libdrm-devel wayland-devel wayland-protocols-devel libxkbcommon-devel mesa-libEGL-devel
```

Rocky 8 also needs a newer compiler:

```
sudo dnf install gcc-toolset-13
```

Enable the compiler for each shell:

```
scl enable gcc-toolset-13 bash
```

NVIDIA hardware decoding loads the driver's CUDA library at run time. On RHEL
family systems that is a separate package:

```
sudo dnf install nvidia-driver-cuda-libs
```

### Build

Clone the repository and run the super build script:

```
git clone https://github.com/grizzlypeak3d/DJV.git
sh DJV/sbuild-linux.sh
```

Run the application:

```
build-Release/bin/djv/djv DJV/etc/SampleData/BART_2021-02-07.0000.jpg
```

### Raspberry Pi

The Raspberry Pi 5 builds with the Debian packages above.

DJV automatically falls back to OpenGL ES 3.0 when running on the Pi. To make
OpenGL ES 3.0 the default, add to `etc/Config/local.cmake`:

```
set(ftk_API "GLES_3" CACHE STRING "")
```

The `FTK_GL_API` environment variable can also be used to set the OpenGL
version. It is how OpenGL ES is tested on a desktop:

```
FTK_GL_API=GLES_3 build-Release/bin/djv/djv
```

Some of the largest files take close to 1 GB of memory each to compile, so on an
8 GB board the build is limited to three jobs:

```
CMAKE_BUILD_PARALLEL_LEVEL=3 sh DJV/sbuild-linux.sh
```

The AV1 and APV libraries are among the slowest dependencies to build, and can
be left out to save time. Without libaom there is no AV1 playback: FFmpeg's own
AV1 decoder works only with hardware decoding.

```
set(TLRENDER_AOM OFF CACHE BOOL "")
set(TLRENDER_SVTAV1 OFF CACHE BOOL "")
set(TLRENDER_OPENAPV OFF CACHE BOOL "")
```

What differs from a desktop:

- OpenGL ES has no 16-bit textures, so images with 16 bits per channel, and
  video with more than 8, are not displayed.
- There is no hardware decoding: the Pi's only video decoder is for HEVC, and
  FFmpeg does not support it without Raspberry Pi's patches. Video is decoded on
  the CPU.

## macOS

Requirements: Git, Xcode, CMake 3.31, and pkg-config (`brew install pkgconf`).

Clone the repository and run the super build script:

```
git clone https://github.com/grizzlypeak3d/DJV.git
sh DJV/sbuild-macos.sh
```

Run the application:

```
build-Release/bin/djv/djv DJV/etc/SampleData/BART_2021-02-07.0000.jpg
```

These aliases are convenient for switching between architectures:

```
alias arm="env /usr/bin/arch -arm64 /bin/zsh --login"
alias intel="env /usr/bin/arch -x86_64 /bin/zsh --login"
```

## Windows

Requirements:

- Git ([git-scm.com](https://git-scm.com))
- Visual Studio 2022
- CMake 3.31
- NASM ([nasm.us](https://www.nasm.us)) for compiling FFmpeg and libjpeg-turbo
- MSYS2 ([msys2.org](https://www.msys2.org)) for compiling FFmpeg
- Strawberry Perl ([strawberryperl.com](https://strawberryperl.com/)) for
  compiling AOM and network support
- Python 3.11 for compiling USD
- NSIS ([nsis.sourceforge.io](https://nsis.sourceforge.io/Main_Page)) for
  packaging

Open the Visual Studio command console "x64 Native Tools Command Prompt for VS
2022", found in the Start menu in the "Visual Studio 2022" folder.

Clone the repository and run the super build script:

```
git clone https://github.com/grizzlypeak3d/DJV.git
DJV\sbuild-win.bat
```

Run the application:

```
set PATH=%CD%\install-Release\bin;%PATH%
build-Release\bin\djv\Release\djv DJV\etc\SampleData\BART_2021-02-07.0000.jpg
```

## The GPU renderer {#gpu-renderer}

DJV supports OpenGL, Metal, and Vulkan for rendering; HDR needs Metal or Vulkan.
Metal is the default on macOS and Vulkan on Linux and Windows; where they cannot
start, OpenGL is used. The renderer is chosen in the **Graphics** section
of the **Settings** tool, or on the command line with `-renderer GPU` (Metal or
Vulkan) or `-renderer OpenGL`.

The build options are `ftk_GPU` and `TLRENDER_GPU`, which
`etc/Config/default.cmake` turns on except for OpenGL ES. To turn them on in an
existing build directory:

```
cmake -S DJV -B build-Release -Dftk_GPU=ON -DTLRENDER_GPU=ON
```

The super build builds SDL with its Metal and Vulkan drivers and, for Vulkan,
glslang, which compiles the shaders. At run time Vulkan needs the system's
loader and a driver: on Debian and Ubuntu, `libvulkan1` and
`mesa-vulkan-drivers`. When the chosen renderer is not available, a message is
added to the log and OpenGL is used instead.

More information on the renderer: `lib/ftk/GPU/README.md` in feather-tk and
`lib/tlRender/GPU/README.md` in tlRender.

## Updating a checkout {#updating}

The super build script checks out the submodules the first time it runs, but
does not update them after that. After pulling, update them to the commits DJV
uses:

```
git -C DJV pull
git -C DJV submodule update --init --recursive
```

Then run the super build script again.

When a dependency changes, for example a new version of FFmpeg, take it out of
the build, with what is built on it and the files it installed, and build
again:

```
python3 DJV/deps/tlRender/etc/SuperBuild/clean.py FFmpeg
```

A clean build is needed only in some cases:

- When the compiler is updated: remove `ftk-Release`, `tl-Release`,
  `build-Release`, and `install-Release`, and build again.
- When an option in `etc/Config/local.cmake` changes: the same, since the
  options apply to the dependencies as well as to DJV.
- When a build that was working fails to link, or the application misbehaves
  after an update: remove `build-Release` and build again. feather-tk, tlRender,
  and DJV are all built there, so this takes much less time than the
  dependencies.

## System packages

On Linux the dependencies can come from the distribution's packages instead of
the super build, the way a distribution would package DJV. Ubuntu 26.04 is the
first release with all of them, and continuous integration builds this way
there.

Install the packages:

```
sudo apt-get install build-essential git cmake pkg-config xorg-dev libglu1-mesa-dev mesa-common-dev mesa-utils libasound2-dev libpulse-dev libva-dev libdrm-dev libwayland-dev wayland-protocols libxkbcommon-dev libegl1-mesa-dev libdecor-0-dev zlib1g-dev libpng-dev libfreetype-dev nlohmann-json3-dev libsdl3-dev libimath-dev libopenexr-dev libopencolorio-dev libopenimageio-dev openimageio-tools libopentimelineio-dev libminizip-ng-dev libavcodec-dev libavdevice-dev libavformat-dev libavutil-dev libswresample-dev libswscale-dev
```

Then build with the script, which also builds the two dependencies that have no
package (lunasvg and subprocess.h):

```
git clone --recursive https://github.com/grizzlypeak3d/DJV.git
sh DJV/etc/Linux/build-system.sh DJV Release
```

What differs from the super build:

- The distribution's OpenTimelineIO is 0.18.1. Markers carry an RGBA color from
  0.19, so a review saved by this build writes marker colors as the default
  named color, and reads named colors.
- The super build patches FFmpeg so that media past 2 GB inside an OTIOZ bundle
  can be read; the distribution's FFmpeg is unpatched, and such an entry does
  not open.
- The codecs are whatever the distribution's FFmpeg carries, rather than the
  packages' minimal set.

For packaging, with the same options in feather-tk and tlRender:

- `CMAKE_INSTALL_LIBDIR` is the directory the libraries and the CMake packages
  are installed to, `lib` unless it is given.
- `ftk_RESOURCE` is the path of an `ftk-resource` executable that runs on the
  machine doing the building, for cross-compiling. It is built from
  `bin/ftk-resource` in feather-tk. The Python type stubs are left out of a
  cross build.
