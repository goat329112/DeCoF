# Optional graphics texture pack

This guide describes the texture override paths already supported by DeCoF. It does not change the original game assets or gameplay.

## Important project boundary

DeCoF is a source-level 1:1 decompilation of Cry of Fear. Keep renderer and gameplay changes out of the faithful-rebuild path unless they are separately reviewed as an explicit fork feature. High-resolution replacement art belongs in an optional texture pack.

## Install location

Create a `textures` directory in the Cry of Fear game directory. The texture manager searches map-specific folders before shared fallbacks.

For a map named `c1a0.bsp`, the map folder is `textures/c1a0/`.

## Search order

For a requested texture filename, the current texture manager checks:

1. `textures/<texture-name-without-final-character>/` animation-frame folder, when present.
2. `textures/<map-name>/highest/<texture-filename>`
3. `textures/<map-name>/high/<texture-filename>`
4. `textures/<map-name>/medium/<texture-filename>`
5. `textures/<map-name>/low/<texture-filename>`
6. `textures/<map-name>/<texture-filename>`
7. `textures/<texture-filename>` shared fallback

The first supported image file found wins. The loader tries the image extensions listed in `TextureManager_guess.cpp` (including TGA, PNG, BMP, and JPEG).

## Recommended authoring workflow

- Keep the original texture filename exactly; the game requests textures by their existing names.
- Start with a small test set from one map rather than replacing every texture at once.
- Preserve the original material intent, silhouette, UV layout, transparency, and readable signage.
- Use the `highest`, `high`, `medium`, and `low` folders for progressively smaller versions of the same replacement.
- Keep shared replacements in the root `textures/` folder only when they should apply across maps.
- Retain source artwork outside the game folder so replacements can be revised without quality loss.
- Test each replacement in-game for UV seams, transparency, mipmapping, and unexpected brightness before expanding the pack.

## Validate a texture pack

Before copying a pack into the game, run the standard-library validator from the repository root:

```powershell
python tools/validate_texture_pack.py "C:\\path\\to\\Cry of Fear\\textures"
```

The validator checks supported filename extensions, empty or oversized files, common image-header dimensions (PNG, JPEG, BMP, GIF, TGA, and DDS), very large images, and non-power-of-two dimensions. It also warns when the same filename is duplicated across quality tiers. A clean result is a useful preflight check, not a substitute for loading the pack in the game: the validator does not fully decode every DevIL format or verify visual correctness, alpha behavior, UV alignment, or GPU compatibility.

## Texture filtering quality

The client texture manager exposes `gl_texture_anisotropy` for replacement textures loaded from the optional `textures/` override folders. On GPUs that advertise `GL_EXT_texture_filter_anisotropic`, the value is clamped to the driver's reported maximum and applied to mipmapped replacement textures. The default cinematic preset requests `8`; unsupported GPUs automatically keep the existing OpenGL filtering path.

Values from `1` to the GPU maximum are accepted; `1` disables the enhancement. The setting is applied when a replacement texture is loaded, so reload the map after changing it. It does not alter original game assets or gameplay.

## AI-assisted restoration notes

Treat AI upscaling as restoration, not redesign. Use the original texture as the structural reference; avoid inventing new doors, windows, props, symbols, or text. Check faces, repeating patterns, edges, and small lettering manually. Do not assume an upscaled diffuse image is a valid normal, specular, or height map: those are different data and should only be supplied when the renderer's exact naming and loading path has been verified.

## Current limitations

- The existing renderer is a legacy GoldSrc/OpenGL path, not a modern physically based renderer.
- Higher resolution art can improve surface detail, but cannot add geometry or modern screen-space effects by itself.
- The loader uses DevIL and the game's existing OpenGL texture upload path; very large images can increase memory use and upload time.
- A texture pack is not included in this repository yet. This document only records the supported override layout.
- A Windows build and in-game validation are required before calling any graphics build playable.
