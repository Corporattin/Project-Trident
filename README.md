# Project Trident | Coastal Watch alpha

**[Unreal ocean](Unreal/Ocean.md)** · Press V for ship view, Space to run and H to change sea conditions.

**Unreal development.** Start [Kingston to Panama](Play.cmd) on a configured PC. [Setup and controls](Unreal/README.md) · [Technical roadmap](Unreal/ROADMAP.md). The original Godot game below remains available through Play-Godot.cmd.

**World study.** Open [World atlas](world/Atlas.html) locally in Chrome or Edge. Explore Earth's relief, compare Panama and Suez, rotate four civilian ships and replay observed or simulated waves. [Research](docs/World.md) · [Weather](docs/MarineWeather.md) · [Civilian ships](docs/Merchants.md). This is a separate prototype.

[Playable features](docs/ProjectStatus.md) · [Roadmap](ROADMAP.md) · [Career and scenarios](docs/Career.md)

**First command.** From the opening menu press **F10** for Kingston, then **Enter** for a two-mile shakedown aboard USCGC Thetis. Choose **60×** to see the round trip in about 17 seconds of uninterrupted sailing. After the debrief, choose **Blue Current patrol** to investigate three leads and respond to two distress calls. Press **P** to return early. **Esc** from the watch saves to the career desk. Your normal patrol slot is separate. Points carry over.

**Shipyard.** At Kingston press **R** to refit Thetis. Select a station, compare modules, then choose **Install modules**. Try the 40 CP Kite or combine upgraded optics and fuel storage for 35 CP. Reinstall owned equipment free. **Preview Gravely** lets you experiment with a seven-station destroyer layout. Its weapons are for preview only. See the [shipyard guide](docs/Career.md#kingston-shipyard).

**Flight deck and audio.** Selecting a Kite package gives you drones only. Choose **Add helo** to carry both. A drone-only patrol must bring the ship to distress calls. Use **F7** on the home screen to adjust eight saved audio levels, including Music for the original Sundown, Night Watch and Late Light themes. Press **F8** to mute or restore effects. The preference carries over to Southern Watch and Harbor Shield, where the defensive missiles now have launch cues. See [audio sources](docs/Audio.md).

**Ocean update.** Play Blue Current at 1× and press V to watch bow spray build with speed. Press X to see the wash disperse. The [ocean notes](docs/Ocean.md) link to the two engineering plans and performance measurements. All wave data is included.

**Reading ship motion.** Press V for the deck and O for optics. A visible selected ship shows its own speed and whether range is closing, opening or steady. Compare its wake to yours at 1x. [Ocean design and limitations](docs/Ocean.md).

**Sail from port in Blue Current.** In the briefing choose a sector and select a port below the chart, or left-click open water to set your start. Right-click the preview to set your destination. Hover for depth bands. Press Enter to follow the plotted course. **On station** resets the plan. The six-hour clock includes transit. [Navigation and traffic](docs/Navigation.md) explains the offshore starts and simulated traffic. Live AIS and real alerts are planned.

Run **Play-Godot.cmd** in this folder on Thomas's PC. It opens the Godot 4.8 standard editor executable in game mode. Alternatively import project.godot and press F5 inside the editor. The title screen is animated. Enter opens the briefing, and Enter again takes command. In the briefing, choose USS Gravely with a Seahawk or USCGC Thetis with a Dolphin. Pick Kingston approaches, North coast or Port Antonio. Change the seed for another traffic pattern. Press M to open the Caribbean index. The main menu also offers Island Passage, Southern Watch and Harbor Shield. Use F3 from an exercise to return.

## Check out the game

Clone [Project Trident](https://github.com/Corporattin/Project-Trident) with GitHub Desktop. In Godot 4.8 standard, import the cloned project.godot, wait for asset import and press F5. The Windows scripts expect Godot on the desktop or a TRIDENT_GODOT path for verification. To contribute, fetch the latest master, create a branch, test your changes with Verify.ps1 on Windows and open a pull request. Keep saves, captures and generated caches out of commits.

## Kite reconnaissance

In the Blue Current briefing choose Helicopter only, Kite + 1 spare, or on Gravely only, Kite + 2 spares. Choose **Add helo** or **Remove helo** beside the pad to change the manned aircraft. The bay counter represents scout storage. Thetis has two slots and Gravely has three. Each scout and each spare takes one slot. Click bay 03 on Gravely to alternate between a second spare and Kite B. The two-Kite fit includes one shared spare. The pad handles one departure at a time. It does not launch aircraft automatically.

Press **T** and left-click water to patrol a 1.25 nm orbit. Esc cancels placement. **Y** toggles automatic relaunch for that area after a battery swap. Default is one sortie. **N** or the A/B buttons select a scout. The selected scout owns the camera, battery readout and commands. A is green, B amber. **G** cancels pending launch or repeat and orders recovery. Retasking to a track also ends repeat.

Select a surface track and press **Q** to launch or retask. Kite flies to the last fix and circles it. The green hexagon on the chart shows the drone. Select a different case or SOS without changing its mission. With a helicopter, use **L** to send it, **C** to follow it and **R** to recall it. In drone-only mode these three keys control the selected Kite. Kite can identify contacts, but rescue, hailing and boarding still require the appropriate crewed units.

Press **G** to return Kite to the moving ship. It also returns on reserve or loss of the assigned track. A pack provides up to 45 simulated minutes including transit. An automatic patrol gets priority for the last spare. Landing otherwise consumes one available spare for a three-minute swap. With no spares it retains the remaining charge. Recover all aircraft to resupply in port or finish all objectives. The pad is reserved for 12 simulated seconds per movement. Kite launches queue during conflicts. Retry a blocked helicopter launch when clear. The helicopter inspection and pack swaps use the same service crew. G still controls the battery in Harbor Shield.

## First watch

In Blue Current, press **O** to inspect the selected visible vessel through magnified optics. Press **O** again to return to the orbit camera. **F4** toggles an unobstructed deck view. **V** switches back to the chart. Optics do not identify unknown traffic. The seabed is an illustrative estimate from broad geographic depth bands and shore distance. Do not use it for navigation.

Use **D** to isolate open leads, distress calls, the selected contact and current ship and air assignments. **Z** keeps both ends of an approach on screen. Neither shortcut issues movement orders. Pink SOS buttons show remaining simulated minutes and seconds. Clicking a case or SOS on the folded deck opens its full controls.

1. **Find T01.** Click the T01 lead, then press F to follow. Right-clicking the track on the chart does both. Press V for the deck camera. The ship turns and accelerates gradually. Gold marks a lead, a question mark beside a grey track marks an old position, and an aqua ring marks visual range.
2. **Establish identity.** Approach inside the current ID radius or send your helicopter with L. A visual ID shows a name and flag. Hail with H when the track is live. Clear routine traffic and investigate any discrepancy. A paper mismatch alone does not establish guilt.
3. **Inspect.** B orders a closer approach if necessary. Press B again inside 1.5 nm with a clear approach. The team takes four simulated minutes. Read the inspection line. Seize undeclared crates with no permit. Release a vessel when the replacement seal matches its permit.
4. **Handle distress.** A pink SOS button shows the response deadline. Select it and send the helicopter with L or close with the ship. Press A inside 1.7 nm. Recall the aircraft with R. A launch does not by itself complete a rescue. The clock keeps running while you review the log or reopen the command menu.
5. **Finish.** Resolve all three leads, handle both calls and recover the aircraft. The mission can end early or at 20:00. Stand down ends a partial run. The debrief breaks out points for case outcomes, safety, inspections, fuel, emergencies and judgment. Two review failures, three collisions or exhausted fuel end command. Review the results before replaying the seed.

The watch has a six-hour limit. The default 5× speed allows 72 real minutes for the entire clock. A watch ending after three simulated hours lasts 36 minutes at that speed. Use 15× to 60× for transits. Choose Slow, Pause or Off under On alert. Slow caps time at 5× on important signals.

## Coastal command

Each sector covers 72 by 48 nautical miles. Point at the chart for geographic position, bearing, distance and approximate depth. The chart includes four depth bands. The teal edge marks the coast. Route planning goes around headlands. If an order is unsafe, the current route stays in force. A moving purple squall reduces local visibility and radar coverage. Its position matters for the aircraft too.

Press P to approach the nearest anchorage or right-click a particular port. Arrive and recover your helicopter, then press P again for 12 simulated minutes of replenishment. This restores ship and aviation fuel once per watch. Check the SOS deadlines first.

Ctrl + right-click open water sends your aircraft to circle a point independently. It can identify contacts along the way. Retask with L or recall with R. The flight crew needs four simulated minutes for checks after recovery. The remaining minutes in the HUD are shared across flights.

## Controls

| Input | Action |
|---|---|
| M / P | Theater index / nearest anchorage and resupply |
| Z on chart | Keep the selected fix and your ship in view. Press again for the full sector. Manual pan or zoom releases framing. |
| D on chart | Toggle all traffic or priorities. Hidden tracks still move. Return to all traffic when navigating. |
| I on deck | Fold the case desk into a north-up contact plot. Click the plot to open the paired chart. |
| O / F4 | Inspect a visible contact through optics / toggle a clean deck view |
| Chart wheel / drag / Home | Zoom at cursor / pan / recenter and reset zoom |
| Ctrl + right-click water | Helicopter area search on coastal charts |
| Left-click or 1 / 2 / 3 | Select a track or numbered lead |
| Right-click a track / F | Follow a moving surface contact |
| U | Cycle near, astern, port and starboard station while shadowing |
| Right-click water / Shift + right-click | Replace or append a waypoint |
| Up / Down / X | Change ordered speed in two-knot increments or stop |
| V / C | Change view or toggle helicopter follow |
| Drag / wheel in 3D | Orbit or zoom the ship. Reselect a contact to reframe. |
| L / R | Launch or retask the helicopter / recall |
| H / B / A | Hail / board / assist |
| Space / Tab | Pause or resume / cycle time scales |
| Esc / F1 / J | Command / orders / radio log |
| F5 / F9 | Replace one local patrol save / restore paused |

Save before switching exercises, restoring, starting over or closing the game. The single manual save lives in .blue-current.save in the project directory. Camera orientation, display filters and temporary notifications reset on load. No data is uploaded.

## Simulation boundaries

- This is a fictional law enforcement and rescue exercise around Jamaica. Routes, identification ranges, time limits, crew procedures, fuel and scores are game abstractions. See [Training](docs/Training.md) for the historical inspiration.
- Forty-five contact slots cover ships and aircraft. The chart withholds undetected traffic. New arrivals reuse outbound slots. All three leads, their legitimate or unpermitted cargo, ship names and weather time are seeded. The scenario template always includes two assistance calls and one false lead.
- Positions and clocks are shared. The coastal deck camera uses nautical spacing with simplified hulls and animation. Only nearby identified traffic is rendered. Dusk and squalls change visual conditions. The Caribbean overview is an index. The three local waters are separate sectors. The terrain is decorative and the ocean is animated.
- Manual routes avoid the coastline and its safety margin. Old schematic patrol saves still use reef avoidance. The extra crossing-traffic maneuver applies during shadowing. Keep watch on manual routes. U controls one ship's station relative to another, not fleet formations.
- Interdiction has release, seizure and rescue outcomes. Armed encounters are in Southern Watch and Harbor Shield.

## Harbor Shield

Press **F6** at the main menu. Escort Mercy, the gold relief ship, past three coastal raids. Keep both escorts afloat until Mercy reaches the pier and the channel is clear. This fictional harbor uses its own compressed chart. The green semicircle shows the shore battery's coverage. The battery shares targets with the escorts and has seven shots.

1. Choose **L** to change equipment before departure. Use **Space** to start or pause and **Tab** for speed.
2. Select an escort with **1** or **2**, then right-click to move. The escorts stay on station until ordered. **F** toggles the selected ship's defenses. **G** toggles the shore battery. Watch the right panel for Mercy's hull, battery rounds and stops.
3. Press **M** to follow Mercy, drag to orbit and use **V** to return to the chart. **J** opens replay after the result. Click the timeline to inspect the defense at that point.
4. **R** retries with your kits. **H** resets with the other stores setting and default kits. For a harder watch, choose limited stores and move Brilliant closer to the pier before the convoy leaves her protective ring.

## Southern Watch

For layered fleet defence, press F2 at the main menu, H for limited stores and L for loadouts. Choose a package per escort and confirm with Enter. B links destination orders. Right-click to move the group. Space begins the raids. V switches to 3D. After the battle, press J to review it or L to refit. [Exercise guide](docs/Training.md) covers the equipment tradeoffs and replay controls.

## Sources and assets

Made with [Natural Earth](https://www.naturalearthdata.com/about/terms-of-use/). See [inputs and revisions](living/maps/sources.json). Run Python with NumPy on tools/charts.py from the repository root to rebuild the charts from the included geometry. Depth contours are generalized, and moorings and elevations are simulated. These charts are for gameplay only.

- [U.S. Navy account of Gravely's May 2025 patrol](https://www.navy.mil/DesktopModules/ArticleCS/Print.aspx?Article=4201268&ModuleId=685&PortalId=1)
- [U.S. Coast Guard account of Thetis in January 2024](https://www.dvidshub.net/news/464529/us-coast-guard-cutter-thetis-disrupts-illegal-narcotics-trafficking-during-caribbean-deployment)

The [unit catalogue](living/catalogue.json) links historical references. Ship handling, aviation fuel and mission parameters are game tuning. Original simplified assets can be regenerated with Blender in the project root. Run blender -b -P tools/thetis.py, then blender -b -P tools/aircraft.py -- dolphin and repeat the latter with seahawk. The destroyer uses model.py.

## Development

See [design](docs/Design.md), [roadmap](ROADMAP.md), [tasks](TASKS.md), [handoff](HANDOFF.md) and [legacy scenarios](docs/Training.md). Run Verify.ps1 with PowerShell and a working graphics device. See the [verification matrix](docs/Verification.md) for coverage, logs and manual checks. Set TRIDENT_GODOT to override the default engine path for tests. Automated runs use private test saves and write PNG captures to the parent directory. The project-local trident-dev workflow is under .agents/skills. No downloaded game assets or external services are required.


## Kite camera

Choose a Kite loadout in Blue Current, select a surface track, then press **Q** to launch and **K** to follow the scout. The camera follows the flight direction until the assigned ship is in sight. It then turns toward the ship and widens the view as Kite closes. Drag to orbit and scroll to zoom, even when paused. **F4** hides the interface, **K** returns to your ship and **V** opens the chart. Press **K** again from ship view to restore the default framing. See [airframe sources and scale](docs/Kite.md).

## Lighting review

In Blue Current select an identified moving ship, choose Close to 0.9 nm and press V from the chart. Watch at 1x or 5x. The DDG turns onto a parallel course as it nears station. O holds magnification so you can see the other ship grow in the view. Scroll to adjust the lens. Drag in deck view for free orbit and toggle V twice to reset framing.

For a second display, put the following in a local override.cfg beside project.godot. The game centers on the first non-primary screen when available. Explicit --screen and --position options take precedence. The override stays out of Git.

```ini
[trident]
secondary_display=true
```

In Blue Current press V for the ship camera and F4 for a clean view. Drag up to lower the camera toward the horizon, then scroll to inspect the deck and shadow line. F4 restores the interface. The lighting replay in Verify.ps1 captures the menu, ship, close view and horizon in the parent folder as blue-lit-*.png. Review the cutter and stormdeck captures alongside them.

## Split tactical chart

In a geographic Blue Current patrol, click Split map in the Case Desk or press **-**. Drag the striped lower-right corner between 42% and 100%. Drag or scroll inside to pan or zoom the chart. Right-click open water to plot a course. Drag or scroll over the exposed sea to orbit or zoom the ship. Press **-** again for the full chart, or **V** for deck view. Full chart tools remain on Z, D, Home and M while reduced. Map size lasts for the current session.

See [Gravely model references](docs/Gravely.md) for dimensions, source notes and rebuild instructions.

## Ship finishes and wake

See [Gravely](docs/Gravely.md) and [Thetis](docs/Thetis.md) for photographs and export notes. In Blue Current, set a course and give the ship time to accelerate. Change heading, press V and drag toward the stern to see the old course in the foam. F4 toggles the HUD. Press X to stop. Existing wash fades over roughly 94 simulated seconds. Pausing freezes the wake. Starting or restoring a patrol clears its visual history.

## Fleet visuals and soundtrack

Choose F2 or F6 and press V for 3D. Space starts the exercise. Press J after the result to review missile trails, interceptions and damage. At home, press F7 to play any of the [three original tracks](docs/Audio.md#soundtrack).

## Damage control

In F2 and F6, press D to inspect the selected vessel and P to prioritize fire, flooding or repairs. [Damage model and sources](docs/Damage.md).
