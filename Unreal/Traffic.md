# U3.4 | Civilian shipping in the western Caribbean

Run Play.cmd. The regional chart opens paused with traffic enabled. Press P to hide the weather arrows. Press N to hide or restore the civilian chart layer. Ships continue moving while the chart layer is hidden. I cycles through ships around the chart center and U centers the chart on the selected voyage. Use 1 for Kingston, 2 for Colon and 3 for the basin. V switches to the player vessel. Space starts the clock. Tab cycles time acceleration.

Mint chevrons indicate moving modelled vessels, violet chevrons indicate moving chart-only classes, amber squares indicate waiting vessels and white highlights a selection. The two IDs distinguish a hull from a specific trip. The panel shows regional totals and the selected vessel's next scheduled event. The chart is a development view of the simulated population. It is not an AIS receiver or a U3.5 sensor report. Weather preview Y changes the weather overlay only. Civil traffic stays on the live simulation clock.

**Current version** | See [U3.4b](Fleet.md) for the revised fleet, historical route fitting, lights and encounter controller. The U3.4 counts, proxies, 330 m exclusion, fixture IDs and save version below describe the earlier implementation.

## Population and sources

The version 34 schedule uses seed 78192 and separate operation streams. It contains 30 days of starts plus four days of prior departures so the sea is already populated. Counts below include this warm-up. The scenario clock uses the project's existing epoch. It does not reconstruct that date.

| Operation | Trips | Basis |
|---|---:|---|
| Atlantic canal approaches | 1,249 | The [ACP FY2025 report, graph 6](https://pancanal.com/wp-content/uploads/2026/02/Informe-2025Eng.pdf#page=48) supplies a prior of 13,404 transit events per year across both directions. One simulated Atlantic leg per event. |
| Kingston port calls | 242 | Scale from 2,594 facility visits in the [Jamaica 2023 counts](../docs/Navigation.md). The feeder emphasis is informed by the [CARIFEED rotation](https://www.cma-cgm.com/ebusiness/schedules/line-services/flyer/CARIFEED?route=1). |
| East and west through routes | 340 | Ten departures per day on separate directional lanes, independent of port calls. |
| Kingston service tasks | 81 | Four reusable tug identities. One local task for every third port call, scheduled against the parent arrival. |
| Opening encounter | 1 | A fictional product tanker already approaching Kingston. |

The monthly lock-group totals of 2,204 and 827 in [traffic.json](../world/traffic.json) are audited separately. They do not weight the annual sample. Transit eligibility, loaded freshwater draft and lock assignment remain unknown. All routes end offshore. Nothing crosses the isthmus.

The Panama sample contains 258 container, 233 aggregate tanker, 198 dry bulk, 195 LPG, 161 other, 89 vehicle or RoRo, 45 general cargo, 45 refrigerated, 14 passenger and 11 LNG trips. Only an authored one-fifth subset of the aggregate tanker category is assigned a product model. Kingston calls comprise 95 feeder, 73 container, 30 product tanker, 26 general cargo and 18 bulk trips. [Original Trident hull studies](../docs/Merchants.md) supply four meshes. Feeders use a 62 percent container proxy. LPG, LNG, unknown tanker subclasses and other unsupported types retain their own labels and chart symbols.

Shares, direction splits, offshore coordinates, speeds, task patterns and waits are authored. They have no live AIS or port timetable input. The Colon approaches divide among Yucatan, Windward, eastern Caribbean and Jamaica gates. Panama waits use a triangular 0.75 to 12 hour distribution with a three-hour mode. Kingston service spans five to sixteen hours. Calls, transits and local assists are different events. The scenario does not infer simultaneous occupancy from annual counts.

## Movement and persistence

[traffic.py](traffic.py) validates the authored routes at approximately 185 m spacing against the existing coarse water mask and converts the four original GLBs. Run python Unreal/traffic.py from the project root with NumPy installed to regenerate the five content files. Each row encodes voyage, hull, family, route, planned start in elapsed seconds, open-water knots, holding waypoint, wait seconds, parent and lon/lat pairs.

[Traffic.cpp](Source/Trident/Traffic.cpp) computes leg times from projected current, headwind, significant wave height and local approach speed limits. It samples the baseline regional front at preparation time in legs no longer than 35 km. Time before the epoch uses initial weather. Player weather experiments do not reschedule other ships. An hourly index checks closest approach continuously on each pair of overlapping linear segments. A conflicting sailing is delayed ten minutes at a time, with the prepared leg durations retained. Failure to find a slot within one day stops loading. In this fixture 716 starts moved and scheduled waiting totaled 5,778.85 vessel-hours. This is offline civilian separation, not interactive collision avoidance. It does not prevent a player from steering into traffic.

Positions and state are functions of the saved elapsed time and fixed schedule. KCP6-34 regional saves identify this schedule version. Earlier saves reconstruct the population from elapsed time. Schedule edits require a version bump. Release and exit boundaries are exclusive of the preceding state. [CivilView.cpp](Source/Trident/CivilView.cpp) uses an active spatial grid and a 12-model budget. Meshes enter within 12 km and unload beyond 16 km or on return to the chart. A 330 m exclusion avoids overlapping the player's hull, so very close encounters can disappear visually. The logical track persists. Merchant heave, wake and turns are approximate. Tugs are scheduled assists without towline physics.

## Unreal checks

Run Unreal/TrafficCheck.ps1 followed by python Unreal/test_traffic.py to verify the passing tanker disappears and returns in the rendered scene. Three standalone Unreal sessions test a waiting ship, checkpoint reload, a zero mesh budget, reacquisition, camera unload and a second checkpoint reload. The isolated Civil.u1 slot advances from 60 to 120 seconds. Hull 5100068, voyage 100068 remains queued until elapsed second 16788.489. Each run reaches the destination at second 108887. The hourly audit checks for duplicate active hull IDs over 720 hours. The 48-arrival dwell fixtures settle at two versus six waiting ships with 95 and 273 occupied hours in the window. The closest-approach test covers crossing paths and touching time intervals.

Run Unreal/TrafficCheck.ps1 -Clip for 720 offscreen frames in Saved. Use python Unreal/test_traffic.py --clip to check for frozen frames. At 24 fps the four shots last 7.5 seconds each. The chart time lapses cover twelve hours, two hours and ninety minutes. The product tanker uses a scripted camera and the daylight weather preset at normal speed. Each scene resets the clock for comparison.

Regression commands are RegionalCheck.ps1, python Unreal/test_regional.py, TripCheck.ps1, python Unreal/test_ocean.py, WeatherCheck.ps1 and Check.ps1. Run the PowerShell scripts from the Unreal folder or qualify their paths.
