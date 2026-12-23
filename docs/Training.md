# Island Passage
F1 at the main menu starts a fictional Caribbean tutorial. Select a contact with 1 to 3 and follow the highlighted action. F2 opens Southern Watch and Esc there returns. The schematic chart and scripted traffic are illustrative. The original Blender blockout approximates the class. Generate gravely.glb from the project directory with blender -b -P model.py. Test with godot --headless --script patrol_test.gd.
Historical inspiration https://www.navy.mil/DesktopModules/ArticleCS/Print.aspx?Article=4201268&ModuleId=685&PortalId=1

# Southern Watch
Select Southern Watch at the main menu. Space starts the exercise. Select an escort with 1 or 2, right-click to set its destination and use F to toggle automatic defence. H switches between standard and limited stores and resets equipment. R retries the current store setting with the same equipment. The goal is to finish three raids with both ships afloat. Bars show remaining damage capacity.

The 1982 pairing and weapon names are historical. This is an invented exercise. All geometry, timing, hit chances, stores and damage are game abstractions. The standard scenario models the two main missile systems. Optional packages add a fictional inner defence layer.
Reference https://www.fast-air.co.uk/falklands-25/

Run Godot with --headless --path . --script test.gd to verify all four firing modes. Keep fleet.gd independent of watch.gd. Next work includes documented ship data, historical magazine validation, 3D models and a C# port when the .NET editor and SDK are available.


## Build 0.3
Enter opens the tactical chart. V switches chart and ocean. C follows the aircraft. Drag to orbit, wheel to zoom the ship. Esc opens the overlay without suspending patrol. Space pauses simulation and ocean. F2 switches scenarios and discards current progress. N restarts. The chase view illustrates flight state at compressed scale. It does not represent chart distances.
Run Godot --script ui_test.gd with a GPU to test menu continuity and pause. Writes four PNG previews to the parent directory.

## Build 0.4
Island Passage chart: right-click sets course, Shift + right-click appends, X clears manual movement, up/down select speed. Automatic intercept takes control through recovery. Routes use straight segments and reject land crossings.
Southern Watch: V switches to the live 3D escort view. 1 and 2 select the camera target. Drag to orbit and scroll to zoom. Give movement orders on the chart. Models and track markers are placeholders. Run nav_test.gd with a GPU to check switching and navigation.

## Build 0.5
Right-click a track on the chart and use V to follow. Surface identification occurs within a fictional 7.5 nm with unobstructed sight. Civilian contacts clear automatically. Hail the flagged boat, board and seize cargo. Recall the helicopter only if deployed. No lethal response is modeled.
Verify.ps1 runs the regression suite and input replay using Godot 4.8. The play test clicks the menu, orders approaches to two contacts, switches cameras, hails and boards. Screenshots go to the parent folder.

## Coastal Watch release

Open Southern Watch with F2 from the title screen. Press H before choosing equipment to try the limited-stores exercise. Use L before starting or after a result. Click one package per row or cycle with 1 and 2. Press Enter to confirm. Space begins the action and Tab changes speed. Once the clock advances the packages are locked.

| Package | In-game tradeoff |
|---|---|
| Standard | Original capacity and reload |
| Magazine | Three extra missiles with a slower reload |
| Point gun | Four bursts for two missile slots. Can cover a nearby escort. |
| Decoys | Three last-chance attempts for one missile slot. Only protects the equipped ship. |

B links destination orders. Right-click a destination for either ship and both destinations shift together, keeping the ordered spacing within the chart. B again allows independent movement. F holds or releases automatic fire including the auxiliary system. Aqua and violet circles mark primary coverage and amber marks the auxiliary layer. Damage costs up to three health segments per ship.

After combat J opens the recording. Click the timeline to seek. Left and right arrows step one second, Space pauses and V switches chart and ship views. J returns to the result. The last recording lives in memory until a restart, refit or scene change. R keeps the equipment and resets navigation. H resets both. F3 returns to the main menu.

A useful first comparison is limited stores at starting stations, then the same exercise with the point gun on Glasgow and decoys on Brilliant. This is a fictional exercise. These choices are unrelated to actual ship fit or weapon performance.
