#!/usr/bin/env bash
# Starts the game on NixOS. The first start downloads what it needs from Nixpkgs.
set -e
cd "$(dirname "$0")"
environment=$(nix-build --no-out-link nixos.nix)
exec "$environment/bin/fr3_de" "$@"
