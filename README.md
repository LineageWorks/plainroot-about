# plainroot-about

`plainroot-about` is a small standalone About PlainrootDE application built
with `plainroot-toolkit` and `plainroot-ui`. It introduces the project, its design
principles, and the roles of the shared libraries.

## Build

Build `plainroot-core`, `plainroot-wayland`, `plainroot-ui` (0.34.17 or later),
`plainroot-render`, `plainroot-gfx-vulkan`, and `plainroot-toolkit` first. Configure this project with
their uninstalled Meson metadata so source changes do not require installation:

```sh
meson setup builddir --prefix=/usr \
  -Dpkg_config_path="$(realpath ../plainroot-toolkit/builddir/meson-uninstalled),$(realpath ../plainroot-ui/builddir/meson-uninstalled),$(realpath ../plainroot-wayland/builddir/meson-uninstalled),$(realpath ../plainroot-gfx-vulkan/build/meson-uninstalled),$(realpath ../plainroot-render/build/meson-uninstalled),$(realpath ../plainroot-core/builddir/meson-uninstalled)"
meson compile -C builddir
```

Run it from a Wayland session with `./builddir/plainroot-about`. The toolkit
resolves an ordered set of installed system fonts using the active language,
then the renderer falls back by script when a face lacks glyph coverage. An
alternate font file can be passed as the first argument; system fonts remain
available for fallback.

From the PlainrootDE workspace, select a locale for the About app with
`just --set locale ru run-about`. `just run-about` defaults to English; use
`just --set locale system run-about` to follow the session locale. The selector
accepts `system`, `en`, `de`, `ru`, `ar`, or `he`.
Arabic and Hebrew select right-to-left UI direction. The descriptions wrap
within the window. When the page overflows, focus it to scroll with Page Up,
Page Down, Home, and End.
The app follows the selected generated theme through `plainroot-toolkit`,
including startup selection and later `ActiveTheme` and `ColorScheme` changes.
If settings are unavailable, its built-in theme remains active.

## License

Copyright © 2026 Alexei Nasra. This project is licensed under the GNU General Public License, version 3 or any later version. See [LICENSE](LICENSE).
