# Reading motion on the water

## What to look for

In Blue Current, select an identified merchant and press V for the deck. Drag to orbit and scroll out to keep both ships in frame. Press X and watch the player's old wash fade. The merchant's speed and the rate at which the range changes are different quantities. A ship crossing your bow at 12 knots may only close at 5 knots. At closest approach the range briefly holds steady. O toggles optics. Use 1x for inspecting water motion.

## Design reference

Rare's [The Technical Art of Sea of Thieves, SIGGRAPH 2018, section 1.1](https://history.siggraph.org/wp-content/uploads/2022/09/2018-Talks-Ang_The-Technical-Art-of-Sea-of-Thieves.pdf) describes spectral ocean simulation, illumination at wave crests and foam that disperses and changes with conditions. Our design takes the visual cues from that public discussion. All rendering and motion here are original Godot code.

## Current implementation

- The tactical simulation still advances every two simulated seconds. The 3D view interpolates the last two position samples, up to one step behind the chart. Sector wrap jumps skip interpolation. Time acceleration advances ship travel while wave phase follows presentation time.
- In Blue Current a ship-centered mesh samples a chart-fixed surface in metres east and south. The vertex shader and CPU share a precomputed FFT field, a live wind spectrum and four directional waves, including long swells and a second harmonic that sharpens crests. Keep amplitudes, phases and storm gains in sea.gdshader and ocean.gd synchronized. The material uses the slope for reflections, adds light through crests and breaks up whitecaps with noise.
- Sample the bow, stern, beam and center for pitch, roll and vertical motion. Smaller craft sample shorter spans. This is a visual response. The water does not change fuel burn, steerage, flight limits or collision outcomes.
- The player retains a sampled stern trail. Up to six visible surface contacts get local waterline shading, bow waves and speed-dependent wash, prioritizing the selection and then distance. A held ship produces no new wake. Contact wakes use up to eight historical stern samples. The player gets a separate bow spray pass.
- A dark strip along the waterline represents ambient occlusion. Directional shadows project away from the sun and can extend abeam. The sea receives a reduced direct-light shadow contribution so reflected sky remains visible. The shadow map still has a finite 840 m range.

## Engineering decisions

1. [Spectral ocean](SpectralOcean.md) describes the bake, runtime sampling, physical limits, alternatives, cost and upgrade criteria.
2. [Foam, spray and ship wakes](WakeEffects.md) describes the memory of each passage, camera limits, failure cases and a possible foam field.
3. [Visual direction and measurements](SeaArt.md) sets priorities for readable low-detail ships and includes the reproducible before/after benchmark.


## Close approach

Close and Shadow use a velocity correction within 0.56 nm of the desired station. For a live moving leader the helm blends in its velocity, subtracting excess range error along the line of sight when too close. A named flank or stern station uses the full position error. The short steering leg must clear land and still goes through traffic avoidance. The chart shows the requested station. Rapid reversals, avoidance, loss of track and stationary targets can interrupt parallel sailing.

The rendered heading and position share a two-second interpolation interval. The speed readout, closure cue, spray and wash use distance actually covered. In automatic deck view the live followed ship stays clear of the case desk on the tested crossing. In optics the dense mesh follows the observed ship and the lens holds until the hull needs more room. A very close foreground object may fall inside the optics near clip plane.

A critically damped response filters wave samples by hull length. Port shelter uses nearest mooring distance over 0.6 to 4 nm. Squall gain follows the player's area. These are visual approximations. The sea uses a soft reflected hull envelope for nearby ships. Premultiplied viewport blending and clipping distant submerged terrain beyond 12 km and fogged land beyond 18 km reduce horizon seams.


## Steering response

Gravely and Thetis now add a signed, speed-dependent heel to the wave roll. The renderer measures heading change across the last two-second simulation interval and normalizes it by the ship's turn limit. At full demand the DDG leans up to four degrees and the cutter up to five. A first-order filter eases the motion in and out on presentation time. These are animation tuning values. The effect has no authority over the simulated course or collision tests.
