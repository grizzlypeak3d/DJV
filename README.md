[![License](https://img.shields.io/badge/License-BSD%203--Clause-blue.svg)](https://opensource.org/licenses/BSD-3-Clause)
[![Build Status](https://github.com/grizzlypeak3d/DJV/actions/workflows/ci-workflow.yml/badge.svg)](https://github.com/grizzlypeak3d/DJV/actions/workflows/ci-workflow.yml)
[![PyPI](https://img.shields.io/pypi/v/DJV-viewer.svg)](https://pypi.org/project/DJV-viewer/)

# ![DJV Icon](https://raw.githubusercontent.com/grizzlypeak3d/DJV/main/etc/Icons/DJV_Icon_32.png)&nbsp;DJV

DJV is a free, open source media player built for professional image review. Real-time, high bit-depth EXR playback, A/B comparison, OTIO color management and more. 
Never compromise on your renders again.

**[DJV Studio](https://grizzlypeak3d.com/djv-studio/?utm_source=github&utm_medium=readme&utm_campaign=djv-studio)**, the commercial version of
DJV, adds H.264, HEVC, ProRes and AAC playback and Blackmagic Design video
output.

Features:
* Support for high resolution and high bit depth images
* A/B comparison with wipe, overlay, and difference modes
* Timeline support with OpenTimelineIO
* Color management with OpenColorIO
* Multi-track audio with variable speed and reverse playback
* Experimental support for USD files
* Available for Linux, macOS, and Windows

Example of two images being compared with a wipe:

![Screenshot](https://raw.githubusercontent.com/grizzlypeak3d/DJV/main/etc/Images/djv_screenshot1.png)

Example of two images being compared with a horizontal layout:

![Screenshot](https://raw.githubusercontent.com/grizzlypeak3d/DJV/main/etc/Images/djv_screenshot2.png)


## Downloads

Packages for Linux, macOS, and Windows are on the
[releases page](https://github.com/grizzlypeak3d/DJV/releases). DJV can also
be installed with pip, for Python 3.12 or newer:

```
pip install DJV-viewer
djv
```

**The packages and the pip install have no H.264, HEVC, ProRes, DNxHD, DV
or AAC**, the codecs that need a patent license, so a camera movie does not
open out of the box. To play those:

* use [DJV Studio](https://grizzlypeak3d.com/djv-studio/?utm_source=github&utm_medium=readme&utm_campaign=djv-studio), which includes them
* install FFmpeg and [point DJV at it](https://grizzlypeak3d.github.io/DJV/formats.html#ffmpeg)
* build from source, where the codecs are compiled in

[Download and install](https://grizzlypeak3d.github.io/DJV/install.html) has the
requirements for each platform and for Python.


## Building

DJV is built with CMake. A super build is provided that builds the
dependencies and then DJV, driven by a script per platform:

```
sh DJV/sbuild-linux.sh
sh DJV/sbuild-macos.sh
DJV\sbuild-win.bat
```

The system packages each platform needs, the options, and building against
a distribution's own packages are in the documentation:
https://grizzlypeak3d.github.io/DJV/building.html


## More

* [Documentation](https://grizzlypeak3d.github.io/DJV/index.html)
* DJV is built with the [tlRender](https://github.com/grizzlypeak3d/tlRender)
  and [feather-tk](https://github.com/grizzlypeak3d/feather-tk) libraries
