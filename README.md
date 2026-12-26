# streambar
streambar is a compositor-agnostic Wayland status bar aiming to be lightweight by using Cairo rendering directly, as opposed to a GUI toolkit. Adding a Lua config is in the works. This will make the bar highly customizable in the future.

## Features
- workspaces
- clock
- network status
- CPU
- memory
- free disk space

## Installation

### Nix Users
Keep in mind that using `nix run` and installing streambar requires flakes, which are not enabled by default.

To use them, make sure you add `experimental-features = nix-command flakes` to `~/.config/nix/nix.conf`.

Or, if you are a NixOS user, then write `nix.settings.experimental-features = [ "nix-command" "flakes" ];`.

---
For a Nix user just wanting to try out the bar, using `nix run` is probably the easiest path:

```sh
nix run github:exalone-dev/streambar
```

If you would like to install using plain Nix, then use `nix profile install`:

```sh
nix profile install github:exalone-dev/streambar
```

Or for NixOS and home-manager users wanting to add streambar to their Nix configuration, first start with defining a flake input:

```nix
inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
    streambar = {
        url = "github:exalone-dev/streambar";
        inputs.nixpkgs.follows = "nixpkgs";
    };
};
```

And then, for NixOS add it to your `environment.systemPackages` like so:

```nix
environment.systemPackages = [
    inputs.streambar.packages.${pkgs.stdenv.hostPlatform.system}.default
];
```

Or, if you are a home-manager user:

```nix
home.packages = [
    inputs.streambar.packages.${pkgs.stdenv.hostPlatform.system}.default
];
```

### Building from Source

Dependencies:

- C++20 compiler (GCC 13+ or Clang)
- meson
- ninja
- pkg-config
- wayland-scanner
- wayland
- cairo
- pango
- wayland-protocols (at least v1.40)

If all the dependencies are installed on your system, then run the following commands:

```sh
git clone https://github.com/exalone-dev/streambar
cd streambar
meson setup build
meson compile -C build
sudo meson install -C build
```

## Runtime Requirements
- Wayland compositor that supports wlr-layer-shell (most compositors but NOT GNOME)
- optional protocols: ext-workspace-v1 (for workspaces), and fractional-scale-v1 + viewporter (for sharpness on scaled displays)
- only tested on mangowm (reports from other compositors welcome)

## Current Limitations

- single monitor only
- cannot click to change workspaces
- no config file: adjustments must be made in source
- Linux only, BSD planned

## License

GPL-3.0-or-later, see [LICENSE](LICENSE).

Copyright (C) 2026 exalone-dev
