# Northlight offshore trial

Choose 6 in The Long Wake. E advances to the next date-line approach, clearance, berth or departure. T advances one hour. X returns to the desk. Each jump checkpoints the single vessel under Saved/Crossing. Reopening replays the seed from UTC midnight on 6 October 2017. The local date uses rounded nautical time zones. It cannot alter bookings or fuel.

| Area and period | Authority | Supported actions |
|---|---|---|
| 30 N 170 E to 30 N 170 W and back, first 2,592,000 seconds | WGS84 geodesic, NOAA ETOPO 2022 60 arcsecond surface relief in metres relative to EGM2008, synthetic forcing PS1 seed 17 | Strategic offshore travel and synthetic service only |
| Local water, harbor approaches, ice operations, other routes and later dates | No chart or historical authority | Closed |
| Orra | Separate regional pack and watch clock | Unchanged |

[NOAA relief](https://www.ncei.noaa.gov/products/etopo-global-relief-model) is a public US government data product. Credit NOAA National Centers for Environmental Information, 2022, DOI 10.25921/fd45-gt74. No endorsement. The derived Seam.csv is 110883 bytes. Rebuild with Python, Pillow, NumPy and GeographicLib using make_crossing.py and the local source directory. Every sample stores the maximum of a 7 by 7 neighborhood. The highest sample was -670 m. Relief provides no hazard clearance. Verify with verify_crossing.py, including an independent ECEF chord sum over the same line samples. This checks integration and units, not independent path selection.

The synthetic model uses periodic wind, current and visibility, a four-hour wave response and integer millimetres and grams. East station holds the ship for two hours before three hours of service. West station provides direct three-hour service. The terminal tops up once on release. This is a fixed occupancy model. No traffic negotiation or shared berth queue is simulated.

Run WatchJourney.ps1 -Scenario (11..17) together. Phase 11 compares each ordered receipt and the final state exactly, including continuous values formatted to nine decimals. It also exercises an interrupted clock at second 7199 and reinstatement. Phases 12 to 17 resume the same checkpoint in separate processes. For a fresh two-leg recording use -Scenario 18 -Record then EncodeWatch.ps1 -Folder <run> -Roles Passage. Keep the recording separate from timing trials.

The strategic strip uses continuous longitude and splits drawing at the date line. Latitude is exaggerated. The ETA projects the current speed without a forecast. Approximate solar elevation uses longitude and day of year, independent of the ship date display.
