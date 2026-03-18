# shell.nix
{ pkgs ? import <nixpkgs> {} }:

pkgs.mkShell {
  buildInputs = with pkgs; [
    sdl3
    pkgconf
    pkg-config
    cmake
    xorg.libX11
    xorg.libXrandr
    xorg.libXcursor
    xorg.libXxf86vm
    xorg.libXi
    xorg.libXinerama
    xorg.xorgproto
    xorg.libXext
    xorg.libXScrnSaver
    xorg.libXtst
  ];

   LD_LIBRARY_PATH="${pkgs.xorg.libX11}/lib:${pkgs.xorg.libXrandr}/lib:${pkgs.xorg.libXxf86vm}/lib:${pkgs.xorg.libXi}/lib";
}
