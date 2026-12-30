# U3.2 | Caribbean weather and surface flow

This is a deterministic offline scenario for gameplay. Its front, currents, gusts and visibility are fictional. Use B or G for the separate [reference replays](Replay.md).

## Explore the weather

Launch Play.cmd. M selects regional weather at the elapsed voyage time and pauses. The default launch still uses Legacy Auto. In chart view, press 3 and K to place the weather at hour 16 over the central Caribbean. Use L to cycle wind, current, rain and visibility. Arrows point in the direction of travel. The panel displays true wind **from** and surface flow **toward**. Red means faster flow, heavier rain or shorter visual range depending on the layer. The probe samples the gold crosshair in chart view and the ship in follow view. They may be hundreds of kilometres apart.

* Use Left and Right to shift forcing by an hour without changing your position. K selects hour 16. M realigns forcing to the elapsed voyage. P hides the probe and overlay.
* To sail into the system, start a fresh passage with M and Space. Use Tab to accelerate on the chart. The ship meets the system near hours 12 to 18. Return to 1x and press V to see local conditions.
* F selects calm fog, J dry high swell and C clear crosswind. Each selects hour 16. H returns to Legacy. F5 saves and F9 restores paused. Existing weather profiles remain available.
* Local wave height drives spectral energy, hull response and wave resistance. Wind influences rain direction, spray and ripple strength. Current vectors are available for observation. The existing vessel follows its fixed route. Current compensation, leeway, advecting wakes and full directional wave forcing belong to U3.3. Optical visibility is an environmental input. Radar and ELINT detection are separate future systems.

## Model and assumptions

[Caribbean.cpp](Source/Trident/Caribbean.cpp) evaluates regional-v1 on a 0.1-degree grid with ten-minute UTC keys. Coordinates use WGS84 longitude and latitude, east and north velocity in m/s, 10 m mean wind, surface current at zero reference depth, Pa, kelvin, cloud and humidity fractions, metres and mm/h. Jet, eddy, storm track and relaxation coefficients are design choices. There is no live feed, tidal forcing, depth profile, independent forecast or calibrated local climatology.

The moving low travels west at 32 km/h and north at 5 km/h with counterclockwise inflow, underlying trade winds and asymmetric moving rain bands. A gust envelope varies within key intervals. Local solar time modulates daylight with simplified twelve-hour days. Moisture, pressure, temperature, cloud base and optical extinction respond separately. Wind sea builds with a two-hour response and decays over six hours. A separate swell adds in quadrature. A westward background flow and eddy combine with a wind-driven surface anomaly that responds over three hours. The history integral uses half-hour samples over the preceding day. No external total-current field is ingested.

Two cached time slices share spatial nodes. Wind and current components interpolate before conversion to bearings. Near coasts a direct water-column calculation avoids averaging marine fields across land. The water mask uses negative elevations from the project's [NOAA ETOPO 2022 source](../world/sources.json), with 720 by 720 north-to-south samples at one arcminute, 84 W to 72 W and 20 N to 8 N. It is a coarse mask unsuitable for navigation. Rebuild with python Unreal/water_mask.py ../TridentWorldData. The loader checks the 64,800-byte mask against the digest pinned in WeatherPanel.cpp. Coverage is 30 days from the replay epoch. The probe flags land or missing coverage and the integrator stops before advancing into invalid conditions.

The sea, coast and lit hull materials share an approximate contrast falloff exp(-3.912 times distance / visual range). Rain is included once in optical extinction. The hull uses pixel depth and the sea uses horizontal distance. This local approximation does not integrate conditions along an entire observation path. Rebuild both materials together with [material.py](material.py).

## Verification

Run Unreal/Setup.ps1 then Unreal/RegionalCheck.ps1 and python Unreal/test_regional.py. The test uses an isolated Regional.u1 slot, verifies land and expiry, continuity, time acceleration and cache independence, exercises all four overlays and all profiles, then resumes the voyage in a second process. Check Saved/Field0.png through Field7.png and RegionalResume.png. Run WeatherCheck.ps1, TripCheck.ps1, python Unreal/test_ocean.py and Check.ps1 for earlier milestones.

Run Unreal/RegionalCheck.ps1 -Clip and python Unreal/test_regional.py --clip for 720 frames at 24 simulated fps. The first three shots repeat the same ten simulated hours at 7200x for wind, current and rain. The remaining shots use selected weather times at 1x for the front, calm fog and dry swell. Cuts are intentional. Capture timing is independent of rendering performance.
