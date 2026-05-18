#include "ConfigLoader.hpp"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>

namespace virtual_ground {

namespace {

std::string Trim(const std::string& value) {
    const auto begin = value.find_first_not_of(" \t\r\n");
    if (begin == std::string::npos) {
        return {};
    }
    const auto end = value.find_last_not_of(" \t\r\n");
    return value.substr(begin, end - begin + 1);
}

std::string ToLower(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return value;
}

std::unordered_map<std::string, std::string> LoadKeyValueFile(const std::filesystem::path& path) {
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("Cannot open config file: " + path.string());
    }

    std::unordered_map<std::string, std::string> values;
    std::string line;
    std::size_t line_number = 0;

    while (std::getline(file, line)) {
        ++line_number;

        const auto comment_pos = line.find_first_of("#;");
        if (comment_pos != std::string::npos) {
            line.erase(comment_pos);
        }

        line = Trim(line);
        if (line.empty()) {
            continue;
        }

        const auto equals_pos = line.find('=');
        if (equals_pos == std::string::npos) {
            std::ostringstream message;
            message << "Invalid config line " << line_number << ": missing '='";
            throw std::runtime_error(message.str());
        }

        const auto key = ToLower(Trim(line.substr(0, equals_pos)));
        const auto value = Trim(line.substr(equals_pos + 1));
        if (key.empty()) {
            std::ostringstream message;
            message << "Invalid config line " << line_number << ": empty key";
            throw std::runtime_error(message.str());
        }

        values[key] = value;
    }

    return values;
}

bool HasKey(const std::unordered_map<std::string, std::string>& values, const std::string& key) {
    return values.find(key) != values.end();
}

double ParseDouble(const std::unordered_map<std::string, std::string>& values,
                   const std::string& key,
                   double default_value) {
    const auto iter = values.find(key);
    if (iter == values.end()) {
        return default_value;
    }

    try {
        std::size_t consumed = 0;
        const double parsed = std::stod(iter->second, &consumed);
        if (consumed != iter->second.size()) {
            throw std::invalid_argument("trailing characters");
        }
        return parsed;
    } catch (const std::exception&) {
        throw std::runtime_error("Invalid number for '" + key + "': " + iter->second);
    }
}

double ParseRequiredDouble(const std::unordered_map<std::string, std::string>& values,
                           const std::string& key) {
    if (!HasKey(values, key)) {
        throw std::runtime_error("Missing required config key: " + key);
    }
    return ParseDouble(values, key, 0.0);
}

std::uint32_t ParseUInt32(const std::unordered_map<std::string, std::string>& values,
                          const std::string& key,
                          std::uint32_t default_value) {
    const auto iter = values.find(key);
    if (iter == values.end()) {
        return default_value;
    }

    try {
        std::size_t consumed = 0;
        const auto parsed = std::stoull(iter->second, &consumed);
        if (consumed != iter->second.size() || parsed > UINT32_MAX) {
            throw std::invalid_argument("out of range");
        }
        return static_cast<std::uint32_t>(parsed);
    } catch (const std::exception&) {
        throw std::runtime_error("Invalid unsigned integer for '" + key + "': " + iter->second);
    }
}

std::uint8_t ParseUInt8(const std::unordered_map<std::string, std::string>& values,
                        const std::string& key,
                        std::uint8_t default_value) {
    const auto parsed = ParseUInt32(values, key, default_value);
    if (parsed > UINT8_MAX) {
        throw std::runtime_error("'" + key + "' must be in range 0..255");
    }
    return static_cast<std::uint8_t>(parsed);
}

std::string ParseString(const std::unordered_map<std::string, std::string>& values,
                        const std::string& key,
                        const std::string& default_value) {
    const auto iter = values.find(key);
    return iter == values.end() ? default_value : iter->second;
}

}  // namespace

GroundRunConfig LoadGroundConfig(const std::filesystem::path& path) {
    const auto values = LoadKeyValueFile(path);

    GroundRunConfig config;
    config.las.output_path = ParseString(values, "output_path", config.las.output_path.string());
    config.las.las_scale_m = ParseDouble(values, "las_scale_m", config.las.las_scale_m);

    config.ground.mode = ToLower(ParseString(values, "mode", config.ground.mode));
    config.ground.width_m = ParseDouble(values, "width_m", config.ground.width_m);
    config.ground.length_m = ParseDouble(values, "length_m", config.ground.length_m);
    config.ground.density_points_per_square_meter =
        ParseDouble(values, "density_points_per_square_meter",
                    config.ground.density_points_per_square_meter);
    config.ground.center_x_m = ParseDouble(values, "center_x_m", config.ground.center_x_m);
    config.ground.center_y_m = ParseDouble(values, "center_y_m", config.ground.center_y_m);
    config.ground.ground_z_m = ParseDouble(values, "ground_z_m", config.ground.ground_z_m);
    config.ground.z_noise_stddev_m =
        ParseDouble(values, "z_noise_stddev_m", config.ground.z_noise_stddev_m);
    config.ground.intensity = ParseUInt8(values, "intensity", config.ground.intensity);
    config.ground.classification = ParseUInt8(values, "classification", config.ground.classification);
    config.ground.random_seed = ParseUInt32(values, "random_seed", config.ground.random_seed);

    return config;
}

GroundArrowInput LoadGroundArrowConfig(const std::filesystem::path& path) {
    const auto values = LoadKeyValueFile(path);

    GroundArrowInput input;
    input.length_m = ParseDouble(values, "arrow_length_m", input.length_m);
    input.width_m = ParseDouble(values, "arrow_width_m", input.width_m);
    input.density_points_per_square_meter =
        ParseDouble(values, "density_points_per_square_meter",
                    input.density_points_per_square_meter);
    input.ground_z_m = ParseDouble(values, "ground_z_m", input.ground_z_m);
    input.intensity = ParseUInt8(values, "intensity", input.intensity);
    input.classification = ParseUInt8(values, "classification", input.classification);

    const std::uint32_t arrow_count = ParseUInt32(values, "arrow_count", 0);
    const double default_heading_deg = ParseDouble(values, "heading_deg", 0.0);
    input.placements.reserve(arrow_count);

    for (std::uint32_t i = 0; i < arrow_count; ++i) {
        const std::string prefix = "arrow_" + std::to_string(i) + "_";
        ArrowPlacement placement;
        placement.center_x_m = ParseRequiredDouble(values, prefix + "center_x_m");
        placement.center_y_m = ParseRequiredDouble(values, prefix + "center_y_m");
        placement.heading_deg = ParseDouble(values, prefix + "heading_deg", default_heading_deg);
        input.placements.push_back(placement);
    }

    return input;
}

GroundLaneMarkingInput LoadGroundLaneMarkingConfig(const std::filesystem::path& path) {
    const auto values = LoadKeyValueFile(path);

    GroundLaneMarkingInput input;
    input.length_m = ParseDouble(values, "lane_marking_length_m", input.length_m);
    input.width_m = ParseDouble(values, "lane_marking_width_m", input.width_m);
    input.density_points_per_square_meter =
        ParseDouble(values, "density_points_per_square_meter",
                    input.density_points_per_square_meter);
    input.ground_z_m = ParseDouble(values, "ground_z_m", input.ground_z_m);
    input.intensity = ParseUInt8(values, "intensity", input.intensity);
    input.classification = ParseUInt8(values, "classification", input.classification);

    const std::uint32_t lane_marking_count = ParseUInt32(values, "lane_marking_count", 0);
    const double default_heading_deg = ParseDouble(values, "heading_deg", 0.0);
    input.placements.reserve(lane_marking_count);

    for (std::uint32_t i = 0; i < lane_marking_count; ++i) {
        const std::string prefix = "lane_marking_" + std::to_string(i) + "_";
        LaneMarkingPlacement placement;
        placement.center_x_m = ParseRequiredDouble(values, prefix + "center_x_m");
        placement.center_y_m = ParseRequiredDouble(values, prefix + "center_y_m");
        placement.heading_deg = ParseDouble(values, prefix + "heading_deg", default_heading_deg);
        input.placements.push_back(placement);
    }

    return input;
}

GroundCrosswalkInput LoadGroundCrosswalkConfig(const std::filesystem::path& path) {
    const auto values = LoadKeyValueFile(path);

    GroundCrosswalkInput input;
    input.length_m = ParseDouble(values, "crosswalk_length_m", input.length_m);
    input.width_m = ParseDouble(values, "crosswalk_width_m", input.width_m);
    input.stripe_width_m = ParseDouble(values, "stripe_width_m", input.stripe_width_m);
    input.stripe_gap_m = ParseDouble(values, "stripe_gap_m", input.stripe_gap_m);
    input.density_points_per_square_meter =
        ParseDouble(values, "density_points_per_square_meter",
                    input.density_points_per_square_meter);
    input.ground_z_m = ParseDouble(values, "ground_z_m", input.ground_z_m);
    input.intensity = ParseUInt8(values, "intensity", input.intensity);
    input.classification = ParseUInt8(values, "classification", input.classification);

    const std::uint32_t crosswalk_count = ParseUInt32(values, "crosswalk_count", 0);
    const double default_heading_deg = ParseDouble(values, "heading_deg", 0.0);
    input.placements.reserve(crosswalk_count);

    for (std::uint32_t i = 0; i < crosswalk_count; ++i) {
        const std::string prefix = "crosswalk_" + std::to_string(i) + "_";
        CrosswalkPlacement placement;
        placement.center_x_m = ParseRequiredDouble(values, prefix + "center_x_m");
        placement.center_y_m = ParseRequiredDouble(values, prefix + "center_y_m");
        placement.heading_deg = ParseDouble(values, prefix + "heading_deg", default_heading_deg);
        input.placements.push_back(placement);
    }

    return input;
}

GroundStopLineInput LoadGroundStopLineConfig(const std::filesystem::path& path) {
    const auto values = LoadKeyValueFile(path);

    GroundStopLineInput input;
    input.length_m = ParseDouble(values, "stop_line_length_m", input.length_m);
    input.width_m = ParseDouble(values, "stop_line_width_m", input.width_m);
    input.density_points_per_square_meter =
        ParseDouble(values, "density_points_per_square_meter",
                    input.density_points_per_square_meter);
    input.ground_z_m = ParseDouble(values, "ground_z_m", input.ground_z_m);
    input.intensity = ParseUInt8(values, "intensity", input.intensity);
    input.classification = ParseUInt8(values, "classification", input.classification);

    const std::uint32_t stop_line_count = ParseUInt32(values, "stop_line_count", 0);
    const double default_heading_deg = ParseDouble(values, "heading_deg", 0.0);
    input.placements.reserve(stop_line_count);

    for (std::uint32_t i = 0; i < stop_line_count; ++i) {
        const std::string prefix = "stop_line_" + std::to_string(i) + "_";
        StopLinePlacement placement;
        placement.center_x_m = ParseRequiredDouble(values, prefix + "center_x_m");
        placement.center_y_m = ParseRequiredDouble(values, prefix + "center_y_m");
        placement.heading_deg = ParseDouble(values, prefix + "heading_deg", default_heading_deg);
        input.placements.push_back(placement);
    }

    return input;
}

}  // namespace virtual_ground
