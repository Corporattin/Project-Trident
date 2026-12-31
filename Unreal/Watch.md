# U3.5 | Standing watch

The Unreal regional voyage opens paused. A report is one source's observation. Seeing a ship and hearing a signal on a similar bearing gives two reports. The player decides whether they belong together. Report numbers stay local to the exercise.

## Try it

1. Press **C** for clear crosswind conditions. Select a visual label or list row. The bracket shows estimated range and bearing uncertainty. **I** cycles reports. Page Up and Page Down browse.
2. Press **F** for fog and **Space** to run. The old visual estimates remain as history while the amber bearing can refresh. Its origin is the receiving ship's position at observation time. The sector extends across the chart because range is unknown. **Tab** changes time compression.
3. Open **F2** to review event history and selected bearing samples. Try **R** receiver, **O** lookout, **Z** cooperative AIS, or the antenna and noise buttons. Return with **F1**. **M** restores the moving regional front. Weather presets shift the weather sample clock independently of voyage time.
4. **U** recenters. Right-click open chart water to order a heading. **T** switches steering mode. **V** changes camera. **F4** shows instruments, deck weather and illustrative clutter. Radar does not scan. **F5** saves and **F9** resumes paused. **F10** exposes developer traffic truth for QA.
5. **F3** opens the uncrewed catalog. Select a family and design, rotate the preview or step through all cards with Page Up and Page Down.

## Simulation limits

The simulation samples logical traffic every 15 voyage seconds. Geometry uses a spherical horizon and a regional water mask independent of streamed graphics. Unknown or obstructed paths suppress observations. The mask cannot resolve individual buildings or small islands. Optical depth sums segment length times the average endpoint extinction (3.912 divided by visibility in metres), at spacing up to 650 m. Visibility already accounts for rain. Daylight, local spray and apparent ship size affect contrast. Classification requires a stronger sighting than detection.

Passive reports use fictional civilian transmissions, receiver compatibility, antenna state, interference and motion. The scripted feeder transmits for two minutes in every eight. No detailed propagation, emitter identification or automatic fusion is simulated. Optional cooperative declarations refresh once a minute. Quality is a gameplay score. Errors grow with time, reports become stale after 75 seconds and expire after five minutes. History retains 48 entries. Regional KCP8-35 checkpoints include reports and controls.

Content/Drones.csv contains eight designs per domain. Each row specifies family, name, shape, job, handling, power, payload, length and span in metres, endurance in hours, cruise knots and storage slots. Eleven procedural forms share components. Cards are fictional design studies. Vehicle dynamics, deployment and recovery remain future work.

## Verification

After building TridentEditor run Unreal/WatchCheck.ps1. It runs an offscreen Unreal game and a fresh restart process using an isolated test checkpoint. Inspect Saved/Watch0.png through Watch9.png. Coverage includes weather, equipment failures, intermittent signals, an intervening rain band, missing and blocked paths, camera and mesh independence, uncertainty growth, expiry, catalog selection and arrival after restart. The test exercises the HUD hit targets directly. Desktop mouse capture and right-click steering still need a manual play pass.
