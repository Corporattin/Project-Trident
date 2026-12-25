# Operation Blue Current
Command USS Gravely or USCGC Thetis in an original, fictional Caribbean exercise. A watch starts in daylight and ends after dusk. Compare three intelligence leads against observed vessels and the radio record. A mismatch merits investigation. Only the inspection establishes grounds for seizure. Civilian safety and timely assistance count. A rapid search burns fuel. An aircraft can identify contacts, freeing the ship for rescue or inspection. An approaching storm and fading light change observation ranges. A fast clock can cost a rescue window.

## Architecture
Keep distance in nautical miles, velocity in knots and the clock in seconds. Use fixed simulation steps. Keep generated traffic, event deadlines, knowledge and orders inside one serializable world, distinct from UI and camera state. The chart and ocean share that world. Present uncertainty explicitly and avoid revealing hidden case outcomes. Maintain standalone testable scenarios. Use Godot 4.8 standard, with the Blender-generated GLB loaded at runtime. See README for source and launch details.

## Scope
A local patrol sector and stylized ships support the game loop. Jamaican charts use generalized geography for gameplay only. A schematic map remains for training and earlier saves. Fleet exercises run independently today. The [career design](Career.md) describes how their systems will join Blue Current while standalone scenarios stay available. This build prioritizes identification, safety, investigation and assistance.
