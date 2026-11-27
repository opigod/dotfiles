# zoom-xbrz

Vendored copy of <https://github.com/opigod/hyprland-zoom-xbrz>. Canonical
source, issues and install instructions live there.

The xBRZ shader is embedded at build time from
`shaders/kineticwe_upscaler.frag` via `tools/embed_shader.py`, so the built
`.so` has no runtime shader dependency. `zoom-xbrz.so` and
`src/shader_data.hpp` are generated and gitignored.

```sh
make            # build
make clean      # remove the .so and generated header
```

Loaded by `hypr/zoom.lua`.
