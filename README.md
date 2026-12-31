<div align="center">
  <img src="assets/banner.png" alt="ClassicClouds" width="560" />
</div>

<br />

A lightweight 3D cloud and night sky `.asi` plugin for **Grand Theft Auto: San Andreas v1.0 US**.

ClassicClouds replaces the flat vanilla scrolling clouds with a 3D sky dome, high-altitude cirrus streaks, a cloud sea at flying altitude, and a reworked night sky designed to match the original San Andreas atmosphere.

<div align="center">
  <img src="assets/screenshots.jpg" alt="ClassicClouds screenshots" width="100%" />
</div>

## Features

- **3D sky dome:** Layered cumulus towers, horizon banks, altocumulus clusters, wind shear, storm anvils, and distant horizon clouds.
- **High-altitude cirrus canopy:** Wispy cirrus streaks above the lower dome with jet-stream banding, horizon convergence, wave morphing, and solar scattering.
- **Regional skies:** Heavier clouds around San Fierro and clearer skies in Las Venturas and the desert.
- **Extra Sunny variations:** Cycles between default fair-weather coverage, scattered clouds, cirrus only, and clear skies.
- **Dynamic weather & lighting:** Wind drift, gradual lifecycle morphing, weather-driven coverage, sunrise/sunset glow, sun rim lighting, storm sheet lightning, procedural lightning bolts, and occasional jet contrails.
- **Flying cloud sea:** Cloud deck below aircraft with fly-through mist and automatic rain cutoff above the deck.
- **Night sky:** Twinkling rotating starfield, rural Milky Way, rare shooting stars, moon-phase-aware cloud halo, and customizable moon size.
- **Individual vanilla overrides:** Separate toggles for vanilla stars, low clouds, volumetric clouds, horizon clouds, and plane trails.
- **Full TXD mipmap support:** Supports up to 32 cloud texture variations (`cloudmasked` / `cloudmasked1`–`cloudmasked31` and `cloudhilit`) with full mipmap chains.

## Requirements

- **Grand Theft Auto: San Andreas v1.0 US** (`gta_sa.exe`, image base `0x400000`)
- An `.asi` loader

## Installation

1. Download the release archive (or build it from source below).
2. Extract it into your GTA: San Andreas folder so files land at:
   - `modloader\ClassicClouds\ClassicClouds.asi`
   - `modloader\ClassicClouds\ClassicClouds.ini`
   - `modloader\ClassicClouds\ClassicClouds.txd`
   *(Alternatively, place `ClassicClouds.asi` and `ClassicClouds.ini` next to `gta_sa.exe`, and `ClassicClouds.txd` in `models\`.)*
3. Edit `ClassicClouds.ini` to customize settings.

## Configuration (`ClassicClouds.ini`)

All settings live under `[ClassicClouds]`:

| Key | Default | Range | Description |
|---|---|---|---|
| `Enabled` | `1` | `0–1` | Enable or disable the plugin |
| `HideVanillaClouds` | `1` | `0–1` | Default for the vanilla overrides below |
| `HideVanillaStars` | `1` | `0–1` | Hide vanilla stars and R constellation |
| `HideVanillaLowClouds` | `1` | `0–1` | Hide flat low-altitude clouds |
| `HideVanillaVolumetricClouds` | `1` | `0–1` | Hide high-altitude volumetric clouds |
| `HideVanillaHorizonClouds` | `1` | `0–1` | Hide far horizon clouds |
| `HideVanillaPlaneTrails` | `1` | `0–1` | Hide distant vanilla plane trails |
| `CloudCount` | `42` | `12–64` | Cloud groups across the sky |
| `CloudOpacity` | `1.0` | `0.0–2.0` | Cloud opacity multiplier |
| `CloudSize` | `0.72` | `0.35–1.50` | Cloud size multiplier |
| `WindSpeed` | `0.85` | `0.0–5.0` | Wind drift speed multiplier |
| `NightCloudVisibility` | `0.34` | `0.0–1.0` | Night cloud visibility multiplier |
| `ClearSkyChance` | `0.15` | `0.0–1.0` | Clear sky chance on Extra Sunny |
| `HighCloudsOnlyChance` | `0.25` | `0.0–1.0` | Cirrus-only chance on Extra Sunny |
| `DynamicWeatherShapes` | `1` | `0–1` | Wind shear, storm anvils, and post-rain contrast |
| `RegionalSkies` | `1` | `0–1` | Regional cloud density bias |
| `DynamicSky` | `1` | `0–1` | Gradual cloud evolution over time |
| `RandomSkyOnLaunch` | `1` | `0–1` | Randomize sky layout on each launch |
| `HighWispyClouds` | `1` | `0–1` | Enable high-altitude cirrus canopy |
| `HighWispyOpacity` | `0.42` | `0.0–1.5` | Cirrus canopy opacity |
| `FlyingCloudSea` | `1` | `0–1` | Enable cloud sea when flying high |
| `FlyingCloudHeight` | `220.0` | `80.0–800.0` | Cloud deck altitude in meters |
| `FlyingCloudThickness` | `1.0` | `0.0–2.0` | Cloud deck thickness multiplier |
| `FlyingCloudMist` | `1` | `0–1` | Fly-through mist inside the cloud deck |
| `StopRainAboveClouds` | `1` | `0–1` | Stop rain above the cloud deck |
| `SunsetGlow` | `1` | `0–1` | Sunrise and sunset underlighting |
| `SunRimGlow` | `1` | `0–1` | Rim highlight near the sun |
| `StormLightning` | `1` | `0–1` | Sheet lightning and sky bolts |
| `JetTrails` | `1` | `0–1` | High-altitude jet contrails |
| `DistantHorizonClouds` | `1` | `0–1` | Distant horizon clouds |
| `MoonSize` | `2` | `-1–7` | Moon size (`-1` = vanilla) |
| `MoonlitClouds` | `1` | `0–1` | Moonlight rim and localized cloud halo |
| `Stars` | `1` | `0–1` | Enable custom night starfield |
| `StarBrightness` | `0.85` | `0.0–1.5` | Starfield brightness |
| `MilkyWay` | `1` | `0–1` | Enable rural Milky Way |
| `MilkyWayBrightness` | `0.85` | `0.0–1.5` | Milky Way brightness |
| `ShootingStars` | `1` | `0–1` | Enable shooting stars |
| `ShootingStarFrequency` | `1.0` | `0.0–3.0` | Shooting star frequency multiplier |
| `DebugMode` | `0` | `0–1` | Enable debug hotkeys (`Ctrl+F5`/`F7`/`F8`/`F9`) |
| `DebugLog` | `0` | `0–1` | Write `ClassicClouds.log` next to the plugin |

## Building Locally

Requires Windows and **Visual Studio** (or MSVC Build Tools) with the **x86** toolchain.

### CMake (recommended)

```powershell
cmake -B build -A Win32
cmake --build build --config Release
```

Output: `build\dist\ClassicClouds.asi`, `build\dist\ClassicClouds.ini`, and `build\dist\ClassicClouds.txd`.

### Direct MSVC (`cl.exe`)

From an **x86 Native Tools Command Prompt for VS**:

```bat
cl /nologo /O2 /MT /std:c++17 /EHsc /W3 /LD /I src /DWIN32_LEAN_AND_MEAN /DNOMINMAX /D_CRT_SECURE_NO_WARNINGS /Fe:ClassicClouds.asi src\dllmain.cpp user32.lib
```

## Credits

- **TheArtemMaps** — inspired by [fluffyclouds-sa](https://github.com/TheArtemMaps/fluffyclouds-sa)
- **aap**
- **ThirteenAG**
- **Silent**

## License

Released under the [MIT License](LICENSE). Copyright (c) 2026 `tambal_ban`.
