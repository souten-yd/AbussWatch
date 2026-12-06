# AbussWatch — 開発方針

## Prototype
Tap destination / drag or calibrated accelerometer tilt; all attacks automatic. 30-second waves, three distinct randomized blessings, boss every fifth wave. Offline procedural graphics, venom and impact particles, lightning, simple tone audio, best kills persisted. No real-device performance claims.

## Graphics architecture and acceptance
- Static arena rendered once into a PSRAM RGB565 backdrop. Composite dynamic objects once per frame, restore previous 32x32 tile footprints from backdrop, then transfer the union of old and new dirty tiles as horizontal runs using clipping. Full redraw only for screen transitions. Menus update on input/state changes.
- At 466x466 the two canvases consume approximately 848 KiB before overhead. No per-frame heap allocation in game simulation.
- Measure actual transfer time, frame duration, dirty_pixels/full_pixels, rectangle count, heap, PSRAM, battery and heat. Verify clip-based pushes really reduce panel traffic; if not, use packed tile buffers and explicit rectangle transfers. Compare frame captures against reference full redraw, including old positions, overlapping actors, expired particles, HUD and edge tiles.
- A dense late wave can dirty most tiles. Benchmark coalescing and full-frame threshold; do not force full transfers during sparse play. Prioritize stable frame time over a hard target.
- Next: palette-indexed original sprite atlas (16–32 logical pixels), shared animation frames, cached rotation/scale variants, pre-rendered slash/glow layers, bounded pooling, lookup tables, particle density LOD, HUD only on actual value changes, skip unchanged tiles, merge vertically when beneficial. Do not introduce full-screen alpha or dynamic per-frame allocation. Keep animation quality at low load; reduce minor particles before degrading controls, enemies or HUD.
- Preserve old/new bounds including overshoot and effect tails. Test clipping at circular panel edges. Use 25–30 fps target only until measured.

## Audio and game expansion
- Replace tone prototype with original/licensed compressed music, sampled SFX and voice clips, with nonblocking bounded mixer; verify I2S and storage budget. Add haptics and configurable intensity.
- Expand character, enemy and boss animation, weapons, evolutions and permanent progression. Add save/resume and difficulty scaling. Add gyro/accelerometer fusion and sensitivity/calibration UI after axis validation.
- Validate clean firmware build, upload, orientation, touch, IMU, audio, display updates and prolonged play. Release only after physical testing.
