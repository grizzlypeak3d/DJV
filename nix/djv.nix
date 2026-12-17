# nix/djv.nix
{
  lib,
  stdenv,
  fetchFromGitHub,
  cmake,
  pkg-config,
  python3,
  tlrender,
  zlib,
  gtk3,
  wrapGAppsHook3,
}:
stdenv.mkDerivation {
  pname = "djv";
  version = "3.8.0+";

  src = fetchFromGitHub {
    owner = "grizzlypeak3d";
    repo = "DJV";
    rev = "faededa6725a6f9244d6376bd2489890e4b702b4";
    hash = lib.fakeHash;
  };

  nativeBuildInputs = [
    cmake
    pkg-config
    python3
    wrapGAppsHook3
  ];

  buildInputs = [
    tlrender
    zlib
    gtk3
  ];

  cmakeFlags = [
    (lib.cmakeFeature "CMAKE_BUILD_TYPE" "Release")
    (lib.cmakeBool "BUILD_SHARED_LIBS" true)
    (lib.cmakeBool "DJV_TLRENDER_PACKAGE" true)
    (lib.cmakeBool "DJV_PACKAGE_DEPS" false)
    (lib.cmakeBool "DJV_PYTHON" false)
    (lib.cmakeBool "DJV_TESTS" false)
  ];

  meta = {
    description = "Open source application for media playback and review";
    homepage = "https://github.com/grizzlypeak3d/DJV";
    mainProgram = "djv";
    platforms = lib.platforms.linux;
  };
}
