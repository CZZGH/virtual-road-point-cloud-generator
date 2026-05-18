# Virtual Road Point Cloud Generator

A C++17 tool for generating synthetic road-scene point clouds and exporting
them as LAS 1.2 files. It can create a ground surface, lane markings, curved
lane markings, arrows, crosswalks, and stop lines. JSON scenes can also enable
small LiDAR-like position perturbations so the points do not look perfectly
grid-aligned.

## Features

- Generates virtual road ground points.
- Generates road markings:
  - straight lane markings
  - continuous curved lane markings
  - road arrows
  - crosswalks
  - stop lines
- Writes LAS 1.2 point format 0.
- Writes `x/y/z`, `intensity`, and `classification` for every point.
- Supports old absolute-coordinate INI configs.
- Supports low-level JSON configs.
- Supports semantic `road_layout` JSON configs.
- Optional LiDAR-like Gaussian noise for point positions.

## Requirements

- CMake 3.16 or newer
- A C++17 compiler
- `nlohmann/json.hpp`

On this workstation, CMake finds `nlohmann/json.hpp` from:

```text
D:\MiniConda\Library\include
```

If CMake cannot find it on another machine, pass the include directory manually:

```powershell
cmake -S . -B build -DNLOHMANN_JSON_INCLUDE_DIR="D:\MiniConda\Library\include"
```

## Build

```powershell
cmake -S . -B build
cmake --build build --config Release
```

The executable will be created at:

```text
build\Release\virtual_ground_points.exe
```

## Quick Start

Run the default legacy INI scene:

```powershell
.\build\Release\virtual_ground_points.exe
```

Run the three prepared JSON scenes:

```powershell
.\build\Release\virtual_ground_points.exe .\config\road_straight_markings_arrows.json
.\build\Release\virtual_ground_points.exe .\config\road_intersection_full.json
.\build\Release\virtual_ground_points.exe .\config\road_curve_markings.json
```

Generated LAS files are written to `output/`.

## Prepared Scenes

| Config | Description | Output |
|---|---|---|
| `config/road_straight_markings_arrows.json` | Straight road with solid/dashed lane markings and arrows | `output/road_straight_markings_arrows.las` |
| `config/road_intersection_full.json` | Intersection with markings, curved connectors, arrows, crosswalks, and stop lines | `output/road_intersection_full.las` |
| `config/road_curve_markings.json` | Curved road with continuous outer solid markings and dashed center marking | `output/road_curve_markings.las` |
| `config/road_layout_sample.json` | Semantic road-layout example with 3 lanes | `output/road_layout_scene.las` |

## Configuration Modes

### 1. Legacy INI Mode

If the first argument is not a `.json` file, the program uses the legacy INI
configuration files:

```powershell
.\build\Release\virtual_ground_points.exe `
  .\config\ground_config.ini `
  .\config\ground_arrow_config.ini `
  .\config\ground_lane_marking_config.ini `
  .\config\ground_crosswalk_config.ini `
  .\config\ground_stop_line_config.ini
```

This mode keeps backward compatibility with absolute-coordinate configs.

### 2. Low-Level JSON Mode

Low-level JSON configs define absolute positions directly. This is useful for
intersections, curved approximations, and manually designed scenes.

Top-level sections include:

- `ground`
- `lane_markings`
- `arc_lane_markings`
- `arrows`
- `crosswalks`
- `stop_lines`
- `lidar_simulation`

### 3. Road Layout JSON Mode

If a JSON file contains `road_layout`, the program interprets semantic road
coordinates and converts them into low-level generator inputs.

Road coordinates:

- `s`: longitudinal distance along the road, mapped to world X
- `t`: lateral offset from road reference line, mapped to world Y

Supported semantic elements:

- lanes
- solid/dashed longitudinal boundaries
- arrows by lane ID and longitudinal position
- stop lines by `s` and `t_min/t_max`
- crosswalks by `s_start/s_end` and `t_min/t_max`

Example:

```json
{
  "output_path": "output/road_layout_scene.las",
  "las_scale_m": 0.001,
  "road_layout": {
    "length_m": 100.0,
    "ground_sampling_interval_m": 0.05,
    "lanes": [
      {"id": "lane_1", "center_offset_m": -3.5, "width_m": 3.5, "direction": "forward"},
      {"id": "lane_2", "center_offset_m": 0.0, "width_m": 3.5, "direction": "forward"},
      {"id": "lane_3", "center_offset_m": 3.5, "width_m": 3.5, "direction": "forward"}
    ]
  }
}
```

## LiDAR-Like Noise

JSON configs can enable point-position perturbation:

```json
"lidar_simulation": {
  "enabled": true,
  "xy_noise_stddev_m": 0.015,
  "z_noise_stddev_m": 0.005,
  "random_seed": 2026
}
```

The noise is applied after all elements are generated and merged, just before
writing LAS. Legacy INI mode leaves this disabled unless converted to JSON.

## Sampling Density

Low-level JSON configs use:

```json
"density_points_per_square_meter": 400.0
```

This corresponds to a sampling interval of `0.05 m`:

```text
density = 1 / (0.05 * 0.05) = 400 points/m^2
```

Road-layout JSON configs use semantic sampling intervals directly:

```json
"sampling_interval_m": 0.05
```

## LAS Fields

Each point is written using LAS 1.2 point data record format 0:

- X
- Y
- Z
- intensity
- classification

Default classifications used by the sample configs:

| Element | Classification | Intensity |
|---|---:|---:|
| Ground | 2 | 100 |
| Arrow | 64 | 255 |
| Lane marking | 65 | 230 |
| Crosswalk | 66 | 240 |
| Stop line | 67 | 245 |

Intensity is constrained to `0..255` by the config parser.

## Source Layout

```text
src/
  main.cpp
  GroundGeneratorInput.hpp
  SceneGenerator.hpp/.cpp
  LasWriter.hpp/.cpp
  ConfigLoader.hpp/.cpp
  JsonConfigLoader.hpp/.cpp
  road_layout.h
  RoadLayoutInterpreter.hpp/.cpp
  GroundPointGenerator.hpp/.cpp
  GroundLaneMarkingGenerator.hpp/.cpp
  GroundArcLaneMarkingGenerator.hpp/.cpp
  GroundArrowGenerator.hpp/.cpp
  GroundCrosswalkGenerator.hpp/.cpp
  GroundStopLineGenerator.hpp/.cpp
```

Key responsibilities:

- `SceneGenerator`: merges all generated elements and writes the final LAS.
- `JsonConfigLoader`: parses JSON scene configs.
- `RoadLayoutInterpreter`: converts semantic road layout into low-level scene config.
- `LasWriter`: writes LAS 1.2 binary files.
- `Ground*Generator`: generate specific point-cloud elements.

## Main Classes

Each generator follows the same style:

```cpp
GroundLaneMarkingInput input;
input.length_m = 8.0;
input.width_m = 0.15;
input.density_points_per_square_meter = 400.0;
input.classification = 65;
input.intensity = 230;
input.placements.push_back({0.0, -2.0, 90.0});

GroundLaneMarkingGenerator generator;
generator.setinput(input);
const auto points = generator.makegroundlanemarkings();
```

Scene generation is normally done through:

```cpp
LowLevelSceneConfig config;
const auto summary = GenerateScene(config);
```

## Notes

- `build/` and `output/` are intentionally ignored by Git.
- Generated LAS files can be large because dense road samples are used.
- For realistic scenes, keep `lidar_simulation.enabled=true` in JSON configs.
- For repeatable results, keep a fixed `random_seed`.

## Troubleshooting

### CMake cannot find `nlohmann/json.hpp`

Pass the include path explicitly:

```powershell
cmake -S . -B build -DNLOHMANN_JSON_INCLUDE_DIR="D:\MiniConda\Library\include"
```

### Output looks too regular

Enable `lidar_simulation` in the JSON config, or increase:

```json
"xy_noise_stddev_m": 0.015
```

### Output LAS is too large

Increase sampling interval or reduce density:

```json
"density_points_per_square_meter": 100.0
```

or in road-layout mode:

```json
"sampling_interval_m": 0.1
```

