#include "ConfigLoader.hpp"
#include "JsonConfigLoader.hpp"
#include "RoadLayoutInterpreter.hpp"
#include "SceneGenerator.hpp"

#include <exception>
#include <filesystem>
#include <iostream>
#include <string>

namespace {

virtual_ground::LowLevelSceneConfig LoadLegacyIniSceneConfig(
    const std::filesystem::path& ground_config_path,
    const std::filesystem::path& arrow_config_path,
    const std::filesystem::path& lane_marking_config_path,
    const std::filesystem::path& crosswalk_config_path,
    const std::filesystem::path& stop_line_config_path) {
    virtual_ground::LowLevelSceneConfig config;
    config.ground_config = virtual_ground::LoadGroundConfig(ground_config_path);
    config.arrows.push_back(virtual_ground::LoadGroundArrowConfig(arrow_config_path));
    config.lane_markings.push_back(
        virtual_ground::LoadGroundLaneMarkingConfig(lane_marking_config_path));
    config.crosswalks.push_back(virtual_ground::LoadGroundCrosswalkConfig(crosswalk_config_path));
    config.stop_lines.push_back(virtual_ground::LoadGroundStopLineConfig(stop_line_config_path));
    return config;
}

void PrintSummary(const virtual_ground::SceneGenerationSummary& summary,
                  const std::string& mode_name,
                  const std::filesystem::path& primary_config_path) {
    std::cout << "Generated ground LAS cloud with road markings\n"
              << "  mode: " << mode_name << '\n'
              << "  primary config: " << primary_config_path.string() << '\n'
              << "  output: " << summary.output_path.string() << '\n'
              << "  ground points: " << summary.ground_point_count << '\n'
              << "  arrow count: " << summary.arrow_count << '\n'
              << "  arrow points: " << summary.arrow_point_count << '\n'
              << "  lane marking count: " << summary.lane_marking_count << '\n'
              << "  lane marking points: " << summary.lane_marking_point_count << '\n'
              << "  arc lane marking count: " << summary.arc_lane_marking_count << '\n'
              << "  arc lane marking points: " << summary.arc_lane_marking_point_count << '\n'
              << "  crosswalk count: " << summary.crosswalk_count << '\n'
              << "  crosswalk points: " << summary.crosswalk_point_count << '\n'
              << "  stop line count: " << summary.stop_line_count << '\n'
              << "  stop line points: " << summary.stop_line_point_count << '\n'
              << "  total points: " << summary.total_point_count << '\n';
}

}  // namespace

int main(int argc, char** argv) {
    const std::filesystem::path ground_config_path =
        argc > 1 ? argv[1] : "config/ground_config.ini";
    const std::filesystem::path arrow_config_path =
        argc > 2 ? argv[2] : "config/ground_arrow_config.ini";
    const std::filesystem::path lane_marking_config_path =
        argc > 3 ? argv[3] : "config/ground_lane_marking_config.ini";
    const std::filesystem::path crosswalk_config_path =
        argc > 4 ? argv[4] : "config/ground_crosswalk_config.ini";
    const std::filesystem::path stop_line_config_path =
        argc > 5 ? argv[5] : "config/ground_stop_line_config.ini";

    try {
        virtual_ground::LowLevelSceneConfig scene_config;
        std::string mode_name;

        if (virtual_ground::IsJsonConfigPath(ground_config_path)) {
            const auto json_config = virtual_ground::LoadJsonSceneConfig(ground_config_path);
            if (json_config.road_layout.has_value()) {
                scene_config = virtual_ground::InterpretRoadLayout(
                    virtual_ground::RoadLayoutConfig{
                        json_config.low_level.ground_config.las,
                        json_config.road_layout.value(),
                    });
                scene_config.lidar_simulation = json_config.low_level.lidar_simulation;
                mode_name = "road_layout_json";
            } else {
                scene_config = json_config.low_level;
                mode_name = "low_level_json";
            }
        } else {
            scene_config = LoadLegacyIniSceneConfig(ground_config_path,
                                                    arrow_config_path,
                                                    lane_marking_config_path,
                                                    crosswalk_config_path,
                                                    stop_line_config_path);
            mode_name = "legacy_ini";
        }

        const auto summary = virtual_ground::GenerateScene(scene_config);
        PrintSummary(summary, mode_name, ground_config_path);
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }

    return 0;
}
