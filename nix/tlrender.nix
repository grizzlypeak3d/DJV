# nix/tlrender.nix
{
  lib,
  stdenv,
  fetchFromGitHub,
  cmake,
  pkg-config,
  feather-tk,
  subprocess-h,
  zlib,
  imath,
  nlohmann_json,
  minizip-ng,
  opentimelineio,
  opencolorio,
  openexr,
  openimageio,
  ffmpeg,
  lunasvg,
}:
stdenv.mkDerivation {
  pname = "tlrender";
  version = "0-unstable-2026-12-15";

  src = fetchFromGitHub {
    owner = "grizzlypeak3d";
    repo = "tlRender";
    rev = "d3113a98c7ba1fa706829b96edcd71f54379670f";
    hash = "sha256-WLGPgT9sWO1MtQjqcRp7OsNCTZb+4MoolpIeBIY6qr4=";
  };

  nativeBuildInputs = [
    cmake
    pkg-config
  ];

  # propagated: tlRenderConfig.cmake find_dependency()s these for consumers
  propagatedBuildInputs = [
    feather-tk
    zlib
    imath
    nlohmann_json
    minizip-ng
    opentimelineio
    opencolorio
    openexr
    openimageio
    ffmpeg
    lunasvg
  ];
  buildInputs = [ subprocess-h ];

  cmakeFlags = [
    (lib.cmakeFeature "CMAKE_BUILD_TYPE" "Release")
    (lib.cmakeBool "BUILD_SHARED_LIBS" true)
    (lib.cmakeBool "TLRENDER_FTK_PACKAGE" true)
    (lib.cmakeBool "TLRENDER_PROGRAMS" false)
    (lib.cmakeBool "TLRENDER_EXAMPLES" false)
    (lib.cmakeBool "TLRENDER_TESTS" false)
    (lib.cmakeBool "TLRENDER_USD" false)
    (lib.cmakeBool "TLRENDER_PYTHON" false)
  ];

  meta = {
    description = "Library for building playback and review applications for VFX, film and animation";
    homepage = "https://github.com/grizzlypeak3d/tlRender";
    platforms = lib.platforms.linux;
  };
}
