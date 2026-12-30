# LS3DF.ini — optional graphics improvements

The port can do a few things the original engine cannot. They are **off by default** (but for `NearPortalDistance` and `DdsTextures`,
below): without its settings file the DLL behaves exactly like the original (the differential tests run this way), with the original's
files: `DdsTextures` is on even then, but the original has none of the files it looks for.

> **Which file.** The 64-bit `OpenHD2.exe`, and the game for Linux and macOS, keep all their settings in `settings.ini`: in the game's
> folder when it can write there, else in `%APPDATA%\HD2SabreSquadron`, `~/.local/share/HD2SabreSquadron` or
> `~/Library/Application Support/HD2SabreSquadron`. The Setup menu changes it, and so can you (comments and order are kept when the game
> writes it). The sections and keys are those below. An `LS3DF.ini` or `HD2_Improved.ini` in the game's folder is neither taken over nor
> read there, since December 2026: options meant for debugging came along unnoticed.
>
> The 32-bit Windows build has no such menu: put an `LS3DF.ini` in the same folder as `LS3DF.dll`. (With a 64-bit game's `settings.ini` in
> that folder, marked `[Settings] Version=1`, it reads that one instead.) The dedicated server reads only `[Diagnostics]`, from its own
> `LS3DF.ini`. `HD2_SETTINGS=none` in the environment makes every build read `LS3DF.ini` and `HD2_Improved.ini` (tests, scripts that
> write them).

```ini
[Graphics]
AnisotropicFiltering=16
TrilinearFiltering=1
ImprovedMipmaps=1
ColorKeyMipmaps=1
TrueColorTextures=1
TrueColorLightmaps=1
DdsTextures=1
NearPortalDistance=100
```

A missing key is off, except `NearPortalDistance`, which is 100 when the file is there without it (0 turns it off), `DdsTextures`, which is
on, and where a key's description says otherwise. The DLL reads the file once, at start-up. The `[Sound]`, `[Video]` and `[Platform]`
sections ([below](#sound)) choose the new cross-platform backends instead of Windows' own APIs.

## Options

| Key | Values | What it does |
|---|---|---|
| `AnisotropicFiltering` | 0, 2–16 | Anisotropic texture filtering, for sharper ground and walls at shallow angles. Capped at what the graphics card supports and reapplied after a device reset. On `SDLGPU` and `OpenGL` it also blends mip levels, as Direct3D 12 requires. |
| `TrilinearFiltering` | 0 / 1 | Mip levels are always blended, even if the game asks for point or no mip filtering. |
| `ImprovedMipmaps` | 0 / 1 | A new mip-map filter for BMP / TGA textures (details below). |
| `ColorKeyMipmaps` | 0 / 1 | With `ImprovedMipmaps`: colour-keyed textures whose material has no mip maps, such as the palm leaves of Africa1, get them, which stops much of their shimmer at a distance (details below). |
| `TrueColorTextures` | 0 / 1 | Textures loaded from image files are 32-bit (A8R8G8B8) instead of 16-bit or DXT. DDS files keep their own format, and textures the engine fills itself (shadow maps, video, lightmaps) are left alone. |
| `TrueColorLightmaps` | 0 / 1 | Lightmaps are always 32-bit. |
| `DdsTextures` | 0 / 1 | A `.dds` beside a BMP or TGA texture takes its place (details below). On by default. |
| `NearPortalDistance` | 0–1000 (cm) | A camera standing just outside a room's opening (portal), looking away from it, still draws the room. Needed by gun cameras placed past an embrasure (details below). 100, the default when the key is missing, is enough for the game's bunkers; 0: off. |

**NearPortalDistance** fixes cameras that sit just outside a sector (room). The engine draws the
camera's own sector and enters a neighbouring sector only through a portal at least partly in
front of the camera. Anything of that sector that sticks out past the opening is therefore lost
when the camera is just past it and looking away:

- The TK vz. 37 bunker gun of the Czech6 missions (`la_m_Bunkr01`) has its first-person camera
  0.5–0.7 m outside the embrasure, in the outdoor sector. The gun belongs to the bunker sector, so
  neither the gun nor a sight added to the model (`VIEW00`, OpenHD2_mod's
  `tools/build_bunker_sight.py`) was ever drawn.
- With the option, a portal of the camera's own sector whose corners are all behind the camera is
  still looked through when the camera is within the distance of its opening. The sector beyond
  is then entered with the whole view: its frames are culled by the view frustum as usual (the
  room itself is behind the camera), and the depth buffer keeps whatever the camera's own sector
  hides.
- The cost is a little extra culling work when a camera stands right in front of a door or window
  looking away. Around the Czech6 bunkers that happens for 0.7% of random camera positions.

**ImprovedMipmaps** replaces the original's filter, which weighs each 2 × 2 block unevenly, rounds
down at every step and averages gamma-encoded values:

- Brightness is kept. The original's mips of random-noise textures lose 24% of their light at the
  first level and 47% at 1 × 1; the new filter stays within half an 8-bit step.
- Colours are averaged in linear light (gamma-correct) and weighted by alpha, so colour-key
  edges no longer pick up the transparent colour (black fringes around foliage).
- A colour-keyed texture with mip levels is drawn blended, so its levels keep the averaged alpha, which is how
  opaque they are drawn. (Until November 2026 they were scaled to keep the coverage of an alpha test, and
  such textures, such as a flag or camouflage netting, faded as the camera went away.) Colour keys drawn
  alpha-tested get on/off levels with `ColorKeyMipmaps` (below).
- These textures get their own cache files (a `G` before the extension; `AG` for blended colour keys), so old
  cache files are never used for them.

**ColorKeyMipmaps** is for leaves, fences and the like whose material does not ask for mip maps. Each pixel of
such a texture far away samples a tiny, nearly random spot of it, leaf or gap, that changes as the camera moves.

- They keep their way of drawing, alpha-tested with depth written, where a colour key with mip maps would
  otherwise be blended, which draws in another order.
- Each level's alpha stays 0 or 255 with level 0's coverage. A mission sets its alpha reference after its textures
  load, and missions differ (32 and 128 are both seen), so the levels must not depend on it. Filtering between
  texels still gives `[Render] AlphaToCoverage` the smooth alpha it needs.
- Each such texture takes about a third more memory, and DXT1 ones become uncompressed, as any colour key with
  mip maps is. They get their own cache files (a `K` after the `G`).
- In the game (November 2026, Africa1 with a high-resolution texture pack, on Direct3D 12 with
  `AnisotropicFiltering=16`, `MSAA=4` and `AlphaToCoverage=1`): the palms no longer shimmer, keep their density near
  and far, and draw in the right order, with about 2.6 GB of address space free.

### DdsTextures

A model names its textures as `wall.bmp` or `wall.tga`. With `DdsTextures`, a `wall.dds` in the same place is loaded instead, as it is:
its size, its format and its mip levels, with no conversion when the mission loads. The model, and everything else that names the
texture, stays as it is.

| The texture is | The file |
|---|---|
| `wall.bmp` or `wall.tga` alone | `wall.dds` |
| `leaf.bmp` with the opacity map `leafA.bmp` | `leaf_leafA.dds`, its alpha the opacity map. A plain `leaf.dds` is not used then (`log.txt` says so) |

- **Formats:** BC1 (DXT1), BC2 (DXT3), BC3 (DXT5), 32-bit BGRA or RGBA with or without alpha, and 16-bit 5:6:5, 5:5:5, 1:5:5:5 and 4:4:4:4.
  Not BC7 yet, nor cube maps, volumes or bump maps. (Normal maps are files of their own: [SurfaceMaps](#surfacemaps).)
- **Size:** both sides of a compressed file are multiples of 4, and no larger than the graphics card takes.
- **Mip levels** are the file's. A file with none shimmers at a distance: save all of them.
- **Transparency.** A texture with a color key (leaves, fences: the first color of an 8-bit picture's palette is not drawn) has it as alpha
  in the file: 0 where nothing is drawn, 255 elsewhere. It is drawn as the picture's would be: with a hard edge, also where the file's alpha
  is smooth, or blended where the material asks for mip maps without `ColorKeyMipmaps`. A material that asks for the alpha of a 24-bit
  picture gets none, as with the picture.
- **A file that cannot be used** (broken, cut short, another format) is as good as none: the picture is loaded, and `log.txt` says why.
- **Never replaced:** pictures the game makes a texture of its own from and paints on, such as the blood and camouflage on soldiers.
- An animated texture's pictures (`fire00.bmp`, `fire01.bmp` ...) are replaced one by one: `fire00.dds`, `fire01.dds` ...
- **A `.dds` wins** over a picture of the same folder and name, loose or in any archive, whichever mod comes first. Two mods that change one
  texture, one as `.dds` and one as a picture: the `.dds` is shown.
- One file stands for every use of the picture, and for both where there is a `wall.bmp` and a `wall.tga` (16 of the original's names, such
  as `X_WE` and `B_grass`).
- The picture need not be there, but the original game, and this one with `DdsTextures=0`, needs it.

### SurfaceMaps

With `[Render] SurfaceMaps=1` a texture has up to two more files beside it. The model stays as it is.

| The texture is | Its normal map | Its specular map |
|---|---|---|
| `wall.bmp`, `wall.tga` or `wall.dds`, whatever its opacity map | `wall_normal.dds` | `wall_specular.dds` |

Either can be there alone. They work with and without `DdsTextures`, which is about the texture itself.

- **The normal map:** x in red (to the right in the picture) and y in green, *down* in the picture, as for DirectX. (If bumps look
  like dents under a light from above, turn the green channel over.) Blue is not read: z comes from the other two. BC5 (`ATI2` or `BC5U`) is
  the best format, 32 bits the largest, BC1 the coarsest. The surface's direction comes from the texture coordinates, mirrored ones too, so the
  model needs no tangents.
- **The specular map:** the color and strength of the highlight, black for none. Its alpha is the gloss, 0 broad (a power of 2) to 255
  sharp (2048). A file without alpha (BC1, 32 bits without) takes the material's own power, or 32 where it has none. The highlight has the light's
  color and is as strong as the light, so begin dark: about 40 for cloth, 150 for bare metal.
- **Formats:** those of `DdsTextures`, and BC5 for normal maps. Not `DX10` files (BC7, or BC5 saved so). Give them all their mip levels.
- **Where they show:** where the game lights the surface with its lights and the texture is the first of its material, and with
  `LightmapDirections` on walls and ground with a lightmap. Not on what shines by itself, nor on Direct3D 8.
- **On walls and ground, begin soft.** Maps made from a picture's own light and dark do well for metal panels. For stone they take stains and
  painted shadows for shape, and strong ones make it look like wet plastic close up.
- **Ground without a lightmap takes them without `LightmapDirections`.** In the desert missions such ground borders on lightmapped ground with the same texture, so a
  map for sand or snow can stop at a visible line there. Better leave such ground textures without maps.
- **A file that cannot be used** is as good as none, and `log.txt` says why.

## Sound

```ini
[Sound]
OpenAL=1
```

| Key | Values | What it does |
|---|---|---|
| `OpenAL` | 0 / 1 | Sound plays through OpenAL Soft instead of DirectSound (the cross-platform plan's phase 2, [cross_platform.md](cross_platform.md)). Needs `soft_oal.dll` (built with the DLL) in the game folder; without it the DLL falls back to DirectSound. The game's EAX reverb works again, as on the sound cards of its time: OpenAL Soft emulates EAX, while DirectSound on today's Windows has none. Only missions that set it have any (some of Sabre Squadron's, none of the original game's). |

How it works and what it covers: [sound_device.md](sound_device.md#the-openal-soft-backend).
`log.txt` says which one is in use.

With OpenAL the game's speaker setting also decides HRTF, 3D sound for headphones: "headphones" turns
it on, the speaker choices turn it off, and the Windows setting leaves it to OpenAL Soft, which turns
it on when Windows says the output is headphones. `log.txt` says whether it is on.

The game's own `[Sound] WallMuffling` (sounds behind walls; `docs/HD2_1.12_Improved_Fixes.md`) needs OpenAL too, and so does
`[Sound] RoomReverb` (reverb by the rooms' size and materials).

## Video

```ini
[Video]
FFmpeg=1
```

| Key | Values | What it does |
|---|---|---|
| `FFmpeg` | 0 / 1 | Movies (Bink) and other videos are decoded by FFmpeg instead of Bink and DirectShow (the cross-platform plan's phase 2, [cross_platform.md](cross_platform.md)). Needs FFmpeg's five DLLs (`avutil-59.dll`, `avcodec-61.dll`, `avformat-61.dll`, `swscale-8.dll`, `swresample-5.dll`, built with the DLL) in the game folder; without them the DLL falls back to Bink and DirectShow. A movie's sound then plays through the game's sound device, so with `[Sound] OpenAL=1` too, nothing uses DirectSound. |

How it works and what it covers: [video_device.md](video_device.md#the-ffmpeg-backend). `log.txt`
says which one is in use.

## Platform

```ini
[Platform]
SDL3=1
AlwaysTextInput=1
```

| Key | Values | What it does |
|---|---|---|
| `SDL3` | 0 / 1 | The window, its messages, the keyboard and mouse, and the clock go through SDL3 instead of Windows' own functions and DirectInput (the cross-platform plan's phase 2, [cross_platform.md](cross_platform.md)). Needs `SDL3.dll` (built with the DLL) in the game folder; without it the DLL falls back to Windows and DirectInput. Drawing is still Direct3D 8, on SDL's window. |
| `AlwaysTextInput` | 0 / 1 | For SDL3's window: 1 keeps the system's text input on all the time, as it was before. 0 or missing: it is on only while the game takes typed text (a menu's edit field, the chat, the console). While it is on, an input method can hold a letter's key back, the movement keys too, as seen on KDE Plasma with Wayland for the letters that have accents ([platform.md](platform.md#the-sdl3-implementation)). Not in the Options menu. |

How it works and what it covers: [platform.md](platform.md#the-sdl3-implementation) and
[input_device.md](input_device.md#the-sdl3-backend). `log.txt` says which one is in use.

## Render

```ini
[Render]
SDLGPU=1
SDLGPUDriver=vulkan
MSAA=4
AlphaToCoverage=1
AmbientOcclusion=1
CaptureFrames=1
```

| Key | Values | What it does |
|---|---|---|
| `SDLGPU` | 0 / 1 | Drawing through SDL_GPU (Direct3D 12, Vulkan or, on macOS, Metal) instead of Direct3D 8 (the cross-platform plan's phase 3, [render_device.md](render_device.md#the-sdl_gpu-backend)). Needs `SDL3.dll` (3.2 or later) in the game folder; without it the DLL draws with Direct3D 8. Best with `[Platform] SDL3=1`. Fullscreen is SDL's, in the desktop's mode (no mode change), the picture scaled with its shape kept. |
| `OpenGL` | 0 / 1 | Drawing through OpenGL 3.3 instead of Direct3D 8, for GPUs and drivers without Direct3D 12 or Vulkan ([render_device.md](render_device.md#the-opengl-33-backend)). Needs `SDL3.dll` like `SDLGPU`, which wins when both are set. Best with `[Platform] SDL3=1`. The 64-bit and POSIX builds draw with OpenGL when neither key is set, and with SDL_GPU when the driver gives no OpenGL 3.3 context (the Raspberry Pi 5's stops at 3.1). |
| `OpenGLStreaming` | 0 / 1 | For `OpenGL`: each frame's vertices, indices and uniforms are written into buffers made once (three regions in turn, each fenced until the GPU is done with it) instead of into new buffer storage every frame. The driver sometimes took 20 - 80 ms to give that storage for the 14 MB of a busy scene, a visible stutter; the pictures are the same. Missing: off. |
| `SDLGPUDriver` | `direct3d12` / `vulkan` | The API SDL_GPU draws with; empty or missing: SDL's choice. On macOS it is always Metal, whatever this says. |
| `PresentMode` | `vsync` / `mailbox` / `immediate` | How `SDLGPU` and `OpenGL` show frames: one per refresh with the game waiting for it; the newest whole frame at each refresh, without waiting (on OpenGL, the same as `immediate`); or at once, tearing if need be. Where the GPU has only one of `mailbox` and `immediate`, that one stands in for the other (`log.txt` says so): Intel's Vulkan on Windows has no `mailbox`, and `immediate` can tear in full screen. Empty or missing: what the game asks for. |
| `LowLatency` | 0 / 1 | For `SDLGPU` and `OpenGL`: shows each frame as soon after the game reads its input as it can. After each present, SDL_GPU waits until the frame before that one is drawn and there is a swapchain image for the next, before the game reads its input, so the wait for the display comes before the input, not after it. The game makes one frame while the GPU draws the last, so that hardly any frames are lost ([until December 2026](#low-latency-measured) many were on Vulkan and OpenGL). Where the GPU cannot keep up with the game, each frame would wait for it, its input getting older: there the next frame is begun later, so that the GPU gets it just before it is done with the last ([frame pacing, and what it costs](render_device.md#frame-pacing-with-lowlatency)). Vulkan without vsync asks for that moment without sleeping, up to 2 ms a frame: some more work for one processor core. OpenGL does the same with fences. With vsync, Vulkan, Metal and OpenGL also wait for the picture just handed over (the emulators' "hard GPU sync"), but only when the GPU has drawn it within a refresh of the frame's start: on a display slower than the game no picture waits in the queue, and otherwise the frames still overlap. Where the driver's swap already waits for the display (Intel's), that changes nothing. `OpenHD2.exe` also draws each frame after the update that read its input (the original draws first, so its picture is always one update old) and reads input after the frame-rate floor's sleep instead of before it. With vsync at 60 Hz, the time from reading the input to submitting the frame that shows it went from 34 ms to 2-3 ms on SDL_GPU (Direct3D 12 and Vulkan) and to 16 ms on OpenGL (Intel UHD 750); the frame rate is unchanged. From input to screen: [below](#low-latency-measured). With Direct3D 8 the engine presents as before, but `OpenHD2.exe`'s loop change still applies; the dedicated server runs as before. `OpenHD2.exe` reads the key from the `LS3DF.ini` next to it (the engine's is next to the DLL: the same file in the game folder). Missing: off. |
| `MinimizeOnFocusLoss` | 0 / 1 | For `SDLGPU` and `OpenGL` in full screen, whose window is borderless and covers the display in the desktop's mode: 0 keeps it on the display when another program takes the focus (alt-tab, a second monitor's window, a notification); it only stops being on top, and is on top again when it gets the focus back. With the game's `[Display] WaitInactive=1` it pauses while it has no focus, so the last picture stays. 0 is the default. 1: minimised, as Direct3D 8's exclusive full screen leaves the display. Windowed and Direct3D 8: no effect. |
| `Stretch` | 0 / 1 | For `SDLGPU` and `OpenGL` in full screen, which keep the desktop's display mode and scale the game's picture into it: 1 stretches the picture over the whole display. 0 or missing: the picture keeps its shape, with black bars at the sides or at the top and bottom. With a 4:3 size in the setup (1440x1080 on a 1920x1080 display, say), 0 gives the original 4:3 picture with bars at the sides and 1 the same picture stretched to the display. These backends accept a full-screen size the display does not list. Windowed: no effect (the window is the picture's size). Direct3D 8 switches the display to the size asked for, as the original does: no effect. |
| `Pillarbox` | 0 / 1 / 2 | For `SDLGPU` and `OpenGL`: 1 draws the game at 4:3, as tall as the size in the setup (1440x1080 for 1920x1080), and shows that picture at its shape with black bars at the sides, in a window or full screen, so the game, its menus and its HUD look as on a 4:3 screen. `Stretch` is then ignored. A size no wider than 4:3 is kept. 2 draws the same 4:3 picture and stretches it over the whole window or display, without bars, whatever `Stretch` says: everything is a third wider on a 16:9 display. The game's own Options set them with the Widescreen choices 4:3 WITH BARS and 4:3 STRETCHED. Direct3D 8: no effect. |
| `MSAA` | 0, 2, 4, 8 | Antialiasing for `SDLGPU` and `OpenGL`: that many samples a pixel, or as many as the GPU can do. 0 or missing: what the game's setup asks for. 4 is a good choice: on the game's captures 8 is hardly different. Direct3D 8 ignores it (there, the setup or a wrapper such as dgVoodoo decides). |
| `AlphaToCoverage` | 0 / 1 | With `MSAA`: the edges of 3D alpha-tested textures (leaves, fences, wire) are smoothed too, which MSAA alone leaves stepped. 2D drawing is left as the game drew it. |
| `AmbientOcclusion` | 0 / 1 | For `SDLGPU` and `OpenGL`: soft darkening where the opaque 3D scene's surfaces meet, such as the folds of a uniform, under a hat's brim, or where a wall meets the ground. Leaves and the like, what is blended, the weapon in the hand and the HUD are left as they were. Direct3D 8 ignores it. |
| `AmbientOcclusionStrength` | percent | How dark it gets. Missing: 75. |
| `AmbientOcclusionRadius` | centimetres | How far it reaches. Missing: 60. |
| `AmbientOcclusionFast` | 0 / 1 | 1 works it out for one pixel of each four and enlarges that, keeping to the edges of things. It is slightly softer where surfaces meet, and costs less than half as much: on an Intel UHD 750 at 1280x720, close to the ground, 1.2 to 3.6 ms a frame instead of 5.5 to 8.4. For a GPU that `AmbientOcclusion` slows down. Missing: off. |
| `BicubicLightmaps` | 0 / 1 | For `SDLGPU` and `OpenGL`: the baked lighting of walls, ground and buildings (the lightmaps) is drawn through a smooth cubic filter instead of a plain linear one, so a shadow's edge is a soft curve rather than a row of slanted steps along the lightmap's texels. The lighting itself is the game's. Each lightmap patch gets a 1-texel border in the lightmap textures for the filter to read, so they take somewhat more memory. Direct3D 8 ignores it. Missing: off. |
| `SoftParticles` | 0 / 1 | For `SDLGPU` and `OpenGL`: smoke, dust, fire and sparks fade out where they meet the ground or a wall, instead of ending in a hard straight line where the flat sprite cuts into it. Away from any surface they are drawn as the game drew them. The particles in the weapon's own view and in mirrors are left as they were. Direct3D 8 ignores it. Missing: off. |
| `SoftParticlesDistance` | centimetres | The most a particle fades over before the surface behind it; a small particle fades over at most half its size. Missing: 100. |
| `PerPixelLighting` | 0 / 1 | For `SDLGPU` and `OpenGL`: what the game lights with its lights rather than with lightmaps (soldiers, vehicles, weapons, and some terrain, rocks and trees) is lit for each pixel instead of at each corner of its triangles. The lights, materials and rules are the game's, so the look is the same, but a lamp's pool of light or a highlight no longer follows the triangles: no bands across a lamp-lit door, smoother shading over a soldier's legs. Lightmapped walls and ground are not changed. Direct3D 8 ignores it. Missing: off. |
| `SurfaceMaps` | 0 / 1 | For `SDLGPU` and `OpenGL`, for mods: what the game lights with its lights (soldiers, vehicles, weapons, props) is lit by the normal and specular maps beside its textures, for each pixel, `PerPixelLighting` or not. The game has none, so without a mod nothing changes: [below](#surfacemaps). Lightmapped walls and ground need `LightmapDirections` too. Direct3D 8 ignores it. Missing: off. |
| `LightmapDirections` | 0 / 1 | With `SurfaceMaps`: lightmapped walls and ground take their normal and specular maps too. The lightmaps have only the light's colour, so where it comes from is computed again from the level's lamps, with their shadows (of its suns and ambient lights, on or off, those that fit the stored light best in each sector), for what is drawn with maps: 3 ms a frame until it is done, which takes a minute or more in a large place. It is kept in `LightDirections.idx` and `LightDirections.dat` in the folder of `settings.ini` (at most 512 MB), so each surface is computed once, and again only when it, its lightmap or its lamps change. The files can be deleted at any time. In shadow, and where the lamps do not give the stored light, a lightmap stays as it is. Lamps that move or switch (headlights) light these surfaces for each pixel instead of each vertex. Not in water's reflections. Missing: off. |
| `SunShadows` | 0 / 1 | For `SDLGPU` and `OpenGL`: the shadows soldiers and vehicles cast in the sun are drawn from a shadow map on the GPU instead of being projected by the CPU. They are the game's own shadows, from the same simplified shapes (the `.6ds` files), as dark and fading out the same way, on the same surfaces, but sharper (each caster has a 256 x 256 tile, the game's map is 64 x 64) and only on what is behind the caster as the sun sees it, so they no longer show on a surface between the caster and the sun. Shadows of lamps and other lights, and any beyond the nearest 64 in the sun, are drawn as before. Needs the game's shadows option on. Direct3D 8 ignores it. Missing: off. |
| `DetailedShadows` | 0 / 1 | With `SunShadows`: the shadows soldiers and vehicles cast in the sun take the shapes of their own models, as they are drawn, instead of the game's simplified shadow shapes (the `.6ds` files): every part of a vehicle, the soldiers' bodies bending as they move, their weapons and gear, so a driver's hands meet the steering wheel and a gunner's the gun in the shadows too. What the game cuts out of a surface by its texture (a wheel's spokes, a grille) is cut out of the shadow, and glass and lights cast none. Only models the game gives a shadow cast one: a vehicle still needs its `.6ds` file (the companion mod adds those the game lacks). Costs some CPU time for each shadow near the camera (up to 64). Direct3D 8 ignores it. Missing: off. |
| `WaterReflections` | 0 / 1 | For `SDLGPU` and `OpenGL`: rivers, lakes and the sea reflect the scene around them (the banks, trees, buildings, the sky), more the lower the angle they are seen at, as real water does (Fresnel): looking straight down there is hardly any reflection and the water looks as the game drew it; towards the horizon it is mostly reflection. The reflection is rippled by the water's own animated texture. The scene is drawn a second time, mirrored, at half the resolution, so it costs some speed where water is in view. Only flat water reflects, in one plane a frame (the largest in view); the weapon in the hand and the HUD are not reflected. Water drawn as a plain mesh (the sea of the Arctic missions and of Normandy3) is found from the game's water surfaces, which the port's own `OpenHD2.exe` hands over; with the original executable only the animated water (rivers, some seas) is found. Direct3D 8 ignores it. Missing: off. |
| `WaterReflectionStrength` | percent | How much the water reflects at the lowest angles. Missing: 80. |
| `WaterShoreline` | 0 / 1 | For `SDLGPU` and `OpenGL`: see-through water (the rivers) fades out where it is shallow, so its edge meets the bank softly instead of in a hard line. Opaque water (the sea) is left as it was. Direct3D 8 ignores it. Missing: off. |
| `WaterShorelineDistance` | centimetres | The depth behind the surface, along the line of sight, over which it fades. Missing: 60. |
| `WaterMotion` | 0 / 1 | For `SDLGPU` and `OpenGL`: still water (the sea of the Arctic missions and of Normandy3, drawn by the game as one unmoving texture) moves: its texture drifts slowly and sways as a second, larger layer of it passes across, and with `WaterReflections` its reflection's ripples move too. Its colours stay as the game drew them. Rivers and other animated water are left as they are. Needs the port's own `OpenHD2.exe` (which tells the engine where the water is). Direct3D 8 ignores it. Missing: off. |
| `WaterGlint` | 0 / 1 | For `SDLGPU` and `OpenGL`: the sun glints on still water's waves, a path of sparkles towards the sun when it is in front of you (moving with `WaterMotion`); none in the shadows the sun casts with `SunShadows`. Needs the port's own `OpenHD2.exe`. Direct3D 8 ignores it. Missing: off. |
| `WaterFrameBlend` | 0 / 1 | For `SDLGPU` and `OpenGL`: animated water (rivers and streams, Normandy's surf) fades from each frame of its animation into the next instead of jumping between them, so it flows smoothly at any frame rate. Direct3D 8 ignores it. Missing: off. |
| `LodFades` | 0 / 1 | For `SDLGPU` and `OpenGL`: where a model switches to a simpler version of itself with the distance (its levels of detail: soldiers, vehicles, buildings, trees), the two versions cross-fade for a moment through a fine, even screen of pixels instead of one replacing the other at once, so the switch no longer pops. The switches happen at the same distances, and between them the models are drawn as the game drew them. Where the camera jumps (from the third to the first person, say) the models change at once, without a fade. Models whose levels only change textures, morphing models (faces) and lightmapped ones are left as they were. Direct3D 8 ignores it. Missing: off. |
| `LodFadeTime` | milliseconds | How long a cross-fade takes, from the switch on. 0 - 2000 (0: none). Missing: 500. |
| `RenderScale` | percent | For `SDLGPU` and `OpenGL`: the 3D world (with the weapon in the hand) is drawn at this percentage of the screen's resolution and then scaled to it, while the HUD (the compass, the icons, the text) and the menus are still drawn at the screen's own, so they stay sharp. Above 100 the world is supersampled: its edges, fences, wires and distant detail are smoother and steadier (200 draws 4 pixels for each one shown, about 4 times the graphics card's work for the world); below 100 the game draws fewer pixels, for a slow graphics card, and the world is softer. 50 - 200 (out of range: the nearest end; 100, 0 or missing: off). Ambient occlusion and soft particles follow the world's resolution. With `MSAA` the samples are taken at it too, so 200 with 8 samples needs a lot of video memory; if the targets cannot be made, the world is drawn as before and `LS3DF_render.log` says so. Direct3D 8 ignores it. |
| `Sharpening` | percent | For `SDLGPU` and `OpenGL`: the 3D world is sharpened as it is scaled to the screen, by a contrast-adaptive filter (as AMD's FidelityFX CAS): soft detail gains contrast, while flat areas and edges that are already strong are left alone, so it adds no halos or grain. Most useful with a `RenderScale` below 100, to win back some of the detail; on its own it lifts the textures a little. The HUD and the menus are not sharpened. 0 - 100 (out of range: the nearest end; 0 or missing: off). Direct3D 8 ignores it. |
| `Bloom` | 0 / 1 | For `SDLGPU` and `OpenGL`: a soft glow around the brightest parts of the 3D world (muzzle flashes, lamps, white clouds, snow in the sun). The HUD and the menus have none. Direct3D 8 ignores it. |
| `BloomStrength` | percent | How strong the glow is. 0 - 100 (out of range: the nearest end; 0: none). Missing: 25, a gentle one. |
| `BloomThreshold` | percent | How bright a part must be to glow at all; from there its share grows smoothly to all of it at full brightness. Lower makes more of the picture glow, higher only lamps and flashes. 0 - 95 (out of range: the nearest end). Missing: 60. |
| `ToneCurve` | 0 / 1 | For `SDLGPU` and `OpenGL`: a little more contrast in the 3D world: what is brighter than the middle gains, what is darker loses a little. Black, white and the colours' hues stay, and the darkest tones hardly change, so night missions are as readable as before. Not on the HUD or the menus. Direct3D 8 ignores it. |
| `ToneCurveStrength` | percent | How much of it. 0 - 100 (out of range: the nearest end; 0: none). Missing: 50. |
| `SDLGPUStats` | 0 / 1 | Every 5 seconds, what the frames cost (time apart, building, waiting, draws, uploads) in `LS3DF_render.log` next to the DLL. Also for `OpenGL`. |
| `SDLGPUDebug` | 0 / 1 | The API's validation (Direct3D 12's debug layer, the Vulkan SDK's layers, OpenGL's debug output), and what is asked of it in `LS3DF_render.log`; slow, for finding faults. Also for `OpenGL`. |
| `CaptureFrames` | 0 / 1 | **Ctrl+Shift+F11** saves the next frame the game draws to `LS3DF_frames\frame_<n>.ls3dframe` next to the DLL: every drawing call, the state and resources it uses, and the picture the game drew. The render tests replay these files on each backend and compare the pictures (the cross-platform plan's phase 3, [render_device.md](render_device.md#frame-captures)). A file can be large (tens of MB), and keeping copies of the vertex buffers costs some memory while the option is on. |

### Low latency, measured

In the game, in full screen, on 23 December 2026: a GeForce RTX 5070 Ti and a Ryzen 7 7800X3D, 3840x2160 at 240 Hz with G-Sync, with the
settings below. About 1,900 frames for each row; the median, in ms.

| Renderer | `LowLatency` | Input read to present | Present to screen | Input to screen |
|---|---|---|---|---|
| Direct3D 12 | 0 | 20.6 | 3.5 | **24.2** |
| | 1 | 2.5 | 3.6 | **6.1** |
| Vulkan | 0 | 20.7 | 3.8 | **24.6** |
| | 1 | 2.6 | 3.8 | **6.5** |
| OpenGL | 0 | 22.1 | 3.9 | **26.0** |
| | 1 | 3.1 | 3.9 | **7.1** |

The settings, the same in every run but for the renderer and `LowLatency`:

```ini
[Graphics]
DetailLevel=2
HorPlus=1
FieldOfView=95
WeaponFieldOfView=95
AnisotropicFiltering=16
ImprovedMipmaps=1
VehicleLighting=1
SoldierLighting=1

[Display]
Fullscreen=1
Width=3840
Height=2160

[Render]
PresentMode=vsync
MSAA=8
AlphaToCoverage=1
AmbientOcclusion=1
BicubicLightmaps=1
SoftParticles=1
PerPixelLighting=1
SurfaceMaps=1
LightmapDirections=1
SunShadows=1
DetailedShadows=1
WaterReflections=1
WaterShoreline=1
WaterMotion=1
WaterGlint=1
WaterFrameBlend=1
LodFades=1

[Diagnostics]
Events=1
Hitches=1
```

- The input's time is the game's own (`[Diagnostics] Events`), the screen's is PresentMon's, frame by frame on the same clock. The
  mouse's own delay, the monitor's, and the time a movement waits for the next frame's input (5 ms on average) are not in it.
- What is left with `LowLatency` is the frame's own work on the CPU and the GPU: no frame waited in a queue. With `LowLatency` on,
  `PresentMode=immediate` gave the same times as `vsync` on Direct3D 12 and Vulkan (not tried on OpenGL): the game was held at 100 frames a
  second, below the monitor's rate (100 is the default of the game's `[Graphics] FrameLimit`; higher limits were not measured this way).
- These are from before Vulkan and OpenGL let two frames overlap with `LowLatency`. Then both waited for the GPU to finish each frame before the
  next was begun, which Direct3D 12 never did: SDL counts its frames in flight by its swapchain's images, two at least. At 100 frames a second
  there is time for that; with `FrameLimit=240` the same PC drew 130 to 190 frames a second on Vulkan and OpenGL and over 230 on Direct3D 12.
- Not measured this way: a window, where the desktop's compositor comes between the game and the screen, and other PCs.

## Diagnostics

```ini
[Diagnostics]
Events=1
EventBuffer=65536
```

| Key | Values | What it does |
|---|---|---|
| `Events` | 0 / 1 | Timestamped markers of each frame's stages, in two files: the engine's in `LS3DF_events.csv` next to the DLL (flips, presents, the fixed renderer's runs and read-backs, texture uploads, SDL_GPU's swapchain acquire, submit, upload waits and pipeline creation, OpenGL's swap, `LowLatency`'s wait after the present, and with OpenGL the GPU's own time for each frame and how far behind the CPU it finished, from timer queries that never wait), written when the engine closes; and `OpenHD2.exe`'s main loop in `HD2_events.csv` next to the EXE (input, the frame floor, the engine tick, drawing, network, the server's and the client's updates, the flip), written when the loop ends. Both stamp `QueryPerformanceCounter`, so the two files line up by time. Only the main thread's markers are recorded. Off: nothing is recorded and nothing is written. |
| `EventBuffer` | events | How many of the latest events each file keeps (24 bytes each; 1,024 - 4,194,304, rounded up to a power of two). Missing: 65,536, about 20 seconds of play at 100 frames a second. |
| `Hitches` | 0 / 1 | With `Events`: the hitch recorder. When frames are `HitchMs` apart, or a stage of a frame takes that long, or a wait takes `HitchWaitMs`, it keeps the events around that moment and writes them as one line to `LS3DF_hitches.jsonl` (the engine) and `HD2_hitches.jsonl` (the game loop): the trigger, the slow frame's stages by the time each took on its own, the largest of them as the cause, and the events. The files are emptied when the game starts. Missing: 1. |
| `HitchMs` | ms | Frames this far apart, or a stage (drawing, update, flip, present …) this long, is a hitch. Missing: 50. |
| `HitchWaitMs` | ms | A wait or creation this long is a hitch: texture uploads, SDL_GPU's upload wait, pipeline creation, swapchain acquire and submit, OpenGL's swap, the wait after the present (`LowLatency`'s, or OpenGL's for the frame before the last). Missing: 20 (above a 60 Hz refresh, so vsync alone does not count). |
| `HitchBeforeMs`, `HitchAfterMs` | ms | Events kept before a hitch (and always from the slow frame's start) and after it. Missing: 2,000 and 500. |
| `HitchFiles` | count | Hitches written at most in a session; the rest are counted in the file's last line. Missing: 50. |
| `HitchCapture` | count | With `[Render] CaptureFrames=1`: that many of the engine's hitches also save the next frame to `LS3DF_frames\`, for the render tests. That frame's own slowness is not recorded as a hitch. Missing: 0. |

The schema is `src/diag/events.h`. A mark costs about 35 ns with the recorder on (most of it the clock); off, one test.
The recorder writes nothing on the game's thread: a hitch's events are copied into one of four buffers made at the
start, and a thread of its own writes them. With all four still being written, a hitch is counted, not written.

## Things to know

- **Trilinear filtering and 32-bit lightmaps are already the engine's defaults.** Those two
  options only matter if the game turns them down. If it does, a line in `log.txt` says so.
- **`log.txt` lists what is in effect** under "Port enhancements (LS3DF.ini)", including the
  anisotropy the card actually allows. These lines are written even when the game's log is off.
- **`TrueColorTextures` uses much more memory**: about 8× the texture memory of the default
  compressed setting (all of the game's textures: 1.9 GB at 32-bit against 233 MB as DXT1, of which
  a mission loads a part). The game is a 32-bit process, so if a large map runs out of memory, turn
  this option off first.
- Very fine alpha detail, such as grass blades one pixel wide and a few pixels apart, still
  disappears at a distance; no per-level filter can keep it. It no longer turns into a solid wall.
- **Tried in the game on `SDLGPU` only.** `AnisotropicFiltering` and `ImprovedMipmaps` ran on Direct3D 12
  through SDL_GPU. The texture and loading paths are verified (below); the filter settings on a real
  Direct3D 8 device are not.

## The changes

- New: [`src/core/enhance.h`](../src/core/enhance.h) / `enhance.cpp` (reads the INI; `Enhancements()`,
  `SetEnhancements()` for tests, `EnhancementLog()`), and
  [`src/igraph/mip_filter.h`](../src/igraph/mip_filter.h) / `mip_filter.cpp` (`DownsampleMip`,
  `ScaleAlphaToCoverage`, `AlphaCoverage`).
- `igraph/itexture.cpp`: the 32-bit override, the new mip chain (each level made from the unscaled
  level above; only the uploaded copy of a colour-keyed level has its alpha rescaled), the `G` cache
  file tag.
- `igraph/igraph.cpp`, `igraph_state.h`: the anisotropy limit from the device caps (`g_anisotropy`,
  `LinearMinFilter()`), the log block.
- `i3d/driver_core.cpp`: `SetState(0)` uses the anisotropic minification filter and sets the
  maximum anisotropy on stages 0–2, `SetState(2)` the trilinear floor, `LightmapsTrueColor()`
  (also used by `lightmap.cpp` and `litobject.cpp`); `driver_draw.cpp` restores the filter after
  drawing text.
- `i3d/portal_render.cpp`: `NearPortal()` (the camera's distance to a portal's polygon) and the
  look-through in `ParsePortal` for a camera-sector portal that is all behind the camera.
- Every change is marked `(Port enhancement, LS3DF.ini <key>)` in the source.

## Tests

- `test_enhance`: the INI reader and the filter's properties (uniform colours unchanged, the
  gamma-correct average, no colour from transparent texels, brightness across a chain, coverage on
  several shapes, every size down to 1 × 1 without writing past the level), with the original's
  filter printed alongside.
- `compare_texture [original LS3DF.dll] [rounds] enhanced | mipmaps`: the original is asked for
  `ITC_TRUECOLOR` where the option forces it; level 0 must match, and every further level must be
  exactly the new filter's chain (16-bit levels too, through `WriteSurface`); also the port's own
  cache files and their names. 8,000 cases each, and three deliberately introduced bugs are caught.
  Without a mode, it still matches the original on all 8,000 cases.
- `compare_loader` without an INI: all 6,214 game files identical. With every option on (INI next
  to `%TEMP%\ls3df_loader\LS3DF_port.dll`), run it in chunks
  (`compare_loader.exe "" "" <first> <count> "" all`): in one process the test's fake devices keep
  every texture, and at 32 bits they fill the 4 GB address space. All files load; the differences
  are texture formats and levels, plus texture ids one lower from `d_lamp_05` on. That is because
  `2DE_RAC1.TGA` is asked for with and without `ITC_TRUECOLOR`, and with the option both requests
  are identical, so the port shares one texture.
- `test_near_portal <la_m_Bunkr01.4ds with VIEW00>`: loads the Czech6 scenes on a fake device,
  places the bunker gun where each of the five bunker frames of CZECH6 and CZECH6_MP_ZONE puts
  it, turns it over its range (15 poses each) and runs the sector pass from its camera. With the
  option off (the original's behaviour) the sight is drawn in 0 of 75 poses; at 1 m it is drawn in
  all 75. 20,000 random cameras around the bunkers check that the option only ever adds sectors;
  two deliberately introduced bugs are caught.
