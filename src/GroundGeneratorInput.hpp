#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace virtual_ground {

struct GroundPoint {
    double x{0.0};
    double y{0.0};
    double z{0.0};
    std::uint8_t intensity{0};
    std::uint8_t classification{0};
};

struct GroundGeneratorInput {
    std::string mode{"grid"};
    double width_m{20.0};
    double length_m{10.0};
    double density_points_per_square_meter{4.0};
    double center_x_m{0.0};
    double center_y_m{0.0};
    double ground_z_m{0.0};
    double z_noise_stddev_m{0.0};
    std::uint8_t intensity{100};
    std::uint8_t classification{2};
    std::uint32_t random_seed{42};
};

struct ArrowPlacement {
    double center_x_m{0.0};
    double center_y_m{0.0};
    double heading_deg{0.0};
};

struct GroundArrowInput {
    double length_m{6.0};
    double width_m{2.0};
    double density_points_per_square_meter{40.0};
    double ground_z_m{0.0};
    std::uint8_t intensity{255};
    std::uint8_t classification{64};
    std::vector<ArrowPlacement> placements;
};

struct LaneMarkingPlacement {
    double center_x_m{0.0};
    double center_y_m{0.0};
    double heading_deg{0.0};
};

struct GroundLaneMarkingInput {
    double length_m{8.0};
    double width_m{0.15};
    double density_points_per_square_meter{80.0};
    double ground_z_m{0.0};
    std::uint8_t intensity{230};
    std::uint8_t classification{65};
    std::vector<LaneMarkingPlacement> placements;
};

struct GroundArcLaneMarkingInput {
    double center_x_m{0.0};
    double center_y_m{0.0};
    double radius_m{10.0};
    double start_angle_deg{0.0};
    double end_angle_deg{90.0};
    double line_width_m{0.15};
    double density_points_per_square_meter{80.0};
    double ground_z_m{0.0};
    std::uint8_t intensity{230};
    std::uint8_t classification{65};
};

struct CrosswalkPlacement {
    double center_x_m{0.0};
    double center_y_m{0.0};
    double heading_deg{0.0};
};

struct GroundCrosswalkInput {
    double length_m{4.0};
    double width_m{6.0};
    double stripe_width_m{0.45};
    double stripe_gap_m{0.45};
    double density_points_per_square_meter{120.0};
    double ground_z_m{0.0};
    std::uint8_t intensity{240};
    std::uint8_t classification{66};
    std::vector<CrosswalkPlacement> placements;
};

struct StopLinePlacement {
    double center_x_m{0.0};
    double center_y_m{0.0};
    double heading_deg{0.0};
};

struct GroundStopLineInput {
    double length_m{6.0};
    double width_m{0.35};
    double density_points_per_square_meter{120.0};
    double ground_z_m{0.0};
    std::uint8_t intensity{245};
    std::uint8_t classification{67};
    std::vector<StopLinePlacement> placements;
};

struct LasSaveOptions {
    std::filesystem::path output_path{"output/ground_with_markings.las"};
    double las_scale_m{0.001};
};

struct GroundRunConfig {
    GroundGeneratorInput ground;
    LasSaveOptions las;
};

struct LidarSimulationOptions {
    bool enabled{false};
    double xy_noise_stddev_m{0.0};
    double z_noise_stddev_m{0.0};
    std::uint32_t random_seed{2026};
};

struct LowLevelSceneConfig {
    GroundRunConfig ground_config;
    LidarSimulationOptions lidar_simulation;
    std::vector<GroundArrowInput> arrows;
    std::vector<GroundLaneMarkingInput> lane_markings;
    std::vector<GroundArcLaneMarkingInput> arc_lane_markings;
    std::vector<GroundCrosswalkInput> crosswalks;
    std::vector<GroundStopLineInput> stop_lines;
};

struct SceneGenerationSummary {
    std::filesystem::path output_path;
    std::size_t ground_point_count{0};
    std::size_t arrow_count{0};
    std::size_t arrow_point_count{0};
    std::size_t lane_marking_count{0};
    std::size_t lane_marking_point_count{0};
    std::size_t arc_lane_marking_count{0};
    std::size_t arc_lane_marking_point_count{0};
    std::size_t crosswalk_count{0};
    std::size_t crosswalk_point_count{0};
    std::size_t stop_line_count{0};
    std::size_t stop_line_point_count{0};
    std::size_t total_point_count{0};
};

}  // namespace virtual_ground
