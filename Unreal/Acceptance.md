# U3.6 | Regional acceptance report

## Reproduce

Build TridentEditor Win64 Development with Unreal 5.7. From the project root run the following in PowerShell with Python, NumPy, Pillow and imageio-ffmpeg installed.

```powershell
./Unreal/VerifyU3.ps1 -Scale -Exercise
```

The base suite, scale cases and capture were run separately on this build. Use Acceptance.ps1 alone for the trace pair, Acceptance.ps1 -Scale for the benchmark or Capture.ps1 -Exercise for video. The scripts use dedicated files under Unreal/Saved and never target Passage.u1. Allow several minutes. An Unreal failure or a missing completion marker fails the corresponding test.

## State contract

F5 writes a temporary checkpoint and replaces the destination on success. F9 validates before installing the candidate, then pauses. KCP9-36 wraps the previous profile payload with a digest of local inputs, scenario UTC and an ordered list of waiting hulls, release times and the next traffic transition. The payload retains fractional time, revision, seed, steering, wake, maneuvers, observations and inventory on the regional voyage. The schedule and wave history are deterministic functions of the pack, position, simulation time and seed. Rendered meshes and weather cache contents are rebuilt. A changed pack requires its matching files for replay. File fingerprints detect changes and are not signatures.

Catalog IDs 1001 to 1024 replace row positions. Older manifest slots map to the original order. The earlier checkpoint readers remain available. The test strips the new wrapper to check KCP8 compatibility. It does not exercise every historical save.

## Results

- All 720 one-second state fingerprints matched at 1x, 60x and 7200x, and in a 10x run with 137-second batches and chart jumps. A fresh process repeated the comparison. Each row covers time, progress, helm and wake, ordered watch records and maneuvers. This is a scripted 12-minute window. Full voyages use separate arrival checks.
- Checkpoints at 210 s after visual loss, 1641 s immediately before queue entry and 36000 s before the regional storm matched on reload and after 30 more seconds. Tests compared queue identity and next transition alongside simulation state.
- Truncation, a mismatched pack stamp with a recomputed checksum and duplicate report IDs were rejected. A partial temporary file did not replace the good save. This approximates interruption before replacement. It does not prove durability through a power failure.
- A separate project fixture launched without Traffic34.csv and failed as expected. The normal game loaded local Cesium tiles and replay data in fresh processes. Network access was not disabled at the OS level.
- Terrain checked 15 tiles and 22 boundaries, with a maximum seam of 0.0328 m. The deliberate displacement failed as expected. Weather checked 4790 fields at 958 samples with maximum reported error 0.0000000005. Ocean FFT, wake comparisons, traffic cold start, regional, watch and legacy voyage restart tests passed. Watch arrival was 108786 s and regional arrival was 108887 s under different conditions.

## Exercise footage

Saved/Trident-U36.mp4 contains 360 Unreal frames, 1920 by 1080, 12 fps, 30 seconds. The regional segment shows a ten-degree course correction and reduced speed in fog. The forecast changed from 107988 s to 122317 s from departure. Visual reports stopped while the passive receiver kept reporting. The bearing went stale after silence, and feeder 400001 was seen again as visibility improved. The last segment switches to the authored squall fixture and seeks through 72 minutes. Wind declined from 22.00 to 20.21 m/s while significant wave height rose from 5.967 to 6.607 m. The recording uses scripted time compression. It is not a frame-rate benchmark.

## Scale measurements

Windows 11, Ryzen 9 9900X, RTX 3070 Ti. UnrealEditor-Cmd Development game, offscreen D3D12, 1920 by 1080, no VSync or audio. Each process warmed up for 60 frames and sampled 300 frames. Times below are engine game and render thread counters in milliseconds, not GPU timings. RSS is the process working set at the end. Misses count regional weather grid fills after warmup.

| Case | Extra ship actors | Game p95 / p99 | Render p95 / p99 | RSS MiB | Advance ticks/s | Wall ticks/s | Misses |
|---|---:|---:|---:|---:|---:|---:|---:|
| Own ship | 0 | 21.75 / 22.82 | 144.74 / 197.35 | 2748 | 96497 | 20.8 | 0 |
| Local hull stress | 100 | 20.06 / 21.70 | 194.27 / 258.41 | 2854 | 71475 | 6.7 | 0 |
| 10000 scheduled trips | 0 | 25.76 / 26.43 | 142.96 / 166.02 | 2801 | 21680 | 33.4 | 12 |

Local stress uses a grid of procedural coasters with scripted transforms, without full vessel AI. Schedule stress replicates existing routes with distinct voyage and hull IDs and disables civilian meshes. Advance throughput isolates simulation time. Wall throughput includes rendering at one tick per frame. One run per case cannot establish a speedup from scheduling. The large rendering tails warrant repeat profiling before raising the default mesh budget. The exercise demonstrates correctness, not smooth playback with 100 local ships.

## Sources

See [terrain credits and NOAA ETOPO processing](README.md), [NOAA buoy and authored weather](Replay.md), [regional environment](Regional.md), and [World Bank and IMF historical AIS density and fitting limits](Fleet.md). All traffic and sensor encounters are simulated.
