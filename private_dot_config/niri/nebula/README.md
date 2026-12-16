# Nebula for Niri

The launcher builds the renderer at login. Fetch the default PNG with
`git lfs pull` in the dotfiles repository before applying it with chezmoi.
Install the build and runtime dependencies on Arch Linux with

```fish
sudo pacman -S --needed gcc make pkgconf gtk3 gtk-layer-shell libepoxy \
    wayland wayland-protocols jq swaybg
```

Use current Wayland protocol headers with ext-idle-notify v2. Test with
a local 16:9 image by running

```fish
~/.config/niri/nebula/start
```

For automatic startup, replace the static wallpaper command in the local
`~/.config/niri/wallpaper.kdl` with the following line. Omit the argument
to use `~/Pictures/bnb-violet-nebula-4k.png` or supply a local path.

```kdl
spawn-sh-at-startup "exec \"$HOME/.config/niri/nebula/start\""
```

The shader recolors its input. Use the original image for the intended
palette. A previously rendered frame will get colored a second time.

Both clients read `NEBULA_FPS` at startup (1–240, default 30). Set it on
the desktop launcher or the lock background command to override the target.

The desktop renderer targets one output. It pauses after five
minutes of inactivity. With one active output and a unique DRM connector
at launch, it also pauses when that connector reports power off.
If compilation or rendering fails, the launcher tries swaybg.

## Optional animated lock background

Build the background client locally after applying the files. Supply the
source directory of
[swaylock-plugin](https://github.com/mstoeckl/swaylock-plugin)
for its layer-shell XML. The tested revision was
`a0154d96d5ced96bfcda7460cfce55a7b7a48686`.

```fish
cd ~/.config/niri/nebula
make lock PLUGIN=/path/to/swaylock-plugin
```

The launcher uses the local `~/.config/swaylock/wallpaper` symlink by
default. An optional image argument overrides it. The desktop and lock
clients both load `cloud.frag` at startup.

Test in a disposable nested session with swaylock-plugin and PAM configured.
Pass this command as the value of `--command-each` in swaylock-plugin.

```sh
exec "$HOME/.config/niri/nebula/lock-background"
```

The client draws the background only. The locker handles authentication
and the input indicator. The swaylock-effects clock and filters do not
carry over. The desktop launcher and Niri lock bindings remain independent.
