# U3.4b | Merchant realism

## On the bridge

Launch Play.cmd in the project root. Press P to clear weather arrows. Press 1 for Kingston, I to cycle nearby chart contacts and U to center the selected ship. V returns to the player ship. Press Space to run and Tab twice for 60x. At the start, inbound feeder 400001 encounters the southbound player off Jamaica. Select the feeder to compare its white baseline with the mint diversion. Its label changes to Avoiding. The chart also shows out-of-view and chart-only traffic for development. Use 2 for the holding area off Colon.

## Fleet and local activity

There are 2,059 sailings across 30 scenario days plus four warm-up days. The 1,249 canal legs, 242 Kingston calls, 340 east/west crossings and 81 assist tasks from [U3.4](Traffic.md) retain separate random streams. Two opening encounters, 102 day-boat sorties, 34 coastal cargo trips and nine cruise sailings complete the population. Three fishing hulls depart in staggered morning slots, slow over the working legs and return in the same day. The coastal service and cruise rotations have their own repeated identities. These rates and timings are authored.

[shipyard.py](shipyard.py) generates seven original designs in Blender using the project's hull loft and palette. Each has its own geometry, with dimensions chosen for the simulation. The new models plus the four existing meshes occupy about 3.7 MB in the Unreal content directory.

| Type | Length x beam (m) | Identifying features |
|---|---|---|
| LNG | 288 x 46 | Four spherical tank covers, outboard piping, elevated vents |
| LPG | 230 x 36 | Low tank casings, domes, manifold and pipe runs |
| Vehicle carrier | 200 x 32 | Enclosed vehicle decks, stern ramp, forward bridge |
| Feeder | 166 x 25 | Seven container bays, two deck cranes |
| Passenger | 218 x 33 | Stepped decks, lifeboats and upper pool |
| Fishing | 25 x 8 | Stern gantry, net drum, forward wheelhouse |
| Coastal cargo | 75 x 14 | Three hatch covers, aft house |

Aggregate tankers without a product assignment, general cargo, refrigerated and other unknown classes remain explicit chart contacts. Models are simplified visual studies. They imply no canal clearance.

## Historical calibration

The [World Bank and IMF density catalog](https://datacatalog.worldbank.org/search/dataset/0037580/global-shipping-traffic-density) describes a global composite of hourly AIS positions from January 2015 through February 2021. The [download mirror](https://zenodo.org/records/16894236) supplied shipdensity_global.zip. Its MD5 matched e8f98c56fa1306225b81558c0a23da21. The source raster stays outside the repository. We sampled a 2400 by 2400 window at 84 W to 72 W, 8 N to 20 N and traced two prominent corridors. [ais_fit.py](ais_fit.py) compares mean raster intensity in an 11-cell band at 0.01 degree latitude intervals between 11 N and 18.6 N. The baseline uses the previous U3.4 nominal lane centers with direction offsets. The revised sample uses generated routes including position jitter.

| Corridor | Legs | Old mean | New mean | Ratio |
|---|---:|---:|---:|---:|
| Yucatan | 493 | 1,797,249 | 3,190,969 | 1.78 |
| Windward | 409 | 1,836,791 | 3,495,613 | 1.90 |

These are relative raster values on the same historical composite used for fitting. They do not measure prediction accuracy, vessel counts, traffic direction or voyage frequency. Other routes, holding assignments and daily schedules are still scenario choices. The build checks the whole route set against the coarse land mask.

## Motion and encounters

The simulator rounds moving corners with quadratic curves and applies a speed transition before and after waiting. Staggered offshore slots include a small length-dependent swing. The nominal reservation check still evaluates piecewise linear legs. The scenario delayed 687 departures in ten-minute increments before runtime. Nominal separation does not guarantee separation after maneuvering.

The civilian controller samples the player every 15 simulated seconds independently of drawing distance and camera. It predicts closest approach from relative ground velocity, distinguishes head-on, crossing, overtaking and stand-on cases, and tests a smooth starboard or pass-astern diversion against water coverage and nearby traffic. The maneuver fits within one moving leg and returns to the original schedule. A save includes the active diversion. Existing regional saves can be read but use the new schedule. The opening encounter was sampled every two seconds. Center separation increased from 33.7 m on the unaltered track to 1,046.8 m under the controller.

The rules are inspired by the [IMO overview of COLREGs](https://www.imo.org/en/about/conventions/pages/colreg.aspx). Gameplay limits include a 650 m risk threshold, a ten-minute horizon and no continuous replanning during an accepted alteration. The player retains control. Other civilian pairs use advance scheduling. The controller does not implement every vessel priority, restricted visibility rule, emergency stop or collision response. It is unsuitable for navigation.

Visible hull motion uses 18 samples from the same spectral surface as the ocean. Paired stations estimate heave, pitch and roll. Wake strength depends on velocity through water, beam and length. The nearest moving merchant gets an additional shader pass for contact shading, diverging foam and propeller wash. Navigation lights are stylized emissive points with view-dependent red, green and white sectors, plus white lights for waiting ships. There is no certified photometry, full fishing signal set or hydrodynamic solver for merchant machinery.

## Reproduction and tests

1. Use Blender 5.3 in background mode with --factory-startup --python Unreal/shipyard.py, then run python Unreal/traffic.py with NumPy. Only the generated Fleet_*.dat files and schedule are required at runtime.
2. To repeat the historical comparison use python Unreal/ais_fit.py path/to/shipdensity_global.tif with Rasterio and NumPy. The game does not download AIS.
3. Build TridentEditor and run Unreal/TrafficCheck.ps1 then python Unreal/test_traffic.py. The tests use a separate checkpoint. They verify 11 models, duty fixtures, 720 hourly identity samples, unloading, reacquisition, hold timing, recovery, and arrival in three Unreal sessions. The queue reference is dry bulk hull 5100070, voyage 100070, release at elapsed second 3322.209.
4. Run Unreal/FleetClip.ps1 for 960 frames. Encode Saved/Fleet%04d.png starting at 1 at 24 fps. The eight four-second ship shots use selected scheduled contacts with a scripted camera in daylight or night presets. The two chart cuts show the opening encounter at 288x and the roadstead at 1152x. The montage jumps in time between shots.
