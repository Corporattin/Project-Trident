# Orra | U4.2 offshore survey

Launch [Survey.cmd](Survey.cmd), then press X and M on the bridge. The clock starts paused at 03:00 UTC on 7 October 2017. This is a strategic chart in the Unreal game. The Caribbean voyage stays paused. Press Enter to switch between the chart and the selected voyage in 3D. The survey has a separate calendar for studying routes. It cannot settle evacuation orders.

## U4.2b | Coastal view

Space toggles real-time movement in 3D. Enter returns to the chart at the same UTC and selection. The chart retains its previous compression. Tab cycles ships. H looks for another ship approaching or receiving service. P frames the nearest generated port when one is in range. Use Q and E or the wheel to zoom, arrows or right drag to orbit a vessel and F8 for a steady heading. X leaves the survey paused on the Caribbean bridge.

The camera uses a local east-south-up frame with the selected ship at its origin. The geographic position remains on the route. The central terrain mesh uses roughly 45 m spacing, interpolated from the old relief with procedural variation. This adds visual detail without increasing depth accuracy. More distant vertices are spaced progressively further apart. A single cached mesh combines rock, sand, tree clusters, buildings, container yards, storage tanks and cranes. Terrain rebuilds after 1.9 km of travel. Hull geometry is limited to a 10.5 km radius. Ports are illustrative and the ship stops offshore.

Wind and waves lose energy when separate upwind and up-wave traces encounter terrain. A synthetic tidal component follows depth contours and combines with wind drift and background flow. Ship speed incorporates along-track current, wave exposure and reduced approach speed. The chart wind arrows show offshore forcing, while vessel readouts and the spectral ocean use the local estimate. The shared wave response still approximates the selected vessel with merchant dynamics. Neighbors share its motion. No validated tidal model, coastal wave diffraction, precise port survey or individual ship handling is implied.

The runtime extends service legs to five pilot stations, increases through traffic and reserves conflict-free departures. For each pair it minimizes relative distance over every shared straight segment and stationary service interval. If separation falls below 600 m, the later scheduled departure moves by five minutes and the simulation recomputes its transit. This is preventive scheduling for the authored fleet. It does not steer around unexpected player maneuvers.

UE 5.7 PacificCheck.ps1 passed at 1024 by 640 with 245 trips, 24 delayed service-bound departures, depth checks and pairwise separation. Pack preparation took 72.5 ms in one run. PacificCheck.ps1 -Local passed at 1280 by 800 including chart return, steady view and port inspection. A cold port mesh and material setup took 94 ms, so a first-entry hitch remains possible. Inspect Saved/OrraViewSea.png, OrraViewCoast.png and OrraViewPort.png. The earlier U4.2 measurements below describe the previous timetable.

| Control | Result |
|---|---|
| Space and T | Run or pause, cycle through 1, 4 and 0.25 simulated hours per second |
| Left and right | Pause and step an hour, bounded by the survey window |
| Click a vessel or Tab | Inspect an active voyage. When it leaves the chart the next active voyage is selected |
| Up and down, V | Zoom around the selected vessel and toggle following. The overview is north up |
| W and L | Wind arrows point downwind. Gold wind arrows flag significant wave heights above 3 m. Hide or show the other routes |
| F7 and R | Toggle higher text contrast, or reset the clock and framing |
| M and X | Return to the rehearsal, or exit to the paused bridge |

On the command desk, O inspects East Haven. For a custom fix press I to import an [atlas draft](Command.md), then O to explicitly apply Orra to that location. K reloads Kingston. C returns to the two orders. The same imported coordinates can be ocean in the original world and dry in this fictional one. The pack registry therefore requires the alternate layer to be chosen explicitly.

## Geography and evidence

The theatre covers 152.5 to 155.5 E and 30.75 to 33.25 N. The map uses a local rectangular projection scaled at 32 N. WGS84 positions stay in longitude, latitude order. The [NOAA ETOPO 2022 base](https://doi.org/10.25921/fd45-gt74) is the project's 60 arcsecond EGM2008 derivative, described in [world data notes](../docs/World.md). The original source cells here were all underwater, between 7,425 and 3,242 m below the reference surface. The generator checks this before building.

[orra.py](orra.py) adds fictional volcanic ridges, warped shorelines, small islands and submerged shelves. Relief tapers back into the original basin. Its 1440 by 1200 signed metre grid spans roughly 197 by 232 m per cell. The underlying real-world bathymetry remains at its original lower detail. Shaded relief, coastal tint and depth contours derive from the same surface used for clearance. No edits to the Earth or Caribbean packs are required. The invented coastline, vertical reference at sea level, depths and service areas are unsuitable for real navigation.

## Forcing and traffic

Generated using Copernicus Climate Change Service information, ECMWF ERA5 and ERA5-Ocean, via [Open-Meteo historical weather](https://open-meteo.com/en/docs/historical-weather-api) and [marine data](https://open-meteo.com/en/docs/marine-weather-api). [Copernicus dataset](https://doi.org/10.24381/cds.adbb2d47) and [Open-Meteo terms](https://open-meteo.com/en/terms). Preserve attribution and review API terms before commercial refreshes. Neither the European Commission nor ECMWF is responsible for this adaptation.

Retrieved 31 December 2026. [pacific_weather.py](pacific_weather.py) checks timestamps and coordinates and converts 49 points at half-degree spacing into 120 hourly records each, 6 October 00:00 through 10 October 23:00 UTC, 2017. The data stores wind speed and direction at 10 m, sea-level pressure, precipitation, cloud cover, significant wave height, period and direction. Runtime blends neighboring cells and consecutive hours. Converting directions to vectors first prevents interpolation from 359 to 1 degrees going through south. The original offshore samples are unmodified on disk. The U4.2b adjustments above run in memory.

[orra_routes.py](orra_routes.py) defines 13 fictional routes including ferry, roll-on/roll-off, container, tanker, product tanker, bulk, LNG, vehicle, fishing and regional cargo traffic. The dated timetable uses separate departures, intervals, draft and service needs. These are authored examples, not AIS records. The [scheduler](Source/Trident/Pacific.cpp) advances in legs of at most three nautical miles and reduces nominal speed with rising waves and head seas. The capped loss is a gameplay approximation. Each ship receives one voyage ID. The five offshore service locations accept one service at a time in arrival order. Departure holds replace queues at the marker. Waypoint changes still lack explicit turning circles.

Route checks include endpoints and intermediate samples at most half a grid cell apart, with five cells of clearance in each direction, eight metres above the vessel draft and complete weather coverage through service. Survey playback stops at 10 October 00:00 UTC, leaving weather for voyages already in progress. No repeated forcing, detailed approaches or trans-Pacific seam transfer. The U4.3 calendar still needs durable identities, fuel consumption, reservations and save recovery.

## Build and verify

The [manifest](Content/Campaigns/Orra.pack) and four pack files occupy 4,225,015 bytes together. No runtime web call is needed. The Unreal module pins this manifest revision, validates every file before activation and builds the schedule once. The chart samples position from the stored timetable, so display speed and zoom do not determine arrival times.

From Unreal, run the weather and terrain generators followed by the route generator for a new revision. Python needs NumPy, SciPy and Pillow, the existing TridentWorldData relief pack and curl for uncached weather. Pin any new manifest size and digest in Pacific.cpp after reviewing differences. Keep previously released revisions available to future saves.

Build TridentEditor for UE 5.7. Run PacificCheck.ps1, CampaignCheck.ps1 and WatchCheck.ps1. PacificCheck.ps1 -Film -Width 1440 -Height 900 captures 432 frames through the Unreal HUD and encodes a silent 24 second H.264 tour with imageio-ffmpeg. The three eight-second chapters show the South Passage, a Lydon ferry and wind on the next day. Display sampling is fixed for the recording. The 18 fps output does not measure real-time frame rate.

## Development results on 31 December 2026

UE 5.7 development build passed the 1024 by 640 survey check. Verified 214 unique voyages including 16 service waits, route depth, time limits, rejection outside the region including both sides of the date line and high latitudes, absent and partially copied packs, a complete pack in a separate local directory, failed replacement preserving the installed data, atlas layer choice and return to the rehearsal. Pack and schedule preparation took 38.6 ms and 10,000 weather samples took 1.46 ms in that run. These are single-run timings. CampaignCheck and WatchCheck passed including bridge controls, arrival and restart. Captured the survey at 1440 by 900 before the separate atlas and registry checks were added. Checked the video by decoding all 432 frames. Full U3 regression, paired GPU benchmarks, packaged installation on a second machine and real-world traffic calibration remain outstanding.
