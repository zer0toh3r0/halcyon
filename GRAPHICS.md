# Halcyon  /  Noir

[Open the offline comparison](Night%20Comparison.html) and drag the divider. Select **Before** or **Noir** for a full image. The original modular Weapon Feel ZIP remains the rollback copy.

## What changed

- **Night lighting.** Twelve smoothly blended sky, haze and lamp profiles follow the existing district centres. Warm shopfronts and cooler windows shape the foreground. Haze builds behind the player, with more smoke in Rustline and deeper violet mist on the waterfront. Permanent night, the user's time and weather settings and simulation timing are unchanged.
- **Practical lights.** The existing 96 × 96 grid can carry 480 lights with up to 23 references per cell. The new response uses bounded inverse-square-style attenuation, tighter cutoff, softer lamp shadow filtering and a smaller offset at contact. Nearby lights can direct contact shadows at night instead of being displaced by the moon. Three depth-limited beam samples approximate light in rain and dust. The half-resolution pass uses the existing baked street irradiance and screen-space diffuse bounce.
- **Reflection and materials.** The renderer already used GGX, Fresnel, split-sum environment shading, layered enamel, anisotropic hair, skin wrap, glass, mipmapped material maps and relief detail. The update varies wet ground with retained water and wheel tracks, shortens rain streaks, aligns SSR samples to depth, uses actual roughness and blends toward the probe near screen edges. The march budget falls from 43 + 7 to 36 + 5. The old 54.5% minimum wetness no longer forces a dry road to look soaked. Cars, clothing and faces pick up local light at grazing angles.
- **Street identity.** Ten original emblems occupy the existing sign atlas. Aurum has brass flutes and dark stone, Ironworks has industrial grilles, Prism has angled fins and Eden has a planted trellis. New canopy details and landmark lights use the existing rendering and tile ownership paths. The carrier bridge has new glazing and lights.
- **Post.** A soft highlight knee replaces uniform bloom. Dim pixels retain 14% scatter. Bright practicals pick up horizontal glare and restrained lens texture. The tone curve moves from separate channel compression to a shared highlight shoulder for neon. The meter adapts more gradually, temporal rejection is stricter around moving edges and first-person shutter time is shorter. The world is graded before the HUD. There is no new gameplay depth of field.

## Pass audit and controls

The title flyover uses the city renderer and selected quality. The front end paints the menu over the finished world. This also applies to the minimap, phone, mission cards and subtitles during play. The 2002 Archive has a separate renderer.

| Existing path | Native | Adaptive | Performance |
| --- | --- | --- | --- |
| Linear HDR, automatic exposure, tone curve and optional display mapping | On | On | On |
| Four sun or moon cascades, selected shadowed lamps and local light grid | On | On | On |
| Ground-truth-style half-resolution AO | On | On | On |
| Screen-space contact trace | 45 m | About 30 m, off in Lite | Off |
| Environment probe and prefetched rough reflections | On | On | On |
| Vehicle capture and mirrored water or puddles | Visible surfaces | Off in Lite | Off |
| Half-resolution SSR | On | Conditional in Lite | Wet or indoor |
| Outdoor volumetrics and baked pavement bounce | Up to 15 lights | Up to 10, off in Lite | Off |
| Screen-space diffuse sampling | 12 | 7, off in Lite | Off |
| Sun shafts | Solar intensity gated, normally inactive at night | Same | Off |
| Hardware TAA and velocity | On | On | On |
| Motion blur with Streaks | On when moving | Off in Lite | Off |
| Film bloom, edge colour and fine grain | Full | Reduced glare in Lite | Reduced glare |
| Packed procedural maps, mipmaps, supported anisotropic filtering, batching, culling and LODs | On | Coarsens under load | Coarser |
| Internal resolution for a 1080p output | 100% | 100 / 85 / 73 / 62% | Up to 1280 × 720 |

The existing 4× MSAA route is a software Lite fallback. Adaptive can render at full resolution when the machine has headroom, so it need not outperform Native every run. The GPU timings below use hardware TAA. The default isolated profile started on Adaptive with Film, Streaks and automatic HDR enabled. Keep the existing Graphics, Film, motion and HDR controls. For a lower-cost startup option set `HALCYON_LIGHTING=low` in the launching process. This disables exterior SSR, vehicle recapture, screen-space diffuse and contact tracing, and caps exterior beam selection at six. Clear the variable to restore normal rendering.

## 1080p measurements

Windows x64, NVIDIA GeForce RTX 4070 Ti SUPER, OpenGL 4.1, driver 610.88. These runs use the optimized game modules, a hidden 1920 × 1080 framebuffer and the real HUD, simulation, streaming, animation and draw loop. Each primary scene advances 24 warm-up frames and 120 timed frames at 1/60 s simulation steps. Frame time is elapsed time divided by frame count including a final GPU drain. GPU time is the renderer's asynchronous timing estimate. Readback, compression, physical display presentation, VSync and the audio device are excluded. Results measure rendering throughput, not a guaranteed on-screen frame rate.

| Route | Mode | Before ms | Noir ms | Noir GPU ms | Scene pixels |
| --- | --- | ---: | ---: | ---: | --- |
| Lantern Row | Native | 4.68 | 4.84 | 5.23 | 1920 × 1080 |
| Gunfight | Native | 4.88 | 4.89 | 5.49 | 1920 × 1080 |
| Aurum | Native | 4.50 | 5.21 | 5.21 | 1920 × 1080 |
| Lantern Row | Adaptive | 5.00 | 5.23 | 5.18 | 1920 × 1080 |
| Gunfight | Adaptive | 4.61 | 4.40 | 4.88 | 1920 × 1080 |
| Aurum | Adaptive | 3.75 | 4.49 | 4.62 | 1920 × 1080 |
| Lantern Row | Performance | 2.76 | 3.54 | 3.39 | 1280 × 720 |
| Gunfight | Performance | 2.57 | 3.00 | 3.03 | 1280 × 720 |
| Aurum | Performance | 2.97 | 3.64 | 3.41 | 1280 × 720 |
| Lantern Row | Native scRGB | 5.43 | 6.09 | 6.30 | 1920 × 1080 |
| Lantern Row | Native HDR10 | 6.26 | 6.89 | 6.63 | 1920 × 1080 |
| Police pursuit | Native | 3.90 | 4.00 | 4.66 | 1920 × 1080 |
| Bridge run | Native | 3.39 | 3.19 | 3.61 | 1920 × 1080 |

The longest mean Native SDR frame among the three main tests was **5.21 ms**. The target budget is 16.67 ms. The bridge run ended at 73 mph. The test samples a warm scene. Individual streaming or shader compilation stalls can still exceed the budget.

| Main route | Weapon build | Noir |
| --- | ---: | ---: |
| Initialization to test-ready | 11.25 s | 12.03 s |
| Resident at readiness | 1581 MiB | 1557 MiB |
| Peak process working set | 1904 MiB | 1854 MiB |
| Standalone executable | 117.02 MiB | 117.05 MiB |

Working sets are Windows process measurements including the offscreen capture buffers and streamed content. They vary with driver caching and residency. The figures exclude dedicated graphics memory. No extra production render targets, textures or runtime downloads were introduced. The existing 16-layer 512² RGBA8 surface array occupies about 21.3 MiB including mips. The existing 4096² enamel uses about 21.3 MiB with BC7 or 85.3 MiB with the RGBA8 fallback including mips. The new artwork reuses existing atlas rectangles. Added triangles and lights are part of streamed geometry.

## Verification and limits

- **Images.** 27 original / Noir image pairs cover 12 districts, title flyover, rain, shopfronts and live gameplay. Thirteen-frame combat and pursuit sequences were inspected for blur, trails, edge instability and rain. Review led to replacing an unstable oncoming headlight approximation and reducing venue glare. Very thin signs and partially obscured reflections can still vary between frames. The inland pond retains the smoother water fallback.
- **Display.** The same rain view was rendered in separate isolated runs to SDR, floating-point scRGB and PQ Rec. 2020, using 203 nit paper white and a 1,000 nit ceiling. Maximum channels were 637.5 nits in scRGB and 636.1 after PQ decoding to linear RGB. For midtones and shadows the 95th percentile difference between SDR and display-referred scRGB was 0.0019 on a 0–1 scale. The 95th percentile channel difference between the two HDR paths was 0.17 nits. No nonfinite or over-ceiling values were found. Windows HDR was off. The test exercised the real display shaders offscreen and did not verify physical panel calibration or HDR presentation. The low-lighting fallback also rendered successfully.
- **Compatibility.** A standalone EXE copied to an empty folder loaded 241 story cues and 121 district clips. All 381 Halcyon anchors passed. Two previous saves were parsed and converted from temporary copies. Cross-city profile transfer, the opening handoff, first mission objective chain, HEADHUNT, all 88 race repairs, 16 vehicle and 11 sound comparisons passed. The separate Archive audit reported the same single chain saw pickup warning at (−1588, 41, −318) as the prior build. The Archive, story, dialogue, controls, phone, HUD, weapon handling, map layout, AI and save sources remain byte-identical.
- **Scope.** These are scripted tests, not a full campaign playthrough or exhaustive GPU compatibility certification. Existing screen-space reflections cannot show every off-camera object. The pass uses the current probe, atlas and particle budgets. There is no hardware ray tracing, new global illumination solver, added depth-of-field blur, new texture pack or external asset loader.

## Build and reproduction

From the modular directory in PowerShell, use the existing MinGW-w64 C++17, Python 3 and Ninja setup.

```powershell
.\BUILD.cmd
python Source/Checks/CheckAudio.py --reference --weapons --anchors
python Source/Checks/NightViews.py
python Source/Checks/NightViews.py --doors
```

Ninja tracks the included files, compiles the shaders as source strings and runs `python Source/tools/pack.py build/game.exe Source/District.bin Source/Dialogue.bin gridlock.exe`. Only `gridlock.exe` is needed to play offline. The optional camera tests link a separate executable. Each writes to an isolated profile in `build/noir-*`. Allow time for compilation and about 1 GB of capture space. The regular game never reads the test routes.

The routes specify the camera, hour override, rain, fog, quality and frame counts. Outdoor comparison shots use 22:18, except for the scripted story. Gameplay and flyover views use matching inputs. Moving vehicles, people and transient effects can vary between runs. Raw SDR frames are bottom-up RGBA8 and the two display mappings produce top-down RGBA float captures. The gallery uses full-size JPEGs of the SDR frames.

## New artwork and files

All new visual designs, geometry, emblems, shader code and captures were made for this update from the supplied project. No third-party art, fonts, libraries or recordings were added to the executable. Existing licences and notices remain in place. The atlas marks and meshes are generated by the code in `world/Noir.inc` and `world/Fixtures.inc`. The gallery uses system fonts and the game's own frames. No external asset URLs or extra licences apply.

**Added**

`GRAPHICS.md`, `Night Comparison.html`, `Source/Checks/NightViews.cpp`, `Source/Checks/NightViews.py`, `Source/Checks/doors.txt`, `Source/Checks/shots.txt`, `Source/render/Air.inc`, `Source/render/Finish.inc`, `Source/render/NightLight.inc`, `Source/world/Noir.inc`

**Updated**

`DEVELOPMENT.md`, `README.txt`, `Source/halcyon/Edition.inc`, `Source/render/Geometry.inc`, `Source/render/Renderer.inc`, `Source/world/Fixtures.inc`, `Source/world/Venues.inc`, `gridlock.exe`

299 other files match the prior modular Weapon Feel ZIP byte for byte. No files were removed. Generated build products are excluded.