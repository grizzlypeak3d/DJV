# flake.nix
{
  description = "DJV – media playback and review";

  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";

  outputs =
    { self, nixpkgs }:
    let
      systems = [
        "x86_64-linux"
        "aarch64-linux"
      ];
      forAll = f: nixpkgs.lib.genAttrs systems (system: f system nixpkgs.legacyPackages.${system});
      scope =
        pkgs:
        pkgs.lib.makeScope pkgs.newScope (final: {
          subprocess-h = final.callPackage ./nix/subprocess-h.nix { };
          feather-tk = final.callPackage ./nix/feather-tk.nix { };
          tlrender = final.callPackage ./nix/tlrender.nix { };
          djv = final.callPackage ./nix/djv.nix { };
        });
    in
    {
      packages = forAll (
        system: pkgs:
        let
          s = scope pkgs;
        in
        {
          inherit (s)
            subprocess-h
            feather-tk
            tlrender
            djv
            ;
          default = s.djv.overrideAttrs { src = self; };
        }
      );

      devShells = forAll (
        system: pkgs: {
          default = pkgs.mkShell {
            inputsFrom = [ self.packages.${system}.default ];
            packages = [ pkgs.mesa-demos ];
          };
        }
      );
    };
}
