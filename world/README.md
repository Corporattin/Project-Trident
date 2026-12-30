# Trident world study

Open **Atlas.html** from disk in Chrome or Edge. Keep **tiles** beside it for higher zoom. The overview, Panama inset, models and weather work by themselves. The two Markdown links at the bottom lead to local project documents. Read the [research and controls](../docs/World.md), [weather notes](../docs/MarineWeather.md) and [civilian reference board](../docs/Merchants.md). The standalone viewer is separate from Play.cmd.

## Rebuild from the project root in PowerShell

The generated Atlas.html, visual tile scripts and models are included. Source files, dependency directory, captures and the optional numerical pack stay outside the checkout. Build tools used here were Python 3.14 with Pillow 12.2.0 and NumPy 2.4.4, Blender 5.3, Node, Chrome and the packages below.

```powershell
$d = Join-Path (Split-Path -Parent $PWD.Path) 'TridentWorldData'
New-Item -ItemType Directory -Force $d | Out-Null
$base = 'https://www.ngdc.noaa.gov/mgg/global/relief/ETOPO2022/data'
foreach ($entry in @('60s/60s_surface_elev_gtif/ETOPO_2022_v1_60s_N90W180_surface.tif','15s/15s_surface_elev_gtif/ETOPO_2022_v1_15s_N15W090_surface.tif')) {
  curl.exe --fail --location -o (Join-Path $d (Split-Path $entry -Leaf)) "$base/$entry"
}
curl.exe --fail --location -o "$d/42058h2024.txt.gz" https://www.ndbc.noaa.gov/data/historical/stdmet/42058h2024.txt.gz
$inputs = (Get-Content world/sources.json -Raw | ConvertFrom-Json).files
foreach ($file in $inputs.PSObject.Properties) {
  if ((Get-FileHash (Join-Path $d $file.Name)).Hash -ne $file.Value[1]) { throw "Inspect changed input $($file.Name)" }
}
python -m pip install Pillow==12.2.0 numpy==2.4.4
npm.cmd install --prefix $d --ignore-scripts three@0.180.0 esbuild@0.25.10 playwright-core@1.55.0
python world/relief.py $d
& 'C:\Program Files\Blender Foundation\Blender 5.3\blender.exe' --background --factory-startup --python-exit-code 1 --python world/merchants.py
node world/build.cjs $d
node world/check.cjs $d
```

Three.js and its glTF loader use the MIT license, included in the generated HTML. The app reads only the trusted local tile scripts from this checkout. Like any JavaScript, replacing them with untrusted scripts changes what the browser runs. Never load a downloaded scenario as executable code.

## Optional elevation data for engine tests

```powershell
python world/heights.py build $d
python world/heights.py verify $d
python world/heights.py sample $d 9 -80
```

The example returns 58 m EGM2008 from a 15″ cell. The API uses latitude then longitude. A block key is arcseconds / west edge / north edge. Values in relief-v1.json give byte offset and compressed length in relief-v1.bin. Inflate the indexed block with zlib, unpack little-endian signed 16-bit differences and take a running sum from zero in row-major order. The first value is absolute. The sum continues across rows and restarts at each block. The region includes its north and west edges and excludes south and east. Longitude wraps to [−180,180). At the South Pole clamp to the final row. Missing blocks cannot be assumed to be water.

Use the Python reader as a reference for engine interoperability. The 12-block cache avoids loading a 209 MB file into memory. This study uses the containing cell, without interpolation, and the highest available resolution. ETOPO heights are whole metres after rounding. They are unsuitable for calculating under-keel clearance.

## Test scope

The Godot suite covers the existing game separately. Browser checks include all eight region selectors, five count totals, resolution switching, weather playback, study export, invalid input, date-line normalization, narrow viewport and missing-tile fallback. The numerical checks inflate all blocks and check known points, coverage edges, polar rows and longitude wrap. Browser tests use headless Chrome and synthetic input. They are not a hardware benchmark. Blender 5.3 warns about the future removal of Material.use_nodes in version 6. Test the exporter again when upgrading.
