#include "RoadLayoutInterpreter.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <string>
#include <unordered_map>

namespace virtual_ground {

namespace {

double DensityFromSamplingInterval(double sampling_interval_m, const char* field_name) {
    if (sampling_interval_m <= 0.0) {
        throw std::runtime_error(std::string(field_name) + " must be > 0");
    }
    return 1.0 / (sampling_interval_m * sampling_interval_m);
}

double ArrowHeadingDeg(RoadArrowType type) {
    switch (type) {
        case RoadArrowType::Straight:
            return 0.0;
        case RoadArrowType::Left:
            return 45.0;
        case RoadArrowType::Right:
            return -45.0;
    }
    throw std::runtime_error("Unsupported arrow type");
}

void ExpandRange(double& min_t, double& max_t, double value_min, double value_max) {
    min_t = std::min(min_t, value_min);
    max_t = std::max(max_t, value_max);
}

}  // namespace

LowLevelSceneConfig InterpretRoadLayout(const RoadLayoutConfig& config) {
    const auto& layout = config.layout;
    if (layout.length_m <= 0.0) {
        throw std::runtime_error("road_layout.length_m must be > 0");
    }
    if (layout.lanes.empty()) {
        throw std::runtime_error("road_layout.lanes must not be empty");
    }

    double min_t = std::numeric_limits<double>::max();
    double max_t = std::numeric_limits<double>::lowest();
    std::unordered_map<std::string, RoadLane> lanes_by_id;

    for (const auto& lane : layout.lanes) {
        if (lane.id.empty()) {
            throw std::runtime_error("road_layout.lanes[].id must not be empty");
        }
        if (lane.width_m <= 0.0) {
            throw std::runtime_error("road_layout.lanes['" + lane.id + "'].width_m must be > 0");
        }
        if (lane.direction != "forward") {
            throw std::runtime_error("Only forward lane direction is currently supported: " + lane.id);
        }
        if (!lanes_by_id.emplace(lane.id, lane).second) {
            throw std::runtime_error("Duplicate lane id in road_layout: " + lane.id);
        }

        const double half_width = lane.width_m * 0.5;
        ExpandRange(min_t, max_t, lane.center_offset_m - half_width, lane.center_offset_m + half_width);
    }

    for (const auto& boundary : layout.boundaries) {
        const double half_width = boundary.line_width_m * 0.5;
        ExpandRange(min_t, max_t, boundary.lateral_offset_m - half_width,
                    boundary.lateral_offset_m + half_width);
    }
    for (const auto& stop_line : layout.stop_lines) {
        ExpandRange(min_t, max_t, stop_line.t_min_m, stop_line.t_max_m);
    }
    for (const auto& crosswalk : layout.crosswalks) {
        ExpandRange(min_t, max_t, crosswalk.t_min_m, crosswalk.t_max_m);
    }

    LowLevelSceneConfig result;
    result.ground_config.las = config.las;
    result.ground_config.ground.mode = "grid";
    result.ground_config.ground.width_m = layout.length_m;
    result.ground_config.ground.length_m = max_t - min_t;
    result.ground_config.ground.center_x_m = layout.length_m * 0.5;
    result.ground_config.ground.center_y_m = (min_t + max_t) * 0.5;
    result.ground_config.ground.ground_z_m = layout.ground_z_m;
    result.ground_config.ground.density_points_per_square_meter =
        DensityFromSamplingInterval(layout.ground_sampling_interval_m,
                                    "road_layout.ground_sampling_interval_m");
    result.ground_config.ground.intensity = layout.ground_intensity;
    result.ground_config.ground.classification = layout.ground_classification;

    for (const auto& boundary : layout.boundaries) {
        if (boundary.line_width_m <= 0.0) {
            throw std::runtime_error("boundary line_width_m must be > 0");
        }

        GroundLaneMarkingInput marking;
        marking.length_m = layout.length_m;
        marking.width_m = boundary.line_width_m;
        marking.density_points_per_square_meter =
            DensityFromSamplingInterval(boundary.sampling_interval_m, "boundary.sampling_interval_m");
        marking.ground_z_m = layout.ground_z_m;
        marking.intensity = boundary.intensity;
        marking.classification = boundary.classification;

        if (boundary.line_type == RoadLineType::Solid) {
            marking.placements.push_back({layout.length_m * 0.5, boundary.lateral_offset_m, 0.0});
        } else {
            if (boundary.dash_length_m <= 0.0 || boundary.gap_length_m < 0.0) {
                throw std::runtime_error("dashed boundary requires dash_length_m > 0 and gap_length_m >= 0");
            }
            marking.length_m = boundary.dash_length_m;
            const double period = boundary.dash_length_m + boundary.gap_length_m;
            for (double s = 0.0; s + boundary.dash_length_m <= layout.length_m; s += period) {
                marking.placements.push_back(
                    {s + boundary.dash_length_m * 0.5, boundary.lateral_offset_m, 0.0});
            }
        }

        if (!marking.placements.empty()) {
            result.lane_markings.push_back(marking);
        }
    }

    for (const auto& stop_line : layout.stop_lines) {
        if (stop_line.t_max_m <= stop_line.t_min_m) {
            throw std::runtime_error("stop line t_max_m must be greater than t_min_m");
        }
        GroundStopLineInput input;
        input.length_m = stop_line.t_max_m - stop_line.t_min_m;
        input.width_m = stop_line.line_width_m;
        input.density_points_per_square_meter =
            DensityFromSamplingInterval(stop_line.sampling_interval_m, "stop_line.sampling_interval_m");
        input.ground_z_m = layout.ground_z_m;
        input.intensity = stop_line.intensity;
        input.classification = stop_line.classification;
        input.placements.push_back({stop_line.s_m, (stop_line.t_min_m + stop_line.t_max_m) * 0.5, 90.0});
        result.stop_lines.push_back(input);
    }

    for (const auto& crosswalk : layout.crosswalks) {
        if (crosswalk.s_end_m <= crosswalk.s_start_m) {
            throw std::runtime_error("crosswalk s_end_m must be greater than s_start_m");
        }
        if (crosswalk.t_max_m <= crosswalk.t_min_m) {
            throw std::runtime_error("crosswalk t_max_m must be greater than t_min_m");
        }
        GroundCrosswalkInput input;
        input.length_m = crosswalk.s_end_m - crosswalk.s_start_m;
        input.width_m = crosswalk.t_max_m - crosswalk.t_min_m;
        input.stripe_width_m = crosswalk.stripe_width_m;
        input.stripe_gap_m = crosswalk.stripe_gap_m;
        input.density_points_per_square_meter =
            DensityFromSamplingInterval(crosswalk.sampling_interval_m, "crosswalk.sampling_interval_m");
        input.ground_z_m = layout.ground_z_m;
        input.intensity = crosswalk.intensity;
        input.classification = crosswalk.classification;
        input.placements.push_back({(crosswalk.s_start_m + crosswalk.s_end_m) * 0.5,
                                    (crosswalk.t_min_m + crosswalk.t_max_m) * 0.5,
                                    0.0});
        result.crosswalks.push_back(input);
    }

    for (const auto& arrow : layout.arrows) {
        const auto lane_iter = lanes_by_id.find(arrow.lane_id);
        if (lane_iter == lanes_by_id.end()) {
            throw std::runtime_error("arrow references unknown lane_id: " + arrow.lane_id);
        }
        GroundArrowInput input;
        input.length_m = arrow.length_m;
        input.width_m = arrow.width_m;
        input.density_points_per_square_meter =
            DensityFromSamplingInterval(arrow.sampling_interval_m, "arrow.sampling_interval_m");
        input.ground_z_m = layout.ground_z_m;
        input.intensity = arrow.intensity;
        input.classification = arrow.classification;
        input.placements.push_back({arrow.s_m, lane_iter->second.center_offset_m, ArrowHeadingDeg(arrow.arrow_type)});
        result.arrows.push_back(input);
    }

    return result;
}

}  // namespace virtual_ground
