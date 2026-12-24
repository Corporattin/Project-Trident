# Spectral ocean | Technical plan

## Decision

Keep the Compatibility renderer for the playable build. Use an offline inverse Fourier transform to create a moving band of waves, combine it with independent long waves in world space, and sample that same surface under every visible hull. A live 16 x 16 CPU inverse FFT adds a second wind band. A continuously evolving GPU spectrum is a later experiment. The immediate quality target is a recognizable swell crossing the space between two ships without dragging the sea around when the camera turns.

Rare describes an FFT surface, art-directed color at wave peaks, foam and separate local water effects in [The Technical Art of Sea of Thieves, section 1](https://history.siggraph.org/wp-content/uploads/2022/09/2018-Talks-Ang_The-Technical-Art-of-Sea-of-Thieves.pdf). [Tessendorf's course notes](https://jtessen.people.clemson.edu/reports/papers_files/coursenotes2004.pdf) explain statistical wave synthesis. [GPU Gems, chapter 1](https://developer.nvidia.com/gpugems/gpugems/part-i-natural-effects/chapter-1-effective-water-simulation-physical-models) discusses separating geometric waves from finer shading detail. These are design references. Trident's constants and implementation are its own.

## Why this architecture fits

| Option | Benefit | Main cost or failure | Decision |
| --- | --- | --- | --- |
| A few sine waves | Stable sampling on CPU and GPU | Long parallel ridges reveal the function, particularly from above | Retain as swell and fallback |
| Many Gerstner waves | Sharper forward-leaning crests | More trigonometry and inverse horizontal displacement under hulls | Consider for a handful of dominant peaks |
| Baked spectrum | Deterministic, no per-frame FFT, CPU height lookup available immediately | Repeats in space and time, fixed wind distribution | Implemented first |
| Live spectral cascades | Vary wind, cross seas and chop without a short loop | Renderer change, GPU synchronization and CPU query design | Prototype only if tests reveal repetition |
| Local shallow-water grid | Breakers, harbor shelter, interacting waves | Needs reliable depth, stable boundaries and a small simulation step | Later harbor experiment |
| Full 3D fluid simulation | Local splashes at close range | Volume and timestep cost scale poorly over a patrol sector | Exclude from the tactical world |

Godot's [compute shader documentation](https://docs.godotengine.org/en/stable/tutorials/shaders/compute_shaders.html) limits compute to RenderingDevice renderers. Switching this OpenGL project to Forward+ would affect every exercise, transparent material and lighting setup. A precomputed field keeps a standard Godot checkout playable. No player needs Python, NumPy or a custom engine.

## What runs today

### 1. Build the field

Run `python tools/bake_sea.py` from the project root with Python 3 and NumPy. The checked-in [generator](../tools/bake_sea.py) uses seed 62123. The current bake used NumPy 2.3.4. It emits [spectrum.png](../living/spectrum.png). Treat this PNG as numeric data. Do not color-correct it or apply lossy compression.

- A 384 m square at 96 × 96 gives 4 m per cell. The minimum nonzero angular wavenumber is 2π/384. A cutoff at 0.39 radians/m limits the shortest represented wavelength to about 16 m. Smaller detail belongs in the normal and foam passes. The current inner water mesh spacing is about 3.6 m.
- For each wave vector k, weight Gaussian complex amplitudes by the square root of a Phillips-style spectrum. Energy varies with squared alignment to the chosen wind, inverse fourth power of magnitude, and soft limits at both ends. Opposing directions receive 13% weight. There is no calibrated wind-speed claim.
- Use deep-water angular frequency √(9.81 |k|). Round cycles per 24 seconds to integers to close the loop. This changes phase speed slightly. Inverse-transform the complex field and its two derivatives, multiplying frequency coefficients by i times each component of k. Real projection yields real height and slopes.
- Normalize the entire sequence together to 0.49 m RMS height. Per-frame normalization would visibly pump the sea. The generator checks periodicity and rejects out-of-range channels before packing. Measured maxima for this bake are 1.994 m absolute height and 0.1574 and 0.1447 absolute slope.
- Each frame stores signed height in red over ±2.5 m and derivatives in green and blue over ±0.24. The height quantization step is about 1.96 cm before interpolation. A wrapped one-cell border surrounds each tile. 12 × 8 frames produce a 1176 × 784 RGBA image, 3,687,936 decoded bytes per copy and 2,962,849 bytes on disk. Driver storage and the CPU image are additional costs.

### 2. Reconstruct the surface

[Ocean script](../ocean.gd) reads the PNG directly and creates a texture at runtime. [Sea shader](../sea.gdshader) uses linear filtering, explicit level zero and no sRGB conversion. Within each 4 Hz pair, interpolate neighboring frames by the fractional clock. Sample the tile interior at texel centers and wrap frame 95 back to 0. Border pixels let hardware interpolation cross the tile boundary without reading the adjacent time slice. A second wrap handles near-zero negative coordinates that round up to exactly 96 on float32.

The vertex stage adds height. The fragment stage uses both derivatives and height for highlights, trough shading and illuminated crests. Long waves have independent clocks and do not reset with the baked band. Fine facets fade with distance and grazing angle. CPU queries use the same coordinates, interpolation and analytic contributions. This is a shared continuous approximation. Rendered triangles between vertices and the CPU surface will differ slightly. Shading slopes are interpolated spectral derivatives, not exact derivatives of the bilinear height.

### 3. Preserve navigation

The local sea is transformed into chart metres using the rendered heading and interpolated position. Keep ship travel on the simulation clock and wave animation on the presentation clock. At 60× this is a cinematic compromise. Under fast travel the hull crosses more waves per rendered frame. Never use that accelerated visual response directly for damage, navigation or deck availability. Save files contain no FFT state. A restored session may present a different wave phase.

## Live wind and parity

[living/wind_sea.gd](../living/wind_sea.gd) solves a 320 m periodic patch four times per presentation second. Two floating point textures hold height and finite difference slopes. Bilinear samples blend between steps. Storms change directional weights while the phases keep advancing. The baked alpha channel carries advected crest foam with a 2.1 s decay constant.

The replay checks a direct Fourier sum and damping at two frame rates. The shader parity test sampled 1,280 points including negative positions and loop boundaries. RMS height difference was 0.57 mm with a 2.39 mm peak before triangle interpolation.

## Further experiments beyond the current CPU implementation

1. **Measure visible repetition and error.** Record a stationary broadside view for 72 seconds, then cruise across two tile boundaries. Compare a fixed point at 23.99 and 24.01 s. Render height into a diagnostic buffer and compare with the CPU sampler at 100 chart points. Proposed acceptance is under 3 cm RMS at mesh vertices with no seam outlier above 8 cm. Track triangle interpolation error separately. Repeat at negative coordinates and at the four sector edges.
2. **Art-direct sea states.** Define sheltered, trade-wind and squall profiles with wind axis, swell direction, amplitude, crest tint and foam persistence. Rotate sampling coordinates and transform derivatives back with the transpose. Crossfade two decorrelated fields over tens of seconds. Avoid sliding a single phase field when the wind turns. Use the same blend for hulls. A second independent atlas adds approximately one more copy of the current memory cost.
3. **Condition hull response.** Fit a plane through multiple hull samples, then integrate a damped response per vessel with a capped real-time step. Tune small boats to follow short chop more quickly than a destroyer. Preserve the horizon as a stable reference in the tactical camera. Keep large visual motions from clipping a parked helicopter. Do not enable operational penalties before playtesting.
4. **Evaluate GPU cascades on a separate branch.** Start with two 128² periodic domains at 128 and 512 m, smooth spectral overlap and independently seeded phases. Run frequency evolution, horizontal and vertical inverse transforms, normalization and slope generation. Two RGBA16F ping-pong textures for two such domains require about 512 KiB before spectra, displacement, foam and history. Seven radix-2 stages per axis give 28 stage passes across the two domains for one packed transform. Additional output channels may need extra passes. Measure barriers and compute time before scaling to 256².
5. **Keep CPU interaction economical.** Reconstruct a small set of energetic modes on CPU or batch delayed height samples for visible ships. Never synchronously read back an entire texture every gameplay frame. Test a moving cutter against delayed samples and switch back to the shared bake on unacceptable lag. Preserve source-compatible fallback materials.
6. **Only then approach shore.** Coarse Natural Earth depth bands support color and broad masks. They cannot locate reefs, individual breakers or safe harbor depths. Use a vetted local elevation tile, shoreline distance and boundary damping before experimenting with shallow-water dispersion. Check that a coarse-to-fine transition never draws a breaking wave across a marked channel.

## Release gate

Keep the current path until the alternative wins a blind comparison on repetition, crest readability and ship contact, passes every exercise and saves, and meets the [measurement budget](SeaArt.md). Include a clean checkout with no import cache. The automated seam test checks CPU periodicity and texture availability. It does not establish GPU parity, bathymetric accuracy or physical seaworthiness.
