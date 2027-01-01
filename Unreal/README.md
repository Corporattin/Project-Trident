# Trident | Kingston to Panama

**[Saved command](Ledger.md)** | X then J opens the current role. Use Tab before J to switch roles. Rehearsals stay disposable.

**[Orra offshore survey](Pacific.md)** | X then M on the bridge. Enter switches between chart and sea level. Space runs the chart, Tab selects a voyage, W shows wind and the arrow keys control time and zoom.

**[U4 design plan](U4.md)** | Career and Theatre Command, scenario creation and world coverage. Press X to [rehearse The Long Wake and inspect atlas drafts](Command.md).

**[Bridge guide and rendering](Rendering.md)** | Open F6 to pause and learn the controls. F7 toggles high contrast. F8 keeps the camera facing a steady direction when the ship turns. Start with Balanced.

**[U3.6 acceptance and benchmarks](Acceptance.md)** | Run VerifyU3.ps1 after building TridentEditor.

**[U3.5b watch controls and manifest](Watch.md)** | F1 reports, F2 history, F3 drone studies, F4 instruments. Use F10 for developer traffic inspection.

**[U3.4b fleet and encounters](Fleet.md)** | Select inbound feeder 400001 near Kingston to watch its starboard diversion.

**[U3.4 civilian shipping](Traffic.md)** | I selects a ship, U centers the chart, N toggles traffic.

**[U3.3 navigation and fuel](Navigation.md)** | Space departs. T switches steering modes. Y previews the voyage.

**[U3.2 regional weather](Regional.md)** | Press M then Space to sail, L to cycle chart layers.

**[U2 ocean](Ocean.md)** · Press V, Space, then H to compare sea states at 1×.

[Technical roadmap](ROADMAP.md) · [Terrain research](../docs/World.md) · [Original atlas](../world/Atlas.html)

Run **Play.cmd** in the repository root or **Survey.cmd** here on the configured Windows workstation. This starts the Unreal developer build in a window. On first use, shader compilation can take several minutes. In the editor, open **Trident.uproject** and press Play. The Entry map starts empty because the game mode creates the terrain and camera at runtime. Do not import the corridor GLBs through the Content Browser. Cesium reads them directly from the tileset.

| Input | Action |
|---|---|
| Space | Depart or pause |
| Tab | Cycle 1, 10, 60, 600, 3600 and 7200 times real time |
| Up / Down | Increase or decrease speed between 1 and 24 knots |
| V | Toggle between the chart and ship camera |
| F5 / F9 | Save a checkpoint / restore paused |
| 1 | Kingston |
| 2 | Colón |
| 3 | Wider Caribbean |
| W A S D | Pan north, west, south, east |
| Q / E or wheel | Descend / ascend or zoom |
| Alt+F4 | Close standalone survey |

This viewer covers a rectangle from roughly 5° to 20° N and 90° to 65° W. Outside the region the background is empty. U1 follows a fixed route. It has no collision mesh, live data, harbor pilotage or Godot save migration.

## Reproduce on Windows

Use UE 5.7.4, a compatible Visual Studio C++ toolchain and Windows SDK. The first setup downloads the pinned [Cesium for Unreal v2.33.0 release](https://github.com/CesiumGS/cesium-unreal/releases/tag/v2.33.0), checks its SHA-256, extracts it under this project's Plugins folder and compiles the editor target. The archive is about 1.42 GB. This project does not use ion terrain or a token. The plugin, dependency cache, binaries, screenshots and user files stay out of Git.

Run these commands from the repository root in PowerShell 7.

```powershell
.\Unreal\Setup.ps1
.\Unreal\Check.ps1
.\Unreal\Survey.cmd
```

Use -Engine with the Engine directory path on both PowerShell scripts for a custom engine location. Update the launcher path if necessary. Setup accepts -Zip with a predownloaded archive path. On this machine VS 2026 Insiders 14.52 and Windows SDK 10.0.26100 compiled the project. Unreal recommends 14.44 for this engine release. Setup applies a project-local change only to the matching original plugin header. It gives the metadata statistic Semantic property the explicit None default required to pass the UE initialization check. There are no changes in the engine installation.

## Data and verification

The original [NOAA NCEI ETOPO 2022](https://doi.org/10.25921/fd45-gt74) 60 arcsecond surface is the input. See the [data manifest](../world/sources.json) and [height pack instructions](../world/README.md). The data has been rounded, tinted and converted for this project. NOAA does not endorse this project. Fifteen tiles share samples on their edges. The top surface at sea is zero, colored by depth. Land uses relief heights as approximate ellipsoid heights with no geoid correction. This is unsuitable for navigation. Panama's 15″ atlas layer is not in these initial Unreal meshes.

The checked-in tiles are ready to use. To regenerate, run Python with NumPy from the root.

```powershell
python Unreal/bake.py ../TridentWorldData
python Unreal/test_tiles.py
```

The test decodes all fifteen GLBs, checks dimensions and ECEF positions, compares 22 shared boundaries, and intentionally displaces one edge to check rejection. A local maximum mismatch of 0.033 m is mesh quantization and says nothing about the survey accuracy. The mesh uses a per-tile origin to keep vertex coordinates small. Refer to [Cesium georeferencing](https://cesium.com/learn/cesium-unreal/ref-doc/classACesiumGeoreference.html) and [placing objects on the globe](https://cesium.com/learn/unreal/unreal-placing-objects/).

The Unreal check uses the actual graphics renderer offscreen. Inspect Saved/Study0.png, Study1.png and Study2.png and Saved/Logs/SurveyCheck.log. A coordinate round trip, registered meshes and 100% loading are necessary but insufficient. The image checks also require ocean, land and color variation away from the HUD. Tests move the camera through the presets directly and do not exercise physical key events. The Windows editor game target has been the development focus. A packaged executable is a separate deliverable.
Final U0 verification passed the editor build and three offscreen camera checks. A faint shading seam is visible near Colón because gradient colors are computed per tile. Share one cell of overlap for shading before close-range work. Coastlines are visibly coarse at high zoom.


## U3 weather replay

[Offline replay and chart probe](Replay.md). B selects the buoy replay, G selects the squall and H returns to the legacy sea presets.

## U1 voyage

The fictional MV Meridian uses the enhanced container model. Start offshore at 17.78 N, 76.85 W. Four fixed WGS84 legs end at 9.55 N, 79.90 W offshore from Colon. The cyan track marks completed segments, gold marks remaining ones. At 18 knots ordered in Auto allow 30 h 58 min of simulation, about 15 seconds at 7200x. Relaunch for a fresh departure. F9 reads Saved/Passage.u1. Only F5 writes that manual slot. New sessions start paused. The elapsed clock displays days on longer passages.

The simulation counts whole seconds and sums speed in thousandths of a knot-second (KCP4 saves, with KCP1 through KCP3 import). One knot sustained for 3600 seconds covers one nautical mile. This keeps the route independent of the rendering frame rate. The checkpoint includes a route version, speed, distance accumulator, time, rate and checksum. Loading reconstitutes the active leg and position. Camera placement is transient. The simulation saves fractional seconds. Save replacement uses a temporary file, with no backup generation.

Run Unreal/TripCheck.ps1 in PowerShell for the isolated two-process test. Check.ps1 still covers geographic views. To regenerate Passage.csv and Merchant.dat first run `blender --background --factory-startup --python Unreal/merchant.py` with Blender 5.3 from the repository root to generate Unreal/Saved/container.glb. Then use Python with geographiclib 2.1 and run python Unreal/voyage.py ../TridentWorldData from the project root. The source GLB uses Y up and metres. The converter swaps Y/Z and scales geometry to Unreal centimetres. The route builder checks cells every 200 m against the study relief and rejects elevations at or above -30 m. This sampled screen is not a depth guarantee. The fine regional data and coarser rendered mesh differ near shore. No canal transit is included.

## Close coast source

For bake.py place both [Jamaica](https://www.ngdc.noaa.gov/mgg/global/relief/ETOPO2022/data/15s/15s_surface_elev_gtif/ETOPO_2022_v1_15s_N30W090_surface.tif) and [Panama](https://www.ngdc.noaa.gov/mgg/global/relief/ETOPO2022/data/15s/15s_surface_elev_gtif/ETOPO_2022_v1_15s_N15W090_surface.tif) NOAA ETOPO 2022 GeoTIFFs beside relief-v1.bin. Install Pillow and NumPy. The Jamaica tile SHA256 is 7dec8b97564d9cb940c864843f87b7ec364987a6bf9b0315cf575ad8f55c5925. The Panama digest is in world/sources.json. The derived grids are included for offline play.
