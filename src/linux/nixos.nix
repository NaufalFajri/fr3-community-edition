# NixOS: the program needs the usual /lib64 loader, which NixOS doesn't have, and SDL 3 and the Vulkan loader from Nixpkgs instead of ours.
{ pkgs ? import <nixpkgs> { } }:

pkgs.buildFHSEnv {
  name = "fr3_de";
  runScript = pkgs.writeShellScript "fr3_de" ''
    export LD_LIBRARY_PATH=${pkgs.lib.makeLibraryPath [ pkgs.sdl3 pkgs.vulkan-loader ]}
    exec ./fr3_de "$@"
  '';
}
