# U3.0 and U3.1 | Weather replay

Launch Play.cmd. Start paused and use the chart or press V for the ship. The original Auto voyage remains the default. The two replay sources work offline.

| Control | Action |
|---|---|
| P | Show or hide the weather panel. In chart mode pan with WASD to move the centre crosshair. In follow mode sample the ship. |
| B | Pause and select the uniform NDBC replay at 24 January 2024, 12:10 UTC. |
| G | Pause and select the synthetic squall at its start. |
| K | Jump to peak wind for the squall or the reference time for the buoy. |
| Left / Right | Pause and move replay forcing one hour earlier or later, within the reference window. This changes conditions in place. It does not move the ship. |
| Space / Tab | Run or pause and cycle the simulation rate. |
| H | Return to Legacy Auto from replay or cycle Auto, Calm, Swell and Storm. |
| F5 / F9 | Save and load the voyage. Loading pauses the clock. |

**Try the delay.** Press G, K, V. At +9 h 24 min the wind reaches 22 m/s with 5.97 m significant wave height. Press Right twice. Two hours later wind has eased to 17.49 m/s while significant height is still 6.51 m. The gold trace shows wind and the turquoise trace shows significant wave height on separate scales. The white line marks the active sample. To actually sail those two hours use Space and Tab instead of seeking.

## Scope and data

The probe displays the queried location. Both playable replays deliberately apply the same record throughout the region. The buoy measurements are point observations, not local measurements at the crosshair. The earlier [weather study](../docs/MarineWeather.md) documents the observations and fictional model. The NOAA NDBC 42058 replay covers 240 hourly samples from 20 January 00:10 through 29 January 23:10 UTC in 2024. At the last valid sample the voyage pauses. Select a different source or seek back. Wind height is unspecified. Do not interpret these speeds as standardized 10 m wind.

Squall v1 has 240 six-minute samples. The displayed UTC uses a fictional scenario start of 20 January 2024 00:10 UTC. Beyond +23 h 54 min the labelled authored tail relaxes the wind toward 5 m/s and wind-sea energy toward 0.16 square metres. The separate swell continues. The record does not repeat. Arrow keys clamp to the reference window.

Significant height affects wave energy, hull motion, the speed model and the existing procedural weather visuals. Rain, clouds and haze remain artistic effects. Wind and wave directions are true bearings **from** the source. Period and bearing describe wind sea in the squall and the dominant waves in the buoy replay. The FFT still uses its existing period and direction settings. Spatial currents, optical visibility and directional spectral forcing are later U3 milestones. Unknown fields are not zero measurements.

## Implementation

[UVoyageWorld](Source/Trident/VoyageWorld.h) owns the [simulation](Source/Trident/MarineEnvironment.h). Its [provider and clock](Source/Trident/ReplayProvider.cpp) use portable C++. The pawn still owns the route geometry, local controls and presentation. All active profiles are uniform, so the tick integrator can use a fixed query coordinate until spatial steering arrives. A test-only authored gradient checks the coordinate contract. Legacy distance remains integer thousandths of knot-seconds. Rendering interpolates between completed one-second ticks. Changing replay time changes the UTC offset, leaving elapsed voyage time and the distance accumulator intact.

KCP4 stores the profile, UTC anchor, offset, revision, spectrum seed and subsecond remainder alongside voyage state and checksum. KCP1 through KCP3 load as Legacy. The buoy digest is pinned in WeatherPanel.cpp. If the file is missing or changed the game reports an error instead of treating it as calm. Bump the revision and digest deliberately for a replacement dataset.

## Verification

Run Unreal/Setup.ps1, Unreal/WeatherCheck.ps1, Unreal/TripCheck.ps1, python Unreal/test_ocean.py and Unreal/Check.ps1. The weather suite uses two Unreal processes and Saved/Weather.u1. It compares reference rows and every midpoint, tests geographic and timing boundaries, checks 24 hours at 1x, 60x and 7200x, sends inputs through the game handler and compares rendered frames across a paused restart. Inspect Saved/WeatherBuoy.png, WeatherShip.png, WeatherPeak.png, WeatherSave.png, WeatherResume.png and WeatherLag.png. These test slots are separate from Saved/Passage.u1.

The small CSVs are checked in. To rebuild from the [NOAA archive](https://www.ndbc.noaa.gov/data/historical/stdmet/42058h2024.txt.gz) in the existing data directory, run `node Unreal/weather.cjs ../TridentWorldData`. The exporter verifies the archive against world/sources.json, reads the same five fields as world/relief.py and runs the actual atlas interpolation and squall functions to produce an independent expected table. Only the buoy file is required for ordinary play.
