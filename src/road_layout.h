#pragma once

#include "GroundGeneratorInput.hpp"

#include <cstdint>
#include <string>
#include <optional>
#include <vector>

namespace virtual_ground {

enum class RoadLineType {
    Solid,
    Dashed,
};

enum class RoadArrowType {
    Straight,
    Left,
    Right,
};

struct RoadLane {
    std::string id;
    double center_offset_m{0.0};
    double width_m{3.5};
    std::string direction{"forward"};
};

struct RoadBoundaryMarking {
    double lateral_offset_m{0.0};
    RoadLineType line_type{RoadLineType::Solid};
    double dash_length_m{2.0};
    double gap_length_m{4.0};
    double line_width_m{0.15};
    double sampling_interval_m{0.05};
    std::uint8_t intensity{230};
    std::uint8_t classification{65};
};

struct RoadLayoutStopLine {
    double s_m{0.0};
    double t_min_m{0.0};
    double t_max_m{0.0};
    double line_width_m{0.35};
    double sampling_interval_m{0.05};
    std::uint8_t intensity{245};
    std::uint8_t classification{67};
};

struct RoadLayoutCrosswalk {
    double s_start_m{0.0};
    double s_end_m{0.0};
    double t_min_m{0.0};
    double t_max_m{0.0};
    double stripe_width_m{0.4};
    double stripe_gap_m{0.4};
    double sampling_interval_m{0.05};
    std::uint8_t intensity{240};
    std::uint8_t classification{66};
};

struct RoadLayoutArrow {
    std::string lane_id;
    double s_m{0.0};
    RoadArrowType arrow_type{RoadArrowType::Straight};
    double length_m{6.0};
    double width_m{2.0};
    double sampling_interval_m{0.05};
    std::uint8_t intensity{255};
    std::uint8_t classification{64};
};

struct RoadLayout {
    double length_m{100.0};
    double ground_sampling_interval_m{0.2};
    double ground_z_m{0.0};
    std::uint8_t ground_intensity{100};
    std::uint8_t ground_classification{2};
    std::vector<RoadLane> lanes;
    std::vector<RoadBoundaryMarking> boundaries;
    std::vector<RoadLayoutStopLine> stop_lines;
    std::vector<RoadLayoutCrosswalk> crosswalks;
    std::vector<RoadLayoutArrow> arrows;
};

struct RoadLayoutConfig {
    LasSaveOptions las;
    RoadLayout layout;
};

struct GlobalSceneConfig {
    LowLevelSceneConfig low_level;
    std::optional<RoadLayout> road_layout;
};

}  // namespace virtual_ground
