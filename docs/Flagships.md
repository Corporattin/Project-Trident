# Trident | Five flagship studies

[Operations design](DroneOperations.md) · [Development roadmap](../ROADMAP.md)

**Art direction.** Near-real fictional hulls against warm Caribbean light, with the strongest color reserved for the command overlay. Use gray-blue shadows, sun-bleached nonskid, salt at scuppers, dark bridge glazing and a thin boot stripe. Give each class a distinct silhouette at chart zoom. Build from measured primitives before adding sensors or dressing. All class names, prototype dimensions and capacities below are proposals. They are neither actual complements nor naval engineering specifications.

![Original comparative profiles, bow right, common length scale](FlagshipProfiles.svg)

## One scale, five different decisions

Approximate **fictional** overall length × design beam in meters. A and W are air and wet stowage budgets. C counts concurrent uncrewed control channels. H/L/M/F/S/U refer to the [vehicle cost table](DroneOperations.md#loadout-rules). These budget checks are necessary but actual fit still requires the Blender clearance study. Each example assumes its supporting equipment is fitted. Reserve crewed rescue boats separately.

| Test hull | Dimensions | A / W / C | Deck and handling | Suggested starting fit | Alternate fit |
|---|---|---|---|---|---|
| DDG-41 Kestrel | 156 × 20 | 10 / 2 / 2 | One large shared spot, divided hangar, davit | H + M, S | H + 4L, 2U |
| CG-72 Meridian | 176 × 21 | 14 / 4 / 4 | One large spot, separate light pad, two service teams, ramp | H + 2M, S + 2U | 3M + 2L, 2S |
| C-18 Kite | 82 × 12 | 3 / 1 / 1 | Light pad, sheltered locker, small cradle | 3L, U | 2L plus spare locker, U |
| W-62 Sounder | 126 × 17 | 8 / 4 / 2 | Large spot, helicopter hangar, stern ramp | H + 2L, S + 2U | M + 4L, 2S on survey missions |
| CVU-05 Shoal | 132 × 25 | 24 / 6 / 6 | One short lane, two marked VTOL spots, lift, boat bay | 4F + 2M + 4L, 2S + 2U | 6F + 6L, 3S |

**Balance checks.** Kestrel must give up its medium UAV if it keeps the rescue helicopter and takes several compact scouts. Meridian can command more simultaneous missions, yet large aircraft still share one recovery spot. Kite cannot accommodate a medium helicopter even with an empty locker. Sounder's survey preset cannot meet a helicopter-rescue requirement. Shoal's 10 embarked aircraft in the mixed fit do not imply ten concurrent missions. It cannot run fixed-wing recoveries through an occupied lane.

## Concept art briefs

For each hull make a starboard orthographic profile, overhead with clear and occupied areas, stern approach, and a low three-quarter gameplay frame. Keep the same camera, sea state and lighting for comparison. Show folded and deployed aircraft next to a person, a door and deck markings. Produce clean art and a UI composite. Use original insignia and hull numbers. Preserve the existing Gravely and Thetis as separate, dated ships.

### 01 • Kestrel / guided-missile destroyer

- **Reference.** [US Navy DDG-51 fact file](https://www.navy.mil/Resources/Fact-Files/Display-FactFiles/Article/2169871/destroyers-ddg/linkId/100000015603088/no/destroyers-ddg-51/) and [Flight IIA changes](https://savage.nps.edu/Savage/ShipsMilitary/DDGArleighBurkeUnitedStates/FASDDG51.htm). Keep the strong sheer and aft aviation emphasis. A 155.29 m real length is a useful visual ruler.
- **Key frame.** Dawn, aft quarter. A compact angular bridge, two separated exhaust groups and a split hangar. A slate helicopter occupies one bay and a warm-gray rotor drone with a yellow service panel occupies the other. Keep the painted deck circle visible. Avoid a symmetrical wall of identical doors.
- **Test.** Can the player see which aircraft is coming out next? Animate one hangar door, tow movement, landing light and folded rotor. Reject simultaneous large recoveries. Start here because it exercises the existing solo-helicopter code.

### 02 • Meridian / guided-missile cruiser

- **Reference.** [Navy history of Lake Champlain CG-57](https://www.history.navy.mil/research/histories/ship-histories/danfs/l/lake-champlain--cg-57--.html) gives 567 × 55 ft, about 172.8 × 16.8 m. [US Naval Academy profile](https://www.usna.edu/Training/_files/Pro_Book_2023-2024-Final_Draft_WITH_LOs.pdf#page=53) helps read the split superstructure. Meridian deliberately broadens the hull and modernizes its command spaces.
- **Key frame.** Overcast port bow, long straight deck, tall forward command block and stepped aft radar house separated by open sky. Give a small orange-tipped drone its own visibly distinct pad. Stern view shows a visitor parked while a small scout departs.
- **Test.** A cruiser accepts a diverted drone from a damaged escort. Holding command of a remote scout must not transfer its fuel supply or duplicate the airframe. Compare this silhouette against Kestrel at 120 pixels wide.

### 03 • Kite / air-defense corvette

- **Reference.** [Saab's Visby dimensions](https://www.saab.com/products/visby-class-corvette) are 72.7 × 10.4 m. Its [air-defense upgrade announcement](https://www.saab.com/newsroom/press-releases/2025/saab-equips-swedish-visby-class-corvettes-with-enhanced-air-defence-capabilities) suggests a compact escort role. Kite is intentionally larger and has a different mast and deckhouse.
- **Key frame.** Rainy blue hour. Low faceted sides, a single integrated mast, an abrupt aft shoulder and a bright recessed drone locker. One light aircraft unfolded on deck. Keep the stern short and avoid a full helicopter hangar.
- **Test.** The smallest ship must remain useful. Let a player choose between sustained scouting and a wet-vehicle task with one channel. A helicopter hovering overhead must not imply the ship can support it.

### 04 • Sounder / deep-water cutter

- **Reference.** [USCG National Security Cutter profile](https://www.dcms.uscg.mil/Our-Organization/Assistant-Commandant-for-Acquisitions-CG-9/Programs/Surface-Programs/National-Security-Cutter-Copy/) gives 418 × 54 ft, about 127.4 × 16.5 m, and emphasizes aviation and stern handling. [Cutter UAS acquisition](https://www.dcms.uscg.mil/Our-Organization/Assistant-Commandant-for-Acquisitions-CG-9/Newsroom/Article/3820338/coast-guard-awards-contract-to-procure-cutter-based-unmanned-aircraft-system-ca/) supports the mixed patrol theme. This is a larger complement to Thetis.
- **Key frame.** Afternoon sun. Off-white high bow, dark blue waist, asymmetric amber rescue stripe, orange workboats, sheltered aft deck and a stern launch opening with worn contact strips. Show the ramp from water level with a scout returning.
- **Test.** A rescue boat retains priority at a shared ramp. A drone can locate survivors while the helicopter recovers them. Test night visibility, interrupted service and an exhausted battery inventory.

### 05 • Shoal / coastal drone carrier

- **Reference.** [Damen's multi-purpose support ships](https://www.damen.com/vessels/defence-and-security/auxiliaries/multi-purpose-support-ships/multi-purpose-support-ship-range) and [Janes on Portugal's 107 m proposal](https://www.janes.com/defence-intelligence-insights/defence-news/sea/dimdex-2024-portugal-orders-damens-new-drone-carrier) give a closer scale than a fleet carrier. Janes describes a 91 × 11 m flight deck in that design. [Baykar TB3](https://www.baykartech.com/en/press/a-first-in-the-history-of-global-aviation/) and [GA-ASI Mojave](https://www.ga-asi.com/ga-asi-demonstrates-short-takeoff-landing-of-uas-on-uk-carrier) illustrate short-deck trials on other ships. Neither demonstrates compatibility with Shoal.
- **Key frame.** High oblique view down a short straight lane. Offset island, broad square stern, one visible lift, two VTOL circles, a folding-wing line and a low side boat opening. Show the lane once clear and once closed by an aircraft crossing. No full-size manned jet wing.
- **Protection.** Interpret “RIMS” provisionally as RAM-family point defense. Offer a gun CIWS and a separate fictional SeaRAM-style fit in the art variants. [US Navy SeaRAM](https://www.navy.mil/Resources/Fact-Files/Display-FactFiles/Article/2167555/searam-close-in-weapon-system-ciws-anti-ship-missile-defense-system/) and [RIM-116 RAM](https://www.navy.mil/Resources/Fact-Files/Display-FactFiles/Article/2168961/rim-116-rolling-airframe-missile-ram/rim-116-rolling-airframe-missile-ram/) explain the naming. Keep the fittings outside aircraft clearance areas. Do not count a SeaRAM mount as both an additional gun and an additional missile launcher.
- **Test.** Most work happens in the queue. A fixed-wing recovery reserves the lane and any intersecting spot. The second VTOL spot is independent only if the overhead study proves clearance. Animate lift unavailable, deck closure and a safe diversion. Start VTOL-only until a fictional short-deck family passes the visual fit tests.

## Scale audit and source policy

On 23 December 2026 we read length and beam metadata in the installed Sea Power vessel listings and viewed the bundled black-and-white Ticonderoga campaign image. These are scale and composition checks, not mesh measurements. No commercial meshes, textures, configuration files, screenshots or game logic are included here. The public specifications above take priority. The image is useful for how a raked bow, forward block, mast and aft structures separate at distance.

| Installed comparison | Length × beam, m | Use |
|---|---|---|
| Ticonderoga | 173 × 16.8 | Cross-check against CG-57 |
| Kidd | 172 × 17 | Compare a long narrow destroyer to the cruiser |
| Spruance | 172 × 16.8 | Similar hull proportions can read differently through topside masses |
| Long-hull Oliver Hazard Perry | 136 × 14 | Intermediate silhouette between cutter and destroyer |
| Tarawa | 254 × 40 | Upper size comparison. Keep Shoal visibly smaller |

Blender 5.3 imported the current Trident GLBs without saving over them. Full mesh extents below include attachments. They are not necessarily molded beam, draft, rotor clearance or waterline length. Triangle counts are indexed GLB primitives before scene instancing.

| Local file | Extent along hull × across × vertical, m | Triangles | First action |
|---|---:|---:|---|
| gravely.glb | 155.00 × 20.00 × 41.00 | 4,143 | Check actual deck edges and overhangs before resizing. Add clear hangar apertures, bridge recesses and deck texture |
| thetis.glb | 82.35 × 11.77 × 29.00 | 5,278 | Keep small-cutter identity. Inspect stern clearances and boat handling |
| seahawk.glb | 15.89 × 4.94 × 6.22 | 11,552 | Measure animated rotor sweep separately in Godot |
| dolphin.glb | 14.67 × 4.03 × 4.69 | 12,804 | Check ground contact and folded storage pose |

## Better models and procurement

These are discovery leads from listing descriptions, not inspected downloads or approved licenses. No purchases, third-party geometry or downloads were made. Visual quality must be judged in the engine. A higher triangle count alone does not establish an upgrade.

| Candidate | Evidence and decision |
|---|---|
| [Burke low-poly asset on Fab](https://www.fab.com/listings/000cead9-691b-4e7f-9821-daeb5a2b0c20) | Meter scale and interchangeable formats advertised. Compare bridge, UVs and PBR quality against Gravely before buying. Prioritize improving the original if the deck is welded shut |
| [Missile corvette on Fab](https://www.fab.com/listings/a0dfcf3e-3100-4386-86cc-50f67baad03e?lang=en) | Listed 8,430 and 4,570 triangle variants, GLB/FBX and 2K PBR. Good technical trial. At 58.9 m it is much shorter than Kite. Do not stretch it to fit |
| [S-100 on Fab](https://www.fab.com/listings/39e4bfbc-fa50-4a7e-be61-acab6dfd9d3e) | Seller advertises PBR and levels of detail. Check separate rotor, camera pivot, skids and source format. A small rotary craft, not an MQ-8C substitute |
| [AUV by dhruvh](https://sketchfab.com/3d-models/auv-a01a2775c78a4ecea41370c0ebc4946a) | Listed CC Attribution, 50k triangles. Check original authorship and simplify for fleet use. Compare against an original low-cost survey shell |
| [CG-73 by Euramec](https://sketchfab.com/3d-models/us-navy-ticonderoga-class-cruiser-cg73-low-poly-5f3e0cea2afd4afca00bd040c730d5df) and [Legend by Late Nite Game Studios](https://sketchfab.com/3d-models/nsc-legend-class-patrol-boat-4e9e4021950a42f2856cac72d8019794) | Catalogue leads only. Confirm availability, provenance, restrictions and permission for any intended workflow. Prefer original cruiser and cutter models |
| [MQ-8 by 42manako](https://sketchfab.com/3d-models/mq-8-fire-scout-f6340be1210b4887adfbadee31bf2d5d) | Reject. The uploader attributes the mesh to another game. A download button does not answer the provenance question |
| Shoal and its deck equipment | Commission or model in-house. A conventional assault ship is the wrong size and would require rebuilding the lane, lift and aircraft interaction points |

**Before acquisition.** Record creator, source URL, dated license, permitted collaborators, attribution, editable files, conversion rights, redistribution and cost. Confirm whether raw assets may be shared with the private repository's collaborators and in loose exports. Keep unapproved sources outside Git. If terms restrict generative use, do not use those assets as model inputs. Prefer original art where access cannot be verified.

**Production gate.** Model at one Blender unit per meter. Export a one-meter cube, forward axis marker and waterline origin first. Match Trident's local +X bow. Give moving doors, rotors, lift, ramp and deck spots named pivots. Use separate collision and clearance shapes. Export GLB and validate both editor and direct runtime loading. The existing ocean loader uses GLTFDocument at runtime, so [Godot editor LOD generation](https://docs.godotengine.org/en/latest/tutorials/3d/mesh_lod.html) must not be assumed to cover that path. Test explicit distance variants or equivalent runtime switching.

**Review gate.** Render a neutral broadside, 35 m deck close-up, 350 m escort view, 2 km silhouette and a busy harbor at the same exposure. Check waterline, texture seams, rail shimmer, shadows, rotor clearance and marker readability at noon, dusk and in rain. Compare median and 95th percentile frame time, draw calls and memory against the same saved camera on the RTX 3070 Ti. Use 16.7 ms as a proposed 60 fps target at an actual 1080p render. Record measured results before raising art budgets.
