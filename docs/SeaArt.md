# Art direction | A readable Caribbean fleet

## Visual target

Show mass, speed and sea state at a glance. Let a modest ship silhouette cross a luminous swell, fall into soft shadow and leave an identifiable curved trail. The crest, wake and moving hull should be the first three things visible in a small screenshot. Keep the eighties color in instrument graphics, sunset lighting and sparse accents. Use a restrained daylight palette so the contact colors remain meaningful.

The current pass adds wave variation, crest and trough separation, softer distant facets, atmospheric falloff, a low cloud bank, ship trails and spray. No ship mesh was changed. The following material and silhouette work is proposed.

## Spend detail by screen size

| Visible hull length | Prioritize | Remove or fade first |
| --- | --- | --- |
| Under 30 px | Distinct silhouette, heading, short wake and atmospheric contrast | Railings, seams, tiny windows, individual droplets |
| 30–120 px | Bow rake, deck break, bridge placement, mast grouping and paint blocks | High-frequency wear, individual antennas and deck clutter |
| 120–350 px | Waterline band, deck shadow, glass strip, hangar opening, broad hull facets | Small repeated fittings unless they break the silhouette |
| Above 350 px | Beveled silhouette edges, restrained seams, decals, recessed glass and deck markings | Invisible interiors and duplicated hardware |

These are starting thresholds for a visual comparison. Measure projected size after zoom so optics do not show stripped-down distant ships. Use hysteresis and crossfades. A 96 m ship and an 18 m boat at the same range should use different detail levels.

### One art pass across the fleet

1. Capture Gravely, Thetis, a cargo ship and a small fishing vessel from bow, side and quarter views at three screen sizes. Black out materials first. If two profiles are hard to distinguish, change the main proportions and negative spaces before adding pieces.
2. Author a small common palette for hull paint, deck, waterline, inset glass, rubber and painted metal. Use the existing [marine material](../marine_finish.gdshader) as a starting point. Give civilian models consistent lit and shaded faces. Group containers by muted warm or cool hues, with one accent for visual rhythm.
3. Bake broad contact darkening under deck overhangs into vertex colors. Use a reusable trim texture for rail shadows and window rows. Give key edges a narrow bevel to catch the sun. Limit streaks to drains, anchor pockets and the waterline. Fade fine markings when they approach a pixel in width.
4. Put the brightest daylight values on breaking water, sun-facing edges and water glints. Let deep troughs lean blue and shallow water lean green. Retain matte deck values so ships are readable against the sea. Do not use tactical neon to identify unobserved contacts in the 3D world.
5. Match the low cloud bank to the sea haze at noon, sunset and squall onset. Inspect the thin broken line still visible near the horizon in some views. Isolate terrain, sea perimeter and transparent viewport compositing in separate captures. Avoid hiding a real distant coastline with extra fog.
6. For reflections, prototype a vertically softened hull-color footprint close to the hull. Compare against a low-resolution reflected camera with only nearby visible hulls. Reject solutions that double the scene cost or expose hidden vessels. Test both sides of the ship with the sun ahead and abeam.
7. Use the same paused seeds and camera framing for each review. Compare thumbnails, grayscale and full resolution. Ask testers to identify class, movement and sea state without labels. A successful pass improves those answers with a stable frame budget.

## Measurements on this machine

Godot 4.8, OpenGL Compatibility, RTX 3070 Ti, 1280 × 800 internal 3D viewport. Run from the project root with `Godot_v4.8-stable_win64.exe --script living/sea_bench.gd --fixed-fps 60 --disable-vsync --quit-after 1150`. Use the full engine path if needed. The separate benchmark stages visible surface contacts, moves the presentation clock and keeps tactical simulation paused. It writes local captures outside the repo.

| Contact slots | Previous median / p95 ms | Current median / p95 ms | Median change |
| --- | ---: | ---: | ---: |
| 0 | 0.95 / 3.15 | 1.00 / 1.21 | +0.05 |
| 1 | 0.95 / 1.16 | 1.04 / 1.19 | +0.09 |
| 6 | 1.31 / 1.48 | 1.48 / 1.59 | +0.17 |

Baseline is 6ca0105 with the benchmark script added. After 32 warmup frames each case measures 60 batches of five render callbacks with a synchronized viewport readback per batch. Values are batch durations divided by five. They include readback, driver scheduling and script overhead. These are neither isolated GPU timings nor single-frame tail latency. The zero-contact baseline has a noisy tail. Do not infer a speedup from it. The shader cache directory was unavailable in the isolated test environment.

**Proposed gate.** Keep the six-slot median increase below 0.5 ms here and profile normal gameplay separately against 16.7 ms total for 60 fps. Repeat three times with a randomized case order, including a full watch, 60×, squalls, drone optics, both hulls and a lower-end GPU. Capture per-frame p95 and p99 and peak texture memory. Test at 1080p and 1440p only after confirming the internal viewport really changed. Lower contact trail count, secondary spray and distant foam before reducing wave alignment or tactical readability.

## Crossing and wind pass

The same benchmark on the RTX 3070 Ti at 1280 x 800 gave these batch timings in milliseconds. The previous comparison above remains the baseline for this pass.

| Visible slots | Median | p95 | Median change |
| --- | ---: | ---: | ---: |
| 0 | 1.07 | 1.27 | +0.07 |
| 1 | 1.13 | 1.28 | +0.09 |
| 6 | 1.62 | 1.78 | +0.14 |

The CPU wind solve took 347 to 358 microseconds at the median across cases, four solves per second. A patrol test ran concurrently, so repeat in isolation before making an optimization decision. The zero-contact p95 varied considerably across runs.

Container ships, tankers, fishing boats, yachts and freighters now share a raked waterline, painted strakes and wet lower plating. Deck silhouettes use cranes, rigging or a raised walkway where appropriate. The water reflects an approximate envelope. Inspect near and far ship edges in optics before expanding the material set. Next test motion recognition without the HUD and check graphics costs under real steering and weather changes.
