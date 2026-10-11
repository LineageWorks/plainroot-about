# lattice-about

`lattice-about` is a small standalone About Lattice Desktop application built
with `lattice-toolkit` and `lattice-ui`. It introduces the project, its design
principles, and the roles of the shared libraries.

## Build

Build `lattice-core`, `lattice-wayland`, `lattice-ui`, `lattice-render`,
`lattice-gfx-vulkan`, and `lattice-toolkit` first. Configure this project with
their uninstalled Meson metadata so source changes do not require installation:

```sh
meson setup builddir --prefix=/usr \
  -Dpkg_config_path="$(realpath ../lattice-toolkit/builddir/meson-uninstalled),$(realpath ../lattice-ui/builddir/meson-uninstalled),$(realpath ../lattice-wayland/builddir/meson-uninstalled),$(realpath ../lattice-gfx-vulkan/build/meson-uninstalled),$(realpath ../lattice-render/build/meson-uninstalled),$(realpath ../lattice-core/builddir/meson-uninstalled)"
meson compile -C builddir
```

Run it from a Wayland session with `./builddir/lattice-about`. The app looks
for DejaVu Sans or Liberation Sans in common system font directories. An
alternate font can be passed as the first argument.

From the LatticeDesktop workspace, select a locale for the About app with
`just --set locale ru run-about`. Use `just run-about` to follow the session
locale. The selector accepts `system`, `en`, `de`, `ru`, `ar`, or `he`.
Arabic and Hebrew select right-to-left UI direction. Mixed-direction layout
with Latin project names still needs end-to-end visual verification.

## License

Copyright © 2026 Alexei Nasra. This project is licensed under the GNU General Public License, version 3 or any later version. See [LICENSE](LICENSE).
