# Fleet rendering and bridge accessibility

## First voyage

The regional voyage starts paused. Open **F6 Guide** from the top bar. Close with **F6** or **Close guide**. The ship stays paused until **Space** or **Resume**. Use **V** to switch views and **U** to return to own ship. **I** cycles filtered reports and brings the chosen row into view. The chart shows observations even when their 3D vessel is outside the camera.

- **D** in the guide cycles Performance, Balanced and Maximum. The default is Balanced.
- **F7** or the guide button toggles higher contrast and a larger minimum label size in the watch interface. Source codes, numeric bearings and freshness text provide cues alongside color.
- **F8** or the guide button holds the ship camera's viewing direction during course changes. Manual orbit still works. Waves, vessel response and instrument readings continue.
- Display choices are local to Saved/BridgeDisplay.ini, independent of F5 and F9. Automated voyages bypass this file.

## Drawing traffic

The logical schedule and sensors run before graphics selection. The ship view rejects out-of-view hulls with an allowance for ship length and swell. It drops vessels below two projected pixels and beyond the visibility margin. Among remaining eligible sightings, selected visual reports have priority, followed by apparent size with a retention bonus. A single electronic bearing cannot reveal a ship. The chart and uncrewed browser release the 3D traffic instances.

| Preset | Close hulls | Total hulls | Projected length multiplier |
|---|---:|---:|---:|
| Performance | 4 | 48 | 0.72 |
| Balanced | 8 | 96 | 1.00 |
| Maximum | 12 | 144 | 1.40 |

These are caps at the normal mesh budget of 12. A close model enters above 170 adjusted pixels and stays until 140. The middle tier enters above 57 and stays until 47. These overlapping thresholds prevent repeated switching near a boundary. Close hulls beyond their budget use the middle mesh. All three tiers share the wave samples and orientation calculation.

FleetRenderer.cpp builds reusable static meshes from the original hull files on first use. Vertex clustering simplifies geometry on grids of 1/180 and 1/76 of hull length. The hull, paint sections and superstructure share one vertex-colored material per instanced group. Atmospheric loss and haze still respond to weather. Port, starboard and white lamps use separate instances with the same night and arc gates as the close geometry. Fine rails and deck fittings can disappear at distance. Switching is discrete and the first sighting of a class can incur a mesh build. The original close models remain intact. The fleet material asset is checked in. Its source is fleet_material.py for the Unreal PythonScript commandlet.

## Paired 1080p measurements

Run `./Unreal/FleetPerformance.ps1` after building TridentEditor. This alternates the order of original and grouped runs in three pairs. The script writes FleetTimes.csv and matching images under Saved. The script uses the U3.6 100-coaster fixture at 1920 by 1080 in Unreal 5.7 Development with offscreen D3D12 and VSync disabled. Each process warms up for 60 frames and measures 300. All 100 actors keep moving. The grouped case forces all their hulls into the reduced-detail path even if outside the normal cap. This isolates shared geometry and material cost. It does not measure an entire game session.

| Median of three runs | Original | Grouped |
|---|---:|---:|
| Game thread p95 / p99 ms | 18.556 / 20.841 | 17.200 / 19.226 |
| Render thread p95 / p99 ms | 5.129 / 5.432 | 2.961 / 3.248 |
| Working set MiB | 2639.6 | 2628.5 |
| Wall ticks per second | 59.8 | 63.4 |

The 42.3% reduction in render-thread p95 translated into 6.0% more wall ticks per second. Thread counters do not measure GPU time. The previous single-run 6.7 ticks/s result in Acceptance.md was not reproducible in this session. Compare paired runs on the same machine. In the fixed screenshot the grouped hulls used 458 triangles each instead of 1220. Lit pixel area in the comparison region was 95.2% of the original, with a mean absolute difference of 11.35 on the 0 to 255 channel scale over the original lit pixels. The image check detects gross changes in brightness or coverage, not every lost detail.

## Continuing verification

Use VerifyU3.ps1 -Scale -Exercise for voyage and release checks. WatchCheck tests close, middle, distant and rear-facing camera cases, all 22 simplified hull variants, observation independence, guide pause, display selection and close hit targets. Inspect Saved/Watch10.png and Watch11.png for guide and contrast layout. Repeat at 1280 by 800 and 1920 by 1080 for future changes. Review keyboard and pointer controls, text equivalents for color, camera comfort and the return path to the voyage. Offscreen input simulation does not exercise desktop pointer capture, screen readers or controller navigation.
