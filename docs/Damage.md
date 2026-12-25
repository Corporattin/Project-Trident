# Fleet damage control | first playable pass

Southern Watch (F2) and Harbor Shield (F6) use this model. Press D to open or close the selected vessel's panel, 1 or 2 for escorts, M for Mercy. P cycles priorities or click a crew button. Space pauses. V switches views. J after the exercise lets you inspect earlier casualties without issuing orders. A new exercise resets all damage.

## Reading the display

Each column shows remaining section plating, two equipment condition scores, fire intensity, leak severity and water occupancy. OFF indicates a failed or submerged unit. Hull is global residual strength. Drive is the fraction of commanded movement available, Radar the fraction of exercise coverage, SAM the fraction of nominal reload throughput before package modifiers. Check ammunition and AUTO separately. The colored section strips run fore to aft. Red indicates active fire, amber marks damaged plating.

A single crew per ship handles one job per tick. Auto compares heat, leak plus water and eligible repair work. A manual priority puts that category first and falls back to other work when no such job is possible. Suppression competes with patching leaks and dewatering. Powered pumps help independently. Repairs require fire intensity at most 10 and water at most 40. They restore equipment to 70 at most. Destroyed parts, plating and overall strength cannot be restored during the watch.

## What changes in play

- Four longitudinal zones are selected by the approach vector relative to heading. Blast / frag gives more fire and exposed-system damage, with limited adjacent damage. Delayed HE gives more plating, internal and leak damage. These are authored threat families assigned at raid creation. Neither profile represents a measured fuse or penetration simulation.
- Fore launcher and feed plus bridge director constrain missile cadence. Radar and bus scale engagement radius. The electrical bus also affects pumps and turbine availability. Aft auxiliary condition affects point gun and decoy success. Condition under 25 or water at 75 or higher disables a part. Output saturates at 80. Already launched rounds resolve independently.
- Fire degrades local parts and strength. Severe fires and overflowing compartments can affect neighbors. Water reduces drive, adds draft and alters trim. Uneven damage induces a list. Strength exhaustion or mean water occupancy of 42% starts irreversible foundering over about four simulation seconds. The exercise ends when any protected vessel is lost. Victory checks at raid completion do not simulate a return voyage.
- Mercy uses separate labels. Only its shared structural, machinery, pumping and flooding logic affects the escort objective. Cargo, hatches, navigation, communications and steering are condition indicators pending distinct gameplay. Marks represent damaged sections on both sides, not precise entry wounds. Shipboard fire positions use model anchors.
- [Damage rules](../damage.gd), [scenario weapons and snapshots](../fleet.gd), [visual effects](../combat_fx.gd) and [controls](../watch.gd) share a 20 Hz exercise clock. State and rates are fictional normalized game values. No claims of real probability of kill, watertight volume, actual equipment layouts or certified performance.

## Evidence and limits

| Reference | Use | Boundary |
|---|---|---|
| [Air University, Type 42 study](https://www.airuniversity.af.edu/JIPA/Display/Article/3004451/death-of-the-42s-type-42-destroyers-in-the-falklands-and-lessons-for-the-joint/) | Glasgow, Brilliant, Sea Dart and Sea Wolf, mutual support and equipment loss | Fictional raid timing, coverage and stores |
| [US Naval History and Heritage Command, Stark](https://www.history.navy.mil/news-and-events/news/2024/nhm-051424.html) and [NAVSEA salvage manual](https://www.navsea.navy.mil/Portals/103/Documents/SUPSALV/Salvage%20Docs/Salvage%20Manual%20Vol%201%20S0300-A6-MAN-010.pdf) | Fire, compromised services, water control and list | No reconstruction of actual casualties or ship plans |
| [Harpoon training plan, archived](https://man.fas.org/dod-101/sys/smart/docs/ntsp-harpoon.pdf) and [MCIA Kuwait handbook, Exocet entry](https://info.publicintelligence.net/MCIA-KuwaitHandbook.pdf#page=168) | Penetrating and fragmentation concepts | Generic effect families only. Real weapons can combine effects. |
| [Phalanx](https://www.navy.mil/DesktopModules/ArticleCS/Print.aspx?PortalId=1&ModuleId=724&Article=2167831) and [Nulka](https://www.navy.mil/DesktopModules/ArticleCS/Print.aspx?Article=2167877&ModuleId=724&PortalId=1) | Optional close defense and decoy roles | Fictional refits, not historical 1982 fits |

The shore battery is a generic area-defense analogue. The magazine package trades station capacity for stores. Neither is a documented configuration. Before calling a new platform or weapon historical, record its source, variant, date and represented functions. Label extrapolations and tuning separately.

## Next validation

Prioritize a post-raid survival period, documented platform-specific equipment lists, asymmetric compartment volumes and independent repair parties. Verify balance across more raid seeds, then extend the model beyond fleet exercises. The current four zones are a common template, not a complete ship-by-ship engineering model.
