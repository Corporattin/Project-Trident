# USS Gravely | DDG 107

The [ship's Navy page](https://www.surflant.usff.navy.mil/Organization/Operational-Forces/Destroyers/USS-Gravely-DDG-107/About-Us/) gives Flight IIA length as 155.29 m and class beam as 18 m. The hull outline in model.py runs from -77 to +78.29 m and spans -9 to +9 m. Including railings and trim, Blender reports 155.34 by 18.23 m. One Blender unit represents one meter. The waterline is the local XY plane. The bow points along +X.

The [underway photograph in Defense News](https://www.defensenews.com/home/2016/06/28/us-destroyer-came-dangerously-close-to-russian-ship-moscow/) informed the forward silhouette, mast and funnel arrangement. See also [Navy imagery from Galveston](https://www.dvidshub.net/image/8959390/uss-gravely-gets-underway). Reference only. The repository contains original procedural geometry and solid materials. No photos or third-party game meshes were imported.

This first art pass approximates the rake, antenna arrangement, boats, panel positions, gun, deck equipment and markings. It does not establish an exact dated fit. The submerged hull is simplified. The model uses simplified lettering and a separate material for the bridge windows.

Run Blender 5.3 from the project root with blender -b --factory-startup -P model.py. The script checks bounds and joins the geometry before GLB export. Current export has 6,782 Blender polygons and ten material primitives. Keep aircraft separate to preserve flight animation.


## Flight deck and finishes

The [HSM-74 departure photograph](https://www.dvidshub.net/image/8929175/uss-gravely-ddg-107-conducts-flight-operations-with-swamp-foxes-hsm-74) informed the landing circle, solid approach line, crossbar and edge ticks. The [overhead view](https://d1ldvf68ux039x.cloudfront.net/thumbs/photos/1909/5738687/1000w_q95.jpg) informed the relationship between the stern, wash and hull. The 107 numerals are original geometric strokes projected onto the sloping bow. Terminal fittings, ladders and paint wear are artistic approximations.

The runtime shader marine_finish.gdshader uses local coordinates to shade plate joints, weathering and salt near the waterline. Glass uses an approximate sky gradient. Blender renders the base materials without the runtime shader.
