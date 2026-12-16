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

## Eclipse lock screen

The Niri launcher uses a patched swaylock-plugin for the clock and halo.
Keep swaylock-effects installed for fallback. Build on Linux with Meson,
Ninja, patch, PAM, Pango, Cairo, libxkbcommon and the dependencies above.

```fish
cd ~/.config/niri/nebula
set tmp (mktemp -d)
set src $tmp/src
git clone https://github.com/mstoeckl/swaylock-plugin.git $src
git -C $src checkout a0154d96d5ced96bfcda7460cfce55a7b7a48686
patch -d $src -p1 < eclipse.patch
make lock PLUGIN=$src
meson setup $tmp/build $src --buildtype=release -Dpam=enabled \
    -Dman-pages=disabled --prefix=/usr/local --sysconfdir=/etc
ninja -C $tmp/build
install -m755 $tmp/build/swaylock-plugin build/swaylock-eclipse
```

Link `~/.config/swaylock/wallpaper` to the local PNG. On Arch, if
`/etc/pam.d/swaylock-plugin` is absent, review `$src/pam/swaylock-plugin`
against the working swaylock policy before installing it there as root
(mode 0644). Test unlocking before relying on idle lock. Remove the
temporary directory after setup. Rebuild both binaries after patch changes.
