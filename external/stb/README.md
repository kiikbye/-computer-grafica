# stb

Vendored from the upstream [nothings/stb](https://github.com/nothings/stb) project.
`stb_image.h` loads PNG data; `stb_image_write.h` writes actual OpenGL framebuffer captures.
Both files include the upstream dual MIT/public-domain license in their source.

Downloaded 2026-11-20 from the upstream master branch; this repository contains the exact files used for the build.

SHA-256:

- `stb_image.h`: `dfc2aadda6295f67f677587773f25e5bf8c8ad427ed0db7c518525c91e72e020`
- `stb_image_write.h`: `5d89edc8bffd848f3e138b2a1dbec67aadbed591894bde16ade7c83dc233af9b`

`stb_easy_font.h` was added on 2026-12-07 for the week14 SRS on-screen labels.
It generates ASCII glyph quads, converted to triangles for OpenGL Core.
Upstream source and license are included. SHA-256:
`f26a20fbbf1aee3e270a83d1e69ecc2a66eb9415aee718f2b7f58da5d6704848`.
