# Nebula for Niri

The launcher builds the renderer at login and uses a machine-local RGB or
RGBA image. Install the build and runtime dependencies on Arch Linux with

```fish
sudo pacman -S --needed gcc make pkgconf gtk3 gtk-layer-shell libepoxy \
    wayland wayland-protocols jq swaybg
```

Use current Wayland protocol headers with ext-idle-notify v2. Test with
a local 16:9 image by running

```fish
~/.config/niri/nebula/start ~/Pictures/Wallpapers/nebula-4k.png
```

For automatic startup, replace the static wallpaper command in the local
`~/.config/niri/wallpaper.kdl` with the following line. Omit the argument
to use `~/Pictures/Wallpapers/nebula-4k.png` or supply a local path.

```kdl
spawn-sh-at-startup "exec \"$HOME/.config/niri/nebula/start\""
```

The shader recolors its input. Use the original image for the intended
palette. A previously rendered frame will get colored a second time.

The renderer targets one output at about 15 FPS. It pauses after five
minutes of inactivity. With one active output and a unique DRM connector
at launch, it also pauses when that connector reports power off.
If compilation or rendering fails, the launcher tries swaybg.
