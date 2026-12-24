# Blue Current | Departures and civilian traffic

## Play a passage

1. Open the briefing and choose Kingston, North coast or Port Antonio. North coast includes Montego Bay and Ocho Rios.
2. Choose a port button for an offshore departure or click open water on the preview. Hover for a broad depth band. The cyan triangle marks the start, the pink ring the destination. Right-click to change the destination. Port clicks snap to the approach. Invalid water selections keep the previous plan.
3. Compare the cruise time against the six-hour watch. **On station** resets both ends to the sector center. **Begin watch** starts the clock and follows the plotted legs. Right-click the tactical chart to divert or press X to stop. F5 saves and F9 restores paused.

The watch, cases and rescue deadlines run during transit. Changing the destination changes navigation only. A long approach can cost a rescue. The contacts and their missions remain sector-based. The planner borrows the idea of choosing a departure and immediately entering a moving world from [FableFlight](https://github.com/FableFlightTeam/FableFlight).

## Where the chart comes from

[Source manifest](../living/maps/sources.json) and [chart builder](../tools/charts.py) record the Natural Earth extracts. Each sector covers 72 by 48 nautical miles. The planner and navigation share a land mask, coastal exclusion margin and water routing grid. Runtime terrain and seabed relief interpolate coarse bands bounded by 0, 200, 1,000 and 2,000 m. These are game approximations. A port start is an offshore point, with no surveyed harbor channel or berth. This is unsuitable for real navigation.

Next, build versioned coastline and elevation tiles from a redistributable global grid and local harbor surveys where available. Record resolution, vertical datum and missing cells. Keep gaps distinct from zero depth. Generate terrain, contours, shoreline and routing masks from the same tiles. Validate using known land, shallow water, channel and deep samples. Then stream adjacent tiles with a moving local origin. Test crossing a seam while following a contact, saving and returning. Add a free voyage clock separate from timed assignments, a port search and a selectable mission radius.

## What determines traffic today

[Port Authority of Jamaica, Statistical Publication, July 2025, Table 1](https://portauthorityofjamaica.azurewebsites.net/wp-content/uploads/2025/08/Statistical_Publication_July_2025.pdf#page=6) provides calendar 2023 vessel visits. Kingston combines the three facility counts of 1,591, 785 and 218. The four selected ports account for 3,131 of 3,484 reported visits. A visit can involve the same hull more than once.

| Sector | Port visits in 2023 | Target port-linked tracks |
| --- | ---: | ---: |
| Kingston | 2,594 | 14 |
| North coast | Montego Bay 364, Ocho Rios 163 | 7, split 5 and 2 |
| Port Antonio | 10 | 1 |

[Shipping](../living/shipping.gd) assigns up to ceil(14 × sqrt(sector visits / 2594)) existing merchant contacts. The square root preserves quieter approaches on a small chart. The watch still has 45 total contacts, including special cases and aircraft. Port totals inform the share following approach routes only. They cannot establish concurrent density, precise lanes, vessel mix or schedules.

The seed determines water-checked approach lines, direction, initial progress and offshore speed. Merchants slow from 10–17 knots toward 5 knots, pause at either end and reverse. They can steer aside for the player. These speeds, paths and turnaround times are invented. They do not reproduce AIS tracks or implement full collision regulations. Background craft can still cross the player's route.

## Priority 1 | Historical AIS calibration

- Begin with a coverage and rights check for Jamaica. Compare [MarineTraffic historical tracks](https://servicedocs.marinetraffic.com/tag/Vessel-Historical-Track/) and any licensed local port data. Verify use in games, retention, aggregation, attribution and redistribution separately. Never scrape the public map or commit credentials or raw feeds.
- Sample a full seasonal cycle where possible. Preserve observation UTC, receipt UTC, location, speed over ground, course, navigation status, class, size and source. Use temporary vessel keys, deduplicate overlapping reports, flag impossible jumps and split long gaps. Map receiver outages and coastal blind spots. Small fishing and pleasure craft may be underrepresented.
- Count distinct trips and vessel-hours per water cell, avoiding bias from frequent transmitters. Split transit, anchorage, approach and berth using port boundaries, dwell time and speed. Count a call once per visit. Validate port definitions against the published tables before comparing counts.
- Estimate directional corridors, lateral spread, arrivals by local hour, weekday and season, class mix, speed percentiles, dwell and simultaneous contacts. Preserve through traffic separately. Report sample counts and uncertainty. Fall back to wider regional estimates in sparse cells and tag synthetic small craft separately.
- Ship versioned aggregate profiles with fictional identities. Sample correlated class, route, schedule and speed. Replace end reversals with arrivals, departures and handoffs. Hold out entire weeks and compare heatmaps, hourly occupancy, calls, travel time percentiles and close encounters against the current generator. Reject routes crossing land. Publish residuals by sector before tuning difficulty.

## Priority 2 | Optional live AIS

Keep offline seeded play as default. Prototype a bounded read-only traffic overlay in a real-time observation mode. Display source, last observation, latency, coverage and live, delayed or stale state per track. Rate-limit and reconnect with backoff. Stop extrapolating stale positions and let the player hide them. On disconnect show a banner and offer synthetic traffic explicitly. Freeze the overlay on pause, hide it under acceleration and resync on return to real time. Never assign real ships to fictional incidents or enforcement targets. Save only the simulation and permitted preferences. Test duplicate reports, missing coverage, clock skew, quota exhaustion and offline launch.

## Priority 3 | Area notices

Use [UKMTO](https://www.ukmto.org/about-ukmto) as an editorial reference for concise warnings and advisories. For Jamaica evaluate [NAVAREA IV and local Caribbean maritime safety sources](https://www.iho-machc.org/msi.html) for their actual coverage and permissions. Keep security reports distinct from navigational warnings.

1. Start offline with fictional debris, drifting vessels, closures and rescue requests. Store issuer, source link, notice ID, revision, category, severity, issue and effective UTC, expiry or cancellation, point with uncertainty radius or polygon, short text and status. Show SIMULATED on every game notice. Use the watch clock for simulated validity.
2. Match active notices to the selected sector, subscribed port, ship radius or planned route corridor. Recheck on diversion. Mark the chart and log the source, age, distance and affected leg. Provide filters, acknowledge and snooze. At high compression issue one alert per new relevant warning and group routine messages.
3. Update the same record on correction. Retain history, clear cancelled or expired overlays and suppress repeats after loading. Test a route entering a closure, a correction moving it away, duplicate bulletins, expiry while paused and a cancellation after reload.
4. Only after source review, add opt-in real bulletins with a separate inbox and UTC clock. Display the original issuer link, freshness and outage state. Keep real reports informational and outside mission scoring. A silent feed does not indicate an all-clear.
