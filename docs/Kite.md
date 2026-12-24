# Kite | Scout model study

## Source record

- [DJI Matrice 350 RTK specifications](https://enterprise.dji.com/matrice-350-rtk/specs) give a diagonal wheelbase of 895 mm and unfolded dimensions excluding propellers of 810 × 670 × 430 mm.
- [Manufacturer imagery and payload overview](https://enterprise.dji.com/matrice-350-rtk) inform the four motor arms, skid gear, battery housings and downward camera arrangement.
- [Original Blender generator](../tools/kite.py) creates the static assembly. Trident uses its own artwork and markings. No manufacturer model, commercial game mesh, or third-party texture is embedded.

Kite is a fictional exercise variant. Its role, markings, battery timing, simulated speed, flight height, reserve behavior, simplified underside sensor and light colors are game decisions. This is an approximation of a real industrial quadcopter. It is not an assertion that the named ships carry this aircraft.

## Asset checks

Blender 5.3 reimport of kite.glb measured 810 × 657 × 405 mm and 16,548 triangles, excluding the procedural animated blades. The motor centers are at ±347 mm and ±282.55 mm, giving about 895 mm across opposite hubs. The 13 mm width and 25 mm height differences are intentional tolerances for this visual study. Rebuild from the project root with Blender background mode, factory startup and the Python script tools/kite.py. Run in a fresh Blender process because the generator clears the scene.

K in Blue Current follows an airborne scout. Drag to orbit, scroll to change range, F4 for an unobstructed frame, V for the chart and K to return to ship view. Recovery clears follow. The model appears at flight altitude and disappears on recovery. Deck handling animation, folding, detailed gimbal movement and independent sensor feed remain future work.

## Art direction after M6A

Preserve the scale and function of real equipment. Use layered metal, visible seams, flush screws, lens coatings and wear at contact points. Use the mechanical density of 1980s hand-drawn animation as a general art reference. Reserve vivid cyan, pink and amber for indicators, legible identification and luminous interface elements. Keep hull paint and open water physically grounded.

For each new asset record manufacturer, museum or official imagery, published dimensions, variant, original author and rights, measured export bounds, real discrepancies and which details are interpretive. No unsourced marketplace assets. Capture side, nose and underside in direct sunlight and storm light. Review screen-space readability at three distances before increasing mesh cost.
