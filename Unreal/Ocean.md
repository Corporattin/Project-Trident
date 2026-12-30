# Spectral ocean | MV Meridian at sea

Launch Play.cmd, press V for ship view, then Space to run. Drag with the right mouse button or hold WASD to orbit. Wheel or Q/E zoom from 175 to 1800 m. Elevation stops at 2 and 86 degrees. Use 1× for natural motion. H cycles Auto, Calm (0.38 m), Swell (2.70 m) and Storm (6.40 m). Up and Down change the speed order. The HUD shows achieved / ordered knots. ETA assumes present conditions persist. Pause to compare conditions in the same place. Tab accelerates the entire simulation, so waves can appear to jump at high rates. Accelerate on the chart and return to 1× before watching the hull.

Auto runs a fictional weather event. The significant wave height Hs starts near 1.25 m and peaks at 5.90 m after 16 simulation hours. Hs describes a distribution of waves. Individual crests vary. The HUD shows the target height and signed roll and pitch in degrees. F5 saves the mode and F9 restores it paused. Older U1 checkpoints default to Auto. KCP4 also records the subsecond remainder. See [weather replay](Replay.md) for the new controls.

## Implementation

[SpectralSea.cpp](Source/Trident/SpectralSea.cpp) builds three independent 128 by 128 Fourier grids. The spectrum assigns wave energy by frequency and direction using a JONSWAP-shaped peak. A fixed seed chooses amplitudes and phases so a checkpoint can recreate the surface without saving every grid cell. Deep-water dispersion makes the longer waves travel faster. Each system is normalized so the combined expected elevation variance is Hs squared divided by 16.

| System | Patch width | Peak period | Active traveling modes |
|---|---:|---:|---:|
| Swell | 1,792 m | 12.4 s | 387 |
| Wind sea | 487 m | 6.7 s | 659 |
| Chop | 131 m | 3.1 s | 763 |

The CPU inverse FFT converts those coefficients into height, convergence, two slopes and two horizontal displacements. The solver packs pairs of real fields into complex transforms. [Ocean.cpp](Source/Trident/Ocean.cpp) samples them in fixed Cesium east/south coordinates. Each individual field repeats, with different spans to reduce visible repetition. Smaller scales fade at distance. Horizontal displacement sharpens the crests. The material uses convergence to brighten the water and concentrate foam. Sub-grid ripples remain procedural. The chart skips the FFT and the paused camera reuses the grid.

For ship motion the solver evaluates the same coefficients directly at the waterplane. This avoids grid interpolation in the physics calculation. The visual surface can differ slightly due to interpolation, crest displacement and the wake. The hull model uses the underlying linear elevation.

The hull samples pairs of points 12 m either side of center at nine longitudinal stations. Their mean supplies heave, a fitted slope supplies pitch and a damped frequency response approximates roll under the encountered wave frequencies. It shares the wave field with the mesh, excluding the vessel's own wake. [Sea.hlsl](Sea.hlsl) adds short ripples, angle-dependent reflections, glints, crest foam, bow spray and propeller wash. A speed-dependent diverging crest also displaces the mesh.

A turn rotates the local wave slopes while preserving wave phase at a given position. The stern trail projects earlier route positions into this frame, so it survives time compression and reload. Speed changes affect the whole trail immediately. Course blends over 480 m around waypoints. The track itself still follows straight legs.

Coasts.dat comes from bake.py and NOAA ETOPO 2022. Four 15-arcsecond grids cover the departure and arrival horizons. The chart still uses one-arcminute relief. Small islands can be missing. The sky samples nine layers of a moving noise volume. Shader rain, haze, cloud density and sunlight respond to synthetic conditions. Steep crests whiten and bow impacts launch small ballistic triangles. These approximate spray and breaking without solving overturning water or surf.

The assumed 290 by 32 m merchant draws 12 m. Displacement, waterplane, added mass, metacentric height and rotational inertia determine damped heave, roll and pitch. Resistance combines skin friction, form and wave allowances. Required shaft power is resistance times speed divided by assumed efficiency. Every simulated second the speed controller scales ordered knots by the cube root of available power divided by resistance relative to calm water. An assumed partial power reserve covers some added drag. This gives 18.0 knots in Calm and 16.344 knots in Storm at an 18-knot order. That speed drives movement, power, hull response and wake. It is an equilibrium estimate with immediate preset changes. There is no engine spool time or directional resistance model. These estimates lack sea-trial calibration. Unsuitable for engineering or navigation.

The material rotates wind ripples into the map frame and blends deep water with a procedural sky reflection. It estimates hull reflection by testing reflected rays against a tapered silhouette. This is approximate, especially at the ends. Spray uses 2,900 seeded launch candidates with gravity, lateral drift and smaller droplets as they age. The water mesh has 313 by 313 vertices. Neither performance on other hardware nor live weather is verified.

## Verification

Run Unreal/Setup.ps1, Unreal/Check.ps1, Unreal/TripCheck.ps1 and python Unreal/test_ocean.py. The latter requires Pillow and NumPy. Inspect Unreal/Saved/Calm.png, Storm.png, Slow.png and Resume.png. The input handler receives simulated keys. The Unreal trial checks each FFT against direct Fourier sums at three grid locations, including a negative wrapped coordinate. It also checks mean and variance and requires a success marker on both launches. An hour of one-second samples at 18 knots ordered compares measured 4 × standard deviation of elevation with the target and checks that roll increases. A restart checks the sea at the original checkpoint. The image test compares the stern crop at two speeds. These are consistency tests, not independent validation of a ship's response.

To capture 720 frames at 24 simulated frames per second, run Unreal/Capture.ps1 after the voyage tests. It runs the Unreal game with -TripTest -OceanClip, checks the impact log and frame timestamps, then calls test_ocean.py --clip. The broadside shot starts two seconds before a simulated impact selected from the first minute after hour 16. Six five-second shots cover Kingston, a course change, storm broadside, stern, a closer swell view and a low storm view. The clip hides the HUD and jumps between selected voyage states. Five intentional cuts are excluded from continuity checks. Capture speed is independent of real-time performance. The clip check measures differences between frames, not a hardware benchmark.

The compiled material is included. After editing Sea.hlsl run UnrealEditor-Cmd.exe with the absolute Trident.uproject path and -run=pythonscript -script=<absolute path to Unreal/material.py> -EnablePlugins=PythonScriptPlugin -unattended -nosplash -nullrhi. Check generated configuration changes before staging. Exclude local editor settings, tokens and caches.
