# nix/feather-tk.nix
{
  lib,
  stdenv,
  fetchFromGitHub,
  cmake,
  pkg-config,
  sdl3,
  freetype,
  libpng,
  lunasvg,
  nlohmann_json,
  zlib,
  nativefiledialog-extended,
  libGL,
  gtk3,
  plutovg,
}:

stdenv.mkDerivation {
  pname = "feather-tk";
  version = "0.21.0-unstable-2026-12-15";

  src = fetchFromGitHub {
    owner = "grizzlypeak3d";
    repo = "feather-tk";
    rev = "d32fae1e13950f1b4ef86f2752e615d360e1bcea";
    hash = "sha256-2yAuFp4FgdRCFkLyLklv0gBhqi/zP+djhyNFgRKEUX4=";
  };

  nativeBuildInputs = [
    cmake
    pkg-config
  ];

  # the installed ftkConfig.cmake find_dependency()s these for consumers
  propagatedBuildInputs = [
    sdl3
    freetype
    libpng
    lunasvg
    plutovg
    nlohmann_json
    zlib
    nativefiledialog-extended
    gtk3
    libGL
  ];

  cmakeFlags = [
    (lib.cmakeFeature "CMAKE_BUILD_TYPE" "Release")
    (lib.cmakeBool "BUILD_SHARED_LIBS" true)
    (lib.cmakeFeature "ftk_API" "GL_4_1")
    (lib.cmakeBool "ftk_SDL2" false)
    (lib.cmakeBool "ftk_SDL3" true)
    (lib.cmakeBool "ftk_nfd" true)
    (lib.cmakeBool "ftk_GPU" true)
    (lib.cmakeBool "ftk_PYTHON" false)
    (lib.cmakeBool "ftk_TESTS" false)
    (lib.cmakeBool "ftk_EXAMPLES" false)
  ];

  meta = {
    description = "Lightweight C++ UI toolkit";
    homepage = "https://github.com/grizzlypeak3d/feather-tk";
    license = lib.licenses.bsd3; # verify
    platforms = lib.platforms.linux;
  };
}
