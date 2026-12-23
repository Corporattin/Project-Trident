# Project Trident | Living Caribbean alpha

Run **Play.cmd** in this folder on Thomas's PC. It opens the Godot 4.8 standard editor executable in game mode. Alternatively import project.godot and press F5 inside the editor. The title screen is animated. Enter opens the briefing, and Enter again takes command. Change seed in the briefing for another traffic pattern. The earlier Island Passage and Southern Watch exercises remain on the main menu. Use F3 from either exercise to return.

## First watch

1. **Find T01.** Click the T01 lead, then press F to follow. Right-clicking the track on the chart does both. Press V for the deck camera. The ship turns and accelerates gradually. Gold marks a lead, a question mark beside a grey track marks an old position, and an aqua ring marks visual range.
2. **Establish identity.** Approach inside the current ID radius or send the Seahawk with L. A visual ID shows a name and flag. Hail with H when the track is live. Clear routine traffic and investigate any discrepancy. A paper mismatch alone does not establish guilt.
3. **Inspect.** B orders a closer approach if necessary. Press B again inside 1.5 nm with a clear approach. The team takes four simulated minutes. Read the inspection line. Seize undeclared crates with no permit. Release a vessel when the replacement seal matches its permit.
4. **Handle distress.** A pink SOS button shows the response deadline. Select it and send the helicopter with L or close with the ship. Press A inside 1.7 nm. Recall the aircraft with R. A launch does not by itself complete a rescue. The clock keeps running while you review the log or reopen the command menu.
5. **Finish.** Resolve all three leads, handle both calls and recover the aircraft. The mission can end early or at 20:00. Stand down ends a partial run. The debrief breaks out points for case outcomes, safety, inspections, fuel, emergencies and judgment. Two review failures, three collisions or exhausted fuel end command. Review the results before replaying the seed.

The watch has a six-hour limit. The default 5× speed allows 72 real minutes for the entire clock. A watch ending after three simulated hours lasts 36 minutes at that speed. Use 15× to 60× for transits. Choose Slow, Pause or Off under On alert. Slow caps time at 5× on important signals.

## Controls

| Input | Action |
|---|---|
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

Save before switching exercises, restoring, starting over or closing the game. The single manual save lives in .blue-current.save in the project directory. Camera orientation and temporary notifications reset on load. No data is uploaded.

## Simulation boundaries

- This is a fictional law enforcement and rescue exercise in a schematic sector south of Jamaica. Routes, identification ranges, time limits, crew procedures, fuel and scores are game abstractions. See [Training](docs/Training.md) for the historical inspiration.
- Forty-five contact slots cover ships and aircraft. The chart withholds undetected traffic. New arrivals reuse outbound slots. All three leads, their legitimate or unpermitted cargo, ship names and weather time are seeded. The scenario template always includes two assistance calls and one false lead.
- Positions and clocks are shared. The deck camera compresses distances and uses simplified hulls and animation. Only nearby identified traffic is rendered. Dusk and squalls change visual conditions. There is no global geographic map or physical ocean model.
- Manual routes avoid charted reefs. The extra crossing-traffic maneuver applies during shadowing. Keep watch on manual routes. U controls one ship's station relative to another, not fleet formations.
- Interdiction has release, seizure and rescue outcomes. Armed encounters remain in the separate Southern Watch exercise.

## Development

See [design](docs/Design.md), [roadmap](ROADMAP.md), [tasks](TASKS.md), [handoff](HANDOFF.md) and [legacy scenarios](docs/Training.md). Run Verify.ps1 with PowerShell and a working graphics device. Set TRIDENT_GODOT to override the default engine path for tests. Automated runs use private test saves and write PNG captures to the parent directory. The project-local trident-dev workflow is under .agents/skills. No downloaded game assets or external services are required.
