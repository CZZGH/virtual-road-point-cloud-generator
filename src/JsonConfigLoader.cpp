#include "JsonConfigLoader.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cstdint>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace virtual_ground {

namespace {

using nlohmann::json;

std::string PathFor(const std::string& parent, const std::string& key) {
    return parent.empty() ? key : parent + "." + key;
}

const json& RequireKey(const json& object, const std::string& key, const std::string& path) {
    if (!object.is_object()) {
        throw std::runtime_error(path + " must be an object");
    }
    if (!object.contains(key)) {
        throw std::runtime_error("Missing required JSON field: " + PathFor(path, key));
    }
    return object.at(key);
}

const json& RequireObject(const json& object, const std::string& key, const std::string& path) {
    const auto& value = RequireKey(object, key, path);
    if (!value.is_object()) {
        throw std::runtime_error(PathFor(path, key) + " must be an object");
    }
    return value;
}

const json& RequireArray(const json& object, const std::string& key, const std::string& path) {
    const auto& value = RequireKey(object, key, path);
    if (!value.is_array()) {
        throw std::runtime_error(PathFor(path, key) + " must be an array");
    }
    return value;
}

double GetRequiredDouble(const json& object, const std::string& key, const std::string& path) {
    const auto& value = RequireKey(object, key, path);
    if (!value.is_number()) {
        throw std::runtime_error(PathFor(path, key) + " must be a number");
    }
    return value.get<double>();
}

double GetOptionalDouble(const json& object,
                         const std::string& key,
                         double default_value,
                         const std::string& path) {
    if (!object.contains(key)) {
        return default_value;
    }
    const auto& value = object.at(key);
    if (!value.is_number()) {
        throw std::runtime_error(PathFor(path, key) + " must be a number");
    }
    return value.get<double>();
}

std::string GetRequiredString(const json& object, const std::string& key, const std::string& path) {
    const auto& value = RequireKey(object, key, path);
    if (!value.is_string()) {
        throw std::runtime_error(PathFor(path, key) + " must be a string");
    }
    return value.get<std::string>();
}

std::string GetOptionalString(const json& object,
                              const std::string& key,
                              const std::string& default_value,
                              const std::string& path) {
    if (!object.contains(key)) {
        return default_value;
    }
    const auto& value = object.at(key);
    if (!value.is_string()) {
        throw std::runtime_error(PathFor(path, key) + " must be a string");
    }
    return value.get<std::string>();
}

std::uint32_t GetOptionalUInt32(const json& object,
                                const std::string& key,
                                std::uint32_t default_value,
                                const std::string& path) {
    if (!object.contains(key)) {
        return default_value;
    }
    const auto& value = object.at(key);
    if (!value.is_number_unsigned()) {
        throw std::runtime_error(PathFor(path, key) + " must be an unsigned integer");
    }
    return value.get<std::uint32_t>();
}

std::uint8_t GetOptionalUInt8(const json& object,
                              const std::string& key,
                              std::uint8_t default_value,
                              const std::string& path) {
    const auto parsed = GetOptionalUInt32(object, key, default_value, path);
    if (parsed > UINT8_MAX) {
        throw std::runtime_error(PathFor(path, key) + " must be in range 0..255");
    }
    return static_cast<std::uint8_t>(parsed);
}

bool GetOptionalBool(const json& object,
                     const std::string& key,
                     bool default_value,
                     const std::string& path) {
    if (!object.contains(key)) {
        return default_value;
    }
    const auto& value = object.at(key);
    if (!value.is_boolean()) {
        throw std::runtime_error(PathFor(path, key) + " must be a boolean");
    }
    return value.get<bool>();
}

RoadLineType ParseLineType(const std::string& value, const std::string& path) {
    if (value == "solid") {
        return RoadLineType::Solid;
    }
    if (value == "dashed") {
        return RoadLineType::Dashed;
    }
    throw std::runtime_error(path + " must be 'solid' or 'dashed'");
}

RoadArrowType ParseArrowType(const std::string& value, const std::string& path) {
    if (value == "straight") {
        return RoadArrowType::Straight;
    }
    if (value == "left") {
        return RoadArrowType::Left;
    }
    if (value == "right") {
        return RoadArrowType::Right;
    }
    throw std::runtime_error(path + " must be 'straight', 'left', or 'right'");
}

ArrowPlacement ParseArrowPlacement(const json& value, const std::string& path) {
    ArrowPlacement placement;
    placement.center_x_m = GetRequiredDouble(value, "center_x_m", path);
    placement.center_y_m = GetRequiredDouble(value, "center_y_m", path);
    placement.heading_deg = GetOptionalDouble(value, "heading_deg", placement.heading_deg, path);
    return placement;
}

LaneMarkingPlacement ParseLanePlacement(const json& value, const std::string& path) {
    LaneMarkingPlacement placement;
    placement.center_x_m = GetRequiredDouble(value, "center_x_m", path);
    placement.center_y_m = GetRequiredDouble(value, "center_y_m", path);
    placement.heading_deg = GetOptionalDouble(value, "heading_deg", placement.heading_deg, path);
    return placement;
}

CrosswalkPlacement ParseCrosswalkPlacement(const json& value, const std::string& path) {
    CrosswalkPlacement placement;
    placement.center_x_m = GetRequiredDouble(value, "center_x_m", path);
    placement.center_y_m = GetRequiredDouble(value, "center_y_m", path);
    placement.heading_deg = GetOptionalDouble(value, "heading_deg", placement.heading_deg, path);
    return placement;
}

StopLinePlacement ParseStopLinePlacement(const json& value, const std::string& path) {
    StopLinePlacement placement;
    placement.center_x_m = GetRequiredDouble(value, "center_x_m", path);
    placement.center_y_m = GetRequiredDouble(value, "center_y_m", path);
    placement.heading_deg = GetOptionalDouble(value, "heading_deg", placement.heading_deg, path);
    return placement;
}

template <typename Placement, typename Parser>
std::vector<Placement> ParsePlacements(const json& object,
                                       const std::string& path,
                                       Parser parser) {
    std::vector<Placement> placements;
    if (!object.contains("placements")) {
        return placements;
    }
    const auto& array = object.at("placements");
    if (!array.is_array()) {
        throw std::runtime_error(path + ".placements must be an array");
    }
    placements.reserve(array.size());
    for (std::size_t i = 0; i < array.size(); ++i) {
        placements.push_back(parser(array.at(i), path + ".placements[" + std::to_string(i) + "]"));
    }
    return placements;
}

GroundGeneratorInput ParseGroundInput(const json& value, const std::string& path) {
    GroundGeneratorInput input;
    input.mode = GetOptionalString(value, "mode", input.mode, path);
    input.width_m = GetRequiredDouble(value, "width_m", path);
    input.length_m = GetRequiredDouble(value, "length_m", path);
    input.density_points_per_square_meter =
        GetRequiredDouble(value, "density_points_per_square_meter", path);
    input.center_x_m = GetOptionalDouble(value, "center_x_m", input.center_x_m, path);
    input.center_y_m = GetOptionalDouble(value, "center_y_m", input.center_y_m, path);
    input.ground_z_m = GetOptionalDouble(value, "ground_z_m", input.ground_z_m, path);
    input.z_noise_stddev_m = GetOptionalDouble(value, "z_noise_stddev_m", input.z_noise_stddev_m, path);
    input.intensity = GetOptionalUInt8(value, "intensity", input.intensity, path);
    input.classification = GetOptionalUInt8(value, "classification", input.classification, path);
    input.random_seed = GetOptionalUInt32(value, "random_seed", input.random_seed, path);
    return input;
}

void ParseLowLevelArrays(const json& root, LowLevelSceneConfig& config) {
    if (root.contains("arrows")) {
        const auto& array = RequireArray(root, "arrows", "");
        for (std::size_t i = 0; i < array.size(); ++i) {
            const auto path = "arrows[" + std::to_string(i) + "]";
            const auto& value = array.at(i);
            GroundArrowInput input;
            input.length_m = GetRequiredDouble(value, "length_m", path);
            input.width_m = GetRequiredDouble(value, "width_m", path);
            input.density_points_per_square_meter =
                GetRequiredDouble(value, "density_points_per_square_meter", path);
            input.ground_z_m = GetOptionalDouble(value, "ground_z_m", input.ground_z_m, path);
            input.intensity = GetOptionalUInt8(value, "intensity", input.intensity, path);
            input.classification = GetOptionalUInt8(value, "classification", input.classification, path);
            input.placements = ParsePlacements<ArrowPlacement>(value, path, ParseArrowPlacement);
            config.arrows.push_back(input);
        }
    }

    if (root.contains("lane_markings")) {
        const auto& array = RequireArray(root, "lane_markings", "");
        for (std::size_t i = 0; i < array.size(); ++i) {
            const auto path = "lane_markings[" + std::to_string(i) + "]";
            const auto& value = array.at(i);
            GroundLaneMarkingInput input;
            input.length_m = GetRequiredDouble(value, "length_m", path);
            input.width_m = GetRequiredDouble(value, "width_m", path);
            input.density_points_per_square_meter =
                GetRequiredDouble(value, "density_points_per_square_meter", path);
            input.ground_z_m = GetOptionalDouble(value, "ground_z_m", input.ground_z_m, path);
            input.intensity = GetOptionalUInt8(value, "intensity", input.intensity, path);
            input.classification = GetOptionalUInt8(value, "classification", input.classification, path);
            input.placements = ParsePlacements<LaneMarkingPlacement>(value, path, ParseLanePlacement);
            config.lane_markings.push_back(input);
        }
    }

    if (root.contains("arc_lane_markings")) {
        const auto& array = RequireArray(root, "arc_lane_markings", "");
        for (std::size_t i = 0; i < array.size(); ++i) {
            const auto path = "arc_lane_markings[" + std::to_string(i) + "]";
            const auto& value = array.at(i);
            GroundArcLaneMarkingInput input;
            input.center_x_m = GetRequiredDouble(value, "center_x_m", path);
            input.center_y_m = GetRequiredDouble(value, "center_y_m", path);
            input.radius_m = GetRequiredDouble(value, "radius_m", path);
            input.start_angle_deg = GetRequiredDouble(value, "start_angle_deg", path);
            input.end_angle_deg = GetRequiredDouble(value, "end_angle_deg", path);
            input.line_width_m = GetRequiredDouble(value, "line_width_m", path);
            input.density_points_per_square_meter =
                GetRequiredDouble(value, "density_points_per_square_meter", path);
            input.ground_z_m = GetOptionalDouble(value, "ground_z_m", input.ground_z_m, path);
            input.intensity = GetOptionalUInt8(value, "intensity", input.intensity, path);
            input.classification = GetOptionalUInt8(value, "classification", input.classification, path);
            config.arc_lane_markings.push_back(input);
        }
    }

    if (root.contains("crosswalks")) {
        const auto& array = RequireArray(root, "crosswalks", "");
        for (std::size_t i = 0; i < array.size(); ++i) {
            const auto path = "crosswalks[" + std::to_string(i) + "]";
            const auto& value = array.at(i);
            GroundCrosswalkInput input;
            input.length_m = GetRequiredDouble(value, "length_m", path);
            input.width_m = GetRequiredDouble(value, "width_m", path);
            input.stripe_width_m = GetOptionalDouble(value, "stripe_width_m", input.stripe_width_m, path);
            input.stripe_gap_m = GetOptionalDouble(value, "stripe_gap_m", input.stripe_gap_m, path);
            input.density_points_per_square_meter =
                GetRequiredDouble(value, "density_points_per_square_meter", path);
            input.ground_z_m = GetOptionalDouble(value, "ground_z_m", input.ground_z_m, path);
            input.intensity = GetOptionalUInt8(value, "intensity", input.intensity, path);
            input.classification = GetOptionalUInt8(value, "classification", input.classification, path);
            input.placements = ParsePlacements<CrosswalkPlacement>(value, path, ParseCrosswalkPlacement);
            config.crosswalks.push_back(input);
        }
    }

    if (root.contains("stop_lines")) {
        const auto& array = RequireArray(root, "stop_lines", "");
        for (std::size_t i = 0; i < array.size(); ++i) {
            const auto path = "stop_lines[" + std::to_string(i) + "]";
            const auto& value = array.at(i);
            GroundStopLineInput input;
            input.length_m = GetRequiredDouble(value, "length_m", path);
            input.width_m = GetRequiredDouble(value, "width_m", path);
            input.density_points_per_square_meter =
                GetRequiredDouble(value, "density_points_per_square_meter", path);
            input.ground_z_m = GetOptionalDouble(value, "ground_z_m", input.ground_z_m, path);
            input.intensity = GetOptionalUInt8(value, "intensity", input.intensity, path);
            input.classification = GetOptionalUInt8(value, "classification", input.classification, path);
            input.placements = ParsePlacements<StopLinePlacement>(value, path, ParseStopLinePlacement);
            config.stop_lines.push_back(input);
        }
    }
}

LidarSimulationOptions ParseLidarSimulation(const json& value, const std::string& path) {
    LidarSimulationOptions options;
    options.enabled = GetOptionalBool(value, "enabled", options.enabled, path);
    options.xy_noise_stddev_m =
        GetOptionalDouble(value, "xy_noise_stddev_m", options.xy_noise_stddev_m, path);
    options.z_noise_stddev_m =
        GetOptionalDouble(value, "z_noise_stddev_m", options.z_noise_stddev_m, path);
    options.random_seed = GetOptionalUInt32(value, "random_seed", options.random_seed, path);
    return options;
}

RoadLayout ParseRoadLayout(const json& value) {
    const std::string path = "road_layout";
    RoadLayout layout;
    layout.length_m = GetRequiredDouble(value, "length_m", path);
    layout.ground_sampling_interval_m =
        GetRequiredDouble(value, "ground_sampling_interval_m", path);
    layout.ground_z_m = GetOptionalDouble(value, "ground_z_m", layout.ground_z_m, path);
    layout.ground_intensity = GetOptionalUInt8(value, "ground_intensity", layout.ground_intensity, path);
    layout.ground_classification =
        GetOptionalUInt8(value, "ground_classification", layout.ground_classification, path);

    const auto& lanes = RequireArray(value, "lanes", path);
    for (std::size_t i = 0; i < lanes.size(); ++i) {
        const auto lane_path = path + ".lanes[" + std::to_string(i) + "]";
        const auto& lane_value = lanes.at(i);
        RoadLane lane;
        lane.id = GetRequiredString(lane_value, "id", lane_path);
        lane.center_offset_m = GetRequiredDouble(lane_value, "center_offset_m", lane_path);
        lane.width_m = GetRequiredDouble(lane_value, "width_m", lane_path);
        lane.direction = GetOptionalString(lane_value, "direction", lane.direction, lane_path);
        layout.lanes.push_back(lane);
    }

    const auto& boundaries = RequireArray(value, "boundaries", path);
    for (std::size_t i = 0; i < boundaries.size(); ++i) {
        const auto boundary_path = path + ".boundaries[" + std::to_string(i) + "]";
        const auto& boundary_value = boundaries.at(i);
        RoadBoundaryMarking boundary;
        boundary.lateral_offset_m = GetRequiredDouble(boundary_value, "lateral_offset_m", boundary_path);
        boundary.line_type = ParseLineType(
            GetRequiredString(boundary_value, "line_type", boundary_path),
            boundary_path + ".line_type");
        boundary.dash_length_m = GetOptionalDouble(boundary_value, "dash_length_m",
                                                   boundary.dash_length_m, boundary_path);
        boundary.gap_length_m = GetOptionalDouble(boundary_value, "gap_length_m",
                                                  boundary.gap_length_m, boundary_path);
        boundary.line_width_m = GetRequiredDouble(boundary_value, "line_width_m", boundary_path);
        boundary.sampling_interval_m =
            GetRequiredDouble(boundary_value, "sampling_interval_m", boundary_path);
        boundary.intensity = GetOptionalUInt8(boundary_value, "intensity", boundary.intensity, boundary_path);
        boundary.classification =
            GetOptionalUInt8(boundary_value, "classification", boundary.classification, boundary_path);
        layout.boundaries.push_back(boundary);
    }

    if (value.contains("stop_lines")) {
        const auto& array = RequireArray(value, "stop_lines", path);
        for (std::size_t i = 0; i < array.size(); ++i) {
            const auto item_path = path + ".stop_lines[" + std::to_string(i) + "]";
            const auto& item = array.at(i);
            RoadLayoutStopLine stop_line;
            stop_line.s_m = GetRequiredDouble(item, "s_m", item_path);
            stop_line.t_min_m = GetRequiredDouble(item, "t_min_m", item_path);
            stop_line.t_max_m = GetRequiredDouble(item, "t_max_m", item_path);
            stop_line.line_width_m = GetRequiredDouble(item, "line_width_m", item_path);
            stop_line.sampling_interval_m = GetRequiredDouble(item, "sampling_interval_m", item_path);
            stop_line.intensity = GetOptionalUInt8(item, "intensity", stop_line.intensity, item_path);
            stop_line.classification =
                GetOptionalUInt8(item, "classification", stop_line.classification, item_path);
            layout.stop_lines.push_back(stop_line);
        }
    }

    if (value.contains("crosswalks")) {
        const auto& array = RequireArray(value, "crosswalks", path);
        for (std::size_t i = 0; i < array.size(); ++i) {
            const auto item_path = path + ".crosswalks[" + std::to_string(i) + "]";
            const auto& item = array.at(i);
            RoadLayoutCrosswalk crosswalk;
            crosswalk.s_start_m = GetRequiredDouble(item, "s_start_m", item_path);
            crosswalk.s_end_m = GetRequiredDouble(item, "s_end_m", item_path);
            crosswalk.t_min_m = GetRequiredDouble(item, "t_min_m", item_path);
            crosswalk.t_max_m = GetRequiredDouble(item, "t_max_m", item_path);
            crosswalk.stripe_width_m = GetRequiredDouble(item, "stripe_width_m", item_path);
            crosswalk.stripe_gap_m = GetRequiredDouble(item, "stripe_gap_m", item_path);
            crosswalk.sampling_interval_m = GetRequiredDouble(item, "sampling_interval_m", item_path);
            crosswalk.intensity = GetOptionalUInt8(item, "intensity", crosswalk.intensity, item_path);
            crosswalk.classification =
                GetOptionalUInt8(item, "classification", crosswalk.classification, item_path);
            layout.crosswalks.push_back(crosswalk);
        }
    }

    if (value.contains("arrows")) {
        const auto& array = RequireArray(value, "arrows", path);
        for (std::size_t i = 0; i < array.size(); ++i) {
            const auto item_path = path + ".arrows[" + std::to_string(i) + "]";
            const auto& item = array.at(i);
            RoadLayoutArrow arrow;
            arrow.lane_id = GetRequiredString(item, "lane_id", item_path);
            arrow.s_m = GetRequiredDouble(item, "s_m", item_path);
            arrow.arrow_type = ParseArrowType(
                GetRequiredString(item, "arrow_type", item_path),
                item_path + ".arrow_type");
            arrow.length_m = GetRequiredDouble(item, "length_m", item_path);
            arrow.width_m = GetRequiredDouble(item, "width_m", item_path);
            arrow.sampling_interval_m = GetRequiredDouble(item, "sampling_interval_m", item_path);
            arrow.intensity = GetOptionalUInt8(item, "intensity", arrow.intensity, item_path);
            arrow.classification = GetOptionalUInt8(item, "classification", arrow.classification, item_path);
            layout.arrows.push_back(arrow);
        }
    }

    return layout;
}

}  // namespace

bool IsJsonConfigPath(const std::filesystem::path& path) {
    auto extension = path.extension().string();
    std::transform(extension.begin(), extension.end(), extension.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return extension == ".json";
}

GlobalSceneConfig LoadJsonSceneConfig(const std::filesystem::path& path) {
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("Cannot open JSON config file: " + path.string());
    }

    json root;
    try {
        input >> root;
    } catch (const json::parse_error& error) {
        throw std::runtime_error("Invalid JSON config '" + path.string() + "': " + error.what());
    }

    if (!root.is_object()) {
        throw std::runtime_error("JSON config root must be an object");
    }

    GlobalSceneConfig config;
    config.low_level.ground_config.las.output_path =
        GetOptionalString(root, "output_path", config.low_level.ground_config.las.output_path.string(), "");
    config.low_level.ground_config.las.las_scale_m =
        GetOptionalDouble(root, "las_scale_m", config.low_level.ground_config.las.las_scale_m, "");

    if (root.contains("ground")) {
        config.low_level.ground_config.ground =
            ParseGroundInput(RequireObject(root, "ground", ""), "ground");
    }

    if (root.contains("lidar_simulation")) {
        config.low_level.lidar_simulation =
            ParseLidarSimulation(RequireObject(root, "lidar_simulation", ""), "lidar_simulation");
    }

    ParseLowLevelArrays(root, config.low_level);

    if (root.contains("road_layout")) {
        config.road_layout = ParseRoadLayout(RequireObject(root, "road_layout", ""));
    }

    return config;
}

}  // namespace virtual_ground
