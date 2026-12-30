# U2 | MV Meridian at sea

Launch Play.cmd, press V for ship view, then Space to run. Use 1× for natural motion. H cycles Auto, Calm (0.38 m), Swell (2.70 m) and Storm (6.40 m). Up and Down change speed. Pause to compare conditions in the same place. Tab accelerates the entire simulation, so waves can appear to jump at high rates. Accelerate on the chart and return to 1× before watching the hull.

Auto runs a fictional weather event. The significant wave height Hs starts near 1.25 m and peaks at 5.90 m after 16 simulation hours. Hs describes a distribution of waves. Individual crests vary. The HUD shows the target height and signed roll and pitch in degrees. F5 saves the mode and F9 restores it paused. Older U1 checkpoints default to Auto. Only whole simulation seconds are saved, so a fractional second of wave phase can be lost.

## Implementation

[Ocean.cpp](Source/Trident/Ocean.cpp) superposes nine swell and eleven wind-sea components. Each uses deep-water dispersion and a phase derived from simulation time and distance along the track. Variance is normalized to Hs² / 16. The ship-relative grid stretches toward the horizon. Separating each sine into X and Y terms avoids evaluating a trigonometric function at every vertex for every component. A paused grid can be reused. Cesium provides the local ship frame and remains the chart renderer.

The hull samples pairs of points 12 m either side of center at nine longitudinal stations. Their mean supplies heave, a fitted slope supplies pitch and a damped frequency response approximates roll under the encountered wave frequencies. It shares the wave field with the mesh, excluding the vessel's own wake. [Sea.hlsl](Sea.hlsl) adds short ripples, angle-dependent reflections, glints, crest foam, bow spray and propeller wash. A speed-dependent diverging crest also displaces the mesh.

The ocean is an open-water approximation. The close view hides the chart terrain, so there is no shore transition. The sky is procedural. The wave directions and wake turn with the vessel, without persistent trail history. Foam is shaded rather than simulated particles. Preset changes are immediate. Hull constants have not been calibrated against observations. There is no live weather, shallow-water breaking, flooding or wave drag on voyage speed. This is a presentation and motion model, unsuitable for navigation or engineering.

## Verification

Run Unreal/Setup.ps1, Unreal/Check.ps1, Unreal/TripCheck.ps1 and python Unreal/test_ocean.py. The latter requires Pillow and NumPy. Inspect Unreal/Saved/Calm.png, Storm.png, Slow.png and Resume.png. The input handler receives simulated keys. An hour of one-second samples at 18 knots compares measured 4 × standard deviation of elevation with the target and checks that roll increases. A restart checks the sea at the original checkpoint. The image test compares the stern crop at two speeds. These are consistency tests, not independent validation of a ship's response.

To capture 240 frames at 24 simulated frames per second, use the TripTest invocation in TripCheck.ps1 with -OceanClip and run python Unreal/test_ocean.py --clip after normal tests. Capture speed is independent of real-time performance. The clip check measures differences between frames, not a hardware benchmark.

The compiled material is included. After editing Sea.hlsl run UnrealEditor-Cmd.exe with the absolute Trident.uproject path and -run=pythonscript -script=<absolute path to Unreal/material.py> -EnablePlugins=PythonScriptPlugin -unattended -nosplash -nullrhi. Check generated configuration changes before staging. Exclude local editor settings, tokens and caches.
