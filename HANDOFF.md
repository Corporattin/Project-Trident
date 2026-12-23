# Living Caribbean | alpha handoff

Open Play.cmd or import project.godot in the standard Godot 4.8 executable. Git baseline 694071d contains the training scenarios. See git log for the successive workflow, simulation, integration and final validation commits. Work is local.

## State and modules

- living/Blue.tscn is the entry scene. living/bridge.gd owns the UI, camera, event dispatch and in-world vessel proxies. living/world.gd advances by two simulated seconds per tick with a fractional wall-time accumulator in the bridge. It stores orders, fuel, track knowledge, case and assistance state, outcomes and the event journal. One binary Variant save with objects disabled is staged under a temporary filename before replacement. No editor import is needed.
- ocean.gd, the two shaders and gravely.glb are shared. The helicopter, traffic meshes and ocean are stylized. Original missions still use patrol.gd and fleet.gd plus watch.gd.
- Keep game rules independent of rendering. Verify.ps1 needs a GPU for the UI and input replays. The agent sandbox can report an unavailable shader cache. Godot rendered successfully on the RTX 3070 Ti. Tests ignore that specific warning and require explicit success markers.
- Seed 62123 is the input replay fixture. Launch tests from the repo root. Force an isolated test slot before touching saves. The random assignment changes traffic, call timing, papers and weather, with three leads and two emergency calls per watch.

## Validation | 2026-12-22

All nine checks passed. The original combat modes, navigation and camera, interdiction state, live menu and ship-only patrol passed. Eight seeded mid-inspection saves matched uninterrupted play after restore. An unattended watch expired with both rescue windows missed. Twelve accelerated patrols each closed three cases and assisted both calls without collisions. The follow guard was added after two seeds sent the ship back into crossing traffic.

The rendered input replay clicked through the brief, followed an approaching contact, changed camera, hailed, boarded, saved/restored during inspection, responded to both SOS calls, recalled the helicopter, ruled on the evidence, retried and stood down. At 16:33 it scored 100 with two seizures and a release. The negative replay returned from both old scenes, checked automatic pause, radio log and orders, released illicit cargo and seized permitted cargo. It ended at 15:06 with relief of command and 40 points. This caught a bug where the failure was delayed while paused. Screenshots reviewed from the parent directory. These were accelerated playbacks, not a real-time endurance test.

## Next

1. M4 geography. Introduce a local projection, versioned source registry and shoreline navigation. Retain this fictional sector as a deterministic test map. Add chart pan, zoom and label decluttering.
2. Replace approximate traffic hulls and relative camera spacing with class-specific models, scale transitions and continuous ocean-space tracks. Profile frame time with crowded camera views.
3. Deepen the case generator, civilian radio replies, delayed verification and rescue objectives. Add optional campaign persistence beyond the current manual save. Keep historical equipment separate from fictional game parameters.
4. M8 will handle formation control across multiple player vessels. Current station commands position one destroyer relative to a tracked vessel.
