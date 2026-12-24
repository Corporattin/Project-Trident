# Reading motion on the water

## What to look for

In Blue Current, select an identified merchant and press V for the deck. Drag to orbit and scroll out to keep both ships in frame. Press X and watch the player's old wash fade. The merchant's speed and the rate at which the range changes are different quantities. A ship crossing your bow at 12 knots may only close at 5 knots. At closest approach the range briefly holds steady. O toggles optics. Use 1x for inspecting water motion.

## Design reference

Rare's [The Technical Art of Sea of Thieves, SIGGRAPH 2018, section 1.1](https://history.siggraph.org/wp-content/uploads/2022/09/2018-Talks-Ang_The-Technical-Art-of-Sea-of-Thieves.pdf) describes spectral ocean simulation, illumination at wave crests and foam that disperses and changes with conditions. Our design takes the visual cues from that public discussion. All rendering and motion here are original Godot code.

## Current implementation

- The tactical simulation still advances every two simulated seconds. The 3D view interpolates the last two position samples, up to one step behind the chart. Sector wrap jumps skip interpolation. Time acceleration advances ship travel while wave phase follows presentation time.
- In Blue Current a ship-centered mesh samples a chart-fixed surface in metres east and south. The vertex shader and CPU share a precomputed FFT field plus four directional waves, including long swells and a second harmonic that sharpens crests. Keep amplitudes, phases and storm gains in sea.gdshader and ocean.gd synchronized. The material uses the slope for reflections, adds light through crests and breaks up whitecaps with noise.
- Sample the bow, stern, beam and center for pitch, roll and vertical motion. Smaller craft sample shorter spans. This is a visual response. The water does not change fuel burn, steerage, flight limits or collision outcomes.
- The player retains a sampled stern trail. Up to six visible surface contacts get local waterline shading, bow waves and speed-dependent wash, prioritizing the selection and then distance. A held ship produces no new wake. Contact wakes use up to eight historical stern samples. The player gets a separate bow spray pass.
- A dark strip along the waterline represents ambient occlusion. Directional shadows project away from the sun and can extend abeam. The sea receives a reduced direct-light shadow contribution so reflected sky remains visible. The shadow map still has a finite 840 m range.

## Engineering decisions

1. [Spectral ocean](SpectralOcean.md) describes the bake, runtime sampling, physical limits, alternatives, cost and upgrade criteria.
2. [Foam, spray and ship wakes](WakeEffects.md) describes the memory of each passage, camera limits, failure cases and a possible foam field.
3. [Visual direction and measurements](SeaArt.md) sets priorities for readable low-detail ships and includes the reproducible before/after benchmark.
