#include "SceneGenerator.hpp"

#include "GroundArcLaneMarkingGenerator.hpp"
#include "GroundArrowGenerator.hpp"
#include "GroundCrosswalkGenerator.hpp"
#include "GroundLaneMarkingGenerator.hpp"
#include "GroundPointGenerator.hpp"
#include "GroundStopLineGenerator.hpp"
#include "LasWriter.hpp"

#include <random>
#include <stdexcept>
#include <vector>

namespace virtual_ground {

namespace {

void ApplyLidarSimulation(std::vector<GroundPoint>& points, const LidarSimulationOptions& options) {
    if (!options.enabled) {
        return;
    }
    if (options.xy_noise_stddev_m < 0.0) {
        throw std::runtime_error("lidar_simulation.xy_noise_stddev_m must be >= 0");
    }
    if (options.z_noise_stddev_m < 0.0) {
        throw std::runtime_error("lidar_simulation.z_noise_stddev_m must be >= 0");
    }

    std::mt19937 rng(options.random_seed);
    std::normal_distribution<double> xy_noise(0.0, options.xy_noise_stddev_m);
    std::normal_distribution<double> z_noise(0.0, options.z_noise_stddev_m);

    for (auto& point : points) {
        point.x += xy_noise(rng);
        point.y += xy_noise(rng);
        point.z += z_noise(rng);
    }
}

}  // namespace

SceneGenerationSummary GenerateScene(const LowLevelSceneConfig& config) {
    GroundPointGenerator ground_generator;
    ground_generator.setinput(config.ground_config.ground);
    auto merged_points = ground_generator.makegroundpoints();

    SceneGenerationSummary summary;
    summary.output_path = config.ground_config.las.output_path;
    summary.ground_point_count = merged_points.size();

    for (const auto& arrow_input : config.arrows) {
        GroundArrowGenerator generator;
        generator.setinput(arrow_input);
        auto points = generator.makegroundarrows();
        summary.arrow_count += arrow_input.placements.size();
        summary.arrow_point_count += points.size();
        merged_points.insert(merged_points.end(), points.begin(), points.end());
    }

    for (const auto& lane_marking_input : config.lane_markings) {
        GroundLaneMarkingGenerator generator;
        generator.setinput(lane_marking_input);
        auto points = generator.makegroundlanemarkings();
        summary.lane_marking_count += lane_marking_input.placements.size();
        summary.lane_marking_point_count += points.size();
        merged_points.insert(merged_points.end(), points.begin(), points.end());
    }

    for (const auto& arc_lane_marking_input : config.arc_lane_markings) {
        GroundArcLaneMarkingGenerator generator;
        generator.setinput(arc_lane_marking_input);
        auto points = generator.makegroundarclanemarking();
        ++summary.arc_lane_marking_count;
        summary.arc_lane_marking_point_count += points.size();
        merged_points.insert(merged_points.end(), points.begin(), points.end());
    }

    for (const auto& crosswalk_input : config.crosswalks) {
        GroundCrosswalkGenerator generator;
        generator.setinput(crosswalk_input);
        auto points = generator.makegroundcrosswalks();
        summary.crosswalk_count += crosswalk_input.placements.size();
        summary.crosswalk_point_count += points.size();
        merged_points.insert(merged_points.end(), points.begin(), points.end());
    }

    for (const auto& stop_line_input : config.stop_lines) {
        GroundStopLineGenerator generator;
        generator.setinput(stop_line_input);
        auto points = generator.makegroundstoplines();
        summary.stop_line_count += stop_line_input.placements.size();
        summary.stop_line_point_count += points.size();
        merged_points.insert(merged_points.end(), points.begin(), points.end());
    }

    ApplyLidarSimulation(merged_points, config.lidar_simulation);

    summary.total_point_count = merged_points.size();
    SaveLasFile(merged_points, config.ground_config.las);
    return summary;
}

}  // namespace virtual_ground
