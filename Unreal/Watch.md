# U3.5b | Standing watch

## First departure

Open **F6** for the bridge guide. Choose a fleet detail preset with **D** while the guide is open. **F7** toggles high contrast and **F8** steadies the camera during turns. Close with F6, then press Space when ready. See [display options](Rendering.md).

## Managing a watch

On F1 and F2 use **Left / Right** to move the shared panel. **Size** cycles compact, quality and classification columns. On F1 click **All** to cycle visual, electronic and cooperative reports. Click **Sort** to cycle ID, true bearing, newest and quality. Filtering only changes the presentation. Scanning and expiry keep running in simulation time.

The grid follows chart zoom. Squares mark route terminals when visible away from own ship. White indicates heading. The short green line ends at the six-minute projection using the current ground velocity. It assumes no turn or current change. This is a simulation chart without surveyed soundings or hazard clearance.

Select a report to see up to 16 observations. The small graph below the sample count shows relative bearing changes within ten degrees either side of the latest bearing, with equal spacing per sample. Chart trails join estimated positions no more than a minute apart. Bearing-only observations never gain a geographic track. A jagged trail can reflect measurement error. The underlying simulated ship can be moving smoothly.

Visual classification starts with the visible profile and apparent size. Strong repeated observations can resolve a vessel class. Poor detail reduces that evidence, and a long gap weakens recognition on reacquisition. The aspect label is a simplified interpretation of bow, quarter, beam or stern. Classification does not identify a specific named ship. There is no cross-source track fusion.

## F3 manifest

Select one of the 24 design cards. **+ / -** move units between the planning reserve and the manifest. There are four of each design available, with 12 aircraft slots and 18 shared surface and underwater slots. **Fit** cycles standard, service pack or recovery kit for all embarked examples of that design. Each optional kit costs one extra slot per vehicle. If the change exceeds capacity the previous configuration stays intact. The bottom status line explains the rejection.

These are fictional planning limits. Changing the manifest does not simulate loading at sea. Fits change the stowage budget only. There is no repair or recovery simulation yet. The regional checkpoint saves quantities, kits and observation trails. The first column contains permanent catalog IDs 1001 through 1024. Preserve those IDs across edits. Reordering rows alone does not invalidate the checkpoint. Older U3.5 saves start with an empty manifest and no history.

The procedural turntable uses shared, dimensioned parts. Surface vessels use hull cross sections with continuous deck edges. Selected variants include flotation canisters, a debris basket or a manipulator. These are design previews with approximate proportions and painter-sorted faces, so thin geometry can overlap during rotation.

## Quick exercise

The Unreal regional voyage opens paused. A report is one source's observation. Seeing a ship and hearing a signal on a similar bearing gives two reports. The player decides whether they belong together. Report numbers stay local to the exercise.


1. Press **C** for clear crosswind conditions. Select a visual label or list row. The bracket shows estimated range and bearing uncertainty. **I** cycles reports. Page Up and Page Down browse.
2. Press **F** for fog and **Space** to run. The old visual estimates remain as history while the amber bearing can refresh. Its origin is the receiving ship's position at observation time. The sector extends across the chart because range is unknown. **Tab** changes time compression.
3. Open **F2** to review event history and selected bearing samples. Try **R** receiver, **O** lookout, **Z** cooperative AIS, or the antenna and noise buttons. Return with **F1**. **M** restores the moving regional front. Weather presets shift the weather sample clock independently of voyage time.
4. **U** recenters. Right-click open chart water to order a heading. **T** switches steering mode. **V** changes camera. **F4** shows instruments, deck weather and illustrative clutter. Radar does not scan. **F5** saves and **F9** resumes paused. **F10** exposes developer traffic truth for QA.
5. **F3** opens the uncrewed catalog. Select a family and design, rotate the preview or step through all cards with Page Up and Page Down.

## Simulation limits

The simulation samples logical traffic every 15 voyage seconds. Geometry uses a spherical horizon and a regional water mask independent of streamed graphics. Unknown or obstructed paths suppress observations. The mask cannot resolve individual buildings or small islands. Optical depth sums segment length times the average endpoint extinction (3.912 divided by visibility in metres), at spacing up to 650 m. Visibility already accounts for rain. Daylight, local spray and apparent ship size affect contrast. Classification requires a stronger sighting than detection.

Passive reports use fictional civilian transmissions, receiver compatibility, antenna state, interference and motion. The scripted feeder transmits for two minutes in every eight. No detailed propagation, emitter identification or automatic fusion is simulated. Optional cooperative declarations refresh once a minute. Quality is a gameplay score. Errors grow with time, reports become stale after 75 seconds and expire after five minutes. History retains 48 entries. Regional KCP9-36 checkpoints include reports and controls. The loader also reads KCP8-35.

Content/Drones.csv contains eight designs per domain. Each row specifies ID, family, name, shape, job, handling, power, payload, length and span in metres, endurance in hours, cruise knots and storage slots. Eleven procedural forms share components. Cards are fictional design studies. Vehicle dynamics, deployment and recovery remain future work.

## Verification

After building TridentEditor run Unreal/WatchCheck.ps1. It runs an offscreen Unreal game and a fresh restart process using an isolated test checkpoint. Inspect Saved/Watch0.png through Watch9.png. Coverage includes weather, equipment failures, intermittent signals, an intervening rain band, missing and blocked paths, camera and mesh independence, uncertainty growth, expiry, catalog selection and arrival after restart. The test exercises the HUD hit targets directly. The U3.5b checks also exercise sorting and docking, repeated recognition, both slot limits, rejected loadout edits and restoration of the manifest and trail in another process. Desktop mouse capture and right-click steering still need a manual play pass.

Run `Unreal/WatchCheck.ps1 -Film` with Python and imageio-ffmpeg to capture 600 offscreen Unreal frames in Saved and encode Trident-U35b.mp4. The demonstration uses scripted controls and a fixed 15 fps capture timeline. It does not measure interactive frame rate.
