# USS Gravely | DDG 107

The [ship's Navy page](https://www.surflant.usff.navy.mil/Organization/Operational-Forces/Destroyers/USS-Gravely-DDG-107/About-Us/) gives Flight IIA length as 155.29 m and class beam as 18 m. The hull outline in model.py runs from -77 to +78.29 m and spans -9 to +9 m. Including railings and trim, Blender reports 155.38 by 18.23 m. One Blender unit represents one meter. The waterline is the local XY plane. The bow points along +X.

The [underway photograph in Defense News](https://www.defensenews.com/home/2016/06/28/us-destroyer-came-dangerously-close-to-russian-ship-moscow/) informed the forward silhouette, mast and funnel arrangement. See also [Navy imagery from Galveston](https://www.dvidshub.net/image/8959390/uss-gravely-gets-underway). Reference only. The repository contains original procedural geometry and solid materials. No photos or third-party game meshes were imported.

This first art pass approximates the rake, antenna arrangement, boats, panel positions, gun, deck equipment and markings. It does not establish an exact dated fit. The submerged hull is simplified. Future passes should compare the stern and both profiles against additional dated photographs, add hull numbers and refine paint and glass.

Run Blender 5.3 from the project root with blender -b --factory-startup -P model.py. The script checks bounds and joins the geometry before GLB export. Current export has 5,964 Blender polygons and nine material primitives. Keep aircraft separate to preserve flight animation.
