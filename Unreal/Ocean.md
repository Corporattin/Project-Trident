# U2b | MV Meridian at sea

Launch Play.cmd, press V for ship view, then Space to run. Drag with the right mouse button or hold WASD to orbit. Wheel or Q/E zoom from 175 to 1800 m. Elevation stops at 2 and 86 degrees. Use 1× for natural motion. H cycles Auto, Calm (0.38 m), Swell (2.70 m) and Storm (6.40 m). Up and Down change speed. Pause to compare conditions in the same place. Tab accelerates the entire simulation, so waves can appear to jump at high rates. Accelerate on the chart and return to 1× before watching the hull.

Auto runs a fictional weather event. The significant wave height Hs starts near 1.25 m and peaks at 5.90 m after 16 simulation hours. Hs describes a distribution of waves. Individual crests vary. The HUD shows the target height and signed roll and pitch in degrees. F5 saves the mode and F9 restores it paused. Older U1 checkpoints default to Auto. Only whole simulation seconds are saved, so a fractional second of wave phase can be lost.

## Implementation

[Ocean.cpp](Source/Trident/Ocean.cpp) superposes nine swell and eleven wind-sea components. Each uses deep-water dispersion and a phase derived from simulation time and position in the fixed Cesium east-south-up frame. Variance is normalized to Hs² / 16. The ship-relative grid stretches toward the horizon. Separating each sine into X and Y terms avoids evaluating a trigonometric function at every vertex for every component. A paused grid can be reused. Cesium provides the local ship frame and remains the chart renderer.

The hull samples pairs of points 12 m either side of center at nine longitudinal stations. Their mean supplies heave, a fitted slope supplies pitch and a damped frequency response approximates roll under the encountered wave frequencies. It shares the wave field with the mesh, excluding the vessel's own wake. [Sea.hlsl](Sea.hlsl) adds short ripples, angle-dependent reflections, glints, crest foam, bow spray and propeller wash. A speed-dependent diverging crest also displaces the mesh.

A turn rotates the local wave slopes while preserving wave phase at a given position. The stern trail projects earlier route positions into this frame, so it survives time compression and reload. Speed changes affect the whole trail immediately. Course blends over 480 m around waypoints. The track itself still follows straight legs.

Coasts.dat comes from bake.py and the same NOAA ETOPO relief pack as the chart. Five one-arcminute grids cover nearby land. Small islands can be missing. The sky samples nine layers of a moving noise volume. Shader rain, haze, cloud density and sunlight respond to synthetic conditions. Steep crests whiten and bow impacts launch small ballistic triangles. These approximate spray and breaking without solving overturning water or surf.

The assumed 290 by 32 m merchant draws 12 m. Displacement, waterplane, added mass, metacentric height and rotational inertia determine damped heave, roll and pitch. Resistance combines skin friction, form and wave allowances. Required shaft power is resistance times speed divided by assumed efficiency. The governor holds selected speed without a power ceiling. These estimates lack sea-trial calibration. Unsuitable for engineering or navigation.

## Verification

Run Unreal/Setup.ps1, Unreal/Check.ps1, Unreal/TripCheck.ps1 and python Unreal/test_ocean.py. The latter requires Pillow and NumPy. Inspect Unreal/Saved/Calm.png, Storm.png, Slow.png and Resume.png. The input handler receives simulated keys. An hour of one-second samples at 18 knots compares measured 4 × standard deviation of elevation with the target and checks that roll increases. A restart checks the sea at the original checkpoint. The image test compares the stern crop at two speeds. These are consistency tests, not independent validation of a ship's response.

To capture 480 frames at 24 simulated frames per second, run Unreal/Capture.ps1 after the voyage tests. It runs the Unreal game with -TripTest -OceanClip, checks the impact log and frame timestamps, then calls test_ocean.py --clip. The broadside shot starts two seconds before a simulated impact selected from the first minute after hour 16. Four five-second shots cover Kingston, a course change, storm broadside and stern. Three intentional cuts are excluded from continuity checks. Capture speed is independent of real-time performance. The clip check measures differences between frames, not a hardware benchmark.

The compiled material is included. After editing Sea.hlsl run UnrealEditor-Cmd.exe with the absolute Trident.uproject path and -run=pythonscript -script=<absolute path to Unreal/material.py> -EnablePlugins=PythonScriptPlugin -unattended -nosplash -nullrhi. Check generated configuration changes before staging. Exclude local editor settings, tokens and caches.
