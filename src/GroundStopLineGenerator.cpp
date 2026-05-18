#include "GroundStopLineGenerator.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace virtual_ground {

namespace {

constexpr double kPi = 3.14159265358979323846;

}  // namespace

void GroundStopLineGenerator::setinput(const GroundStopLineInput& input) {
    ValidateInput(input);
    input_ = input;
    has_input_ = true;
}

std::vector<GroundPoint> GroundStopLineGenerator::makegroundstoplines() const {
    if (!has_input_) {
        throw std::runtime_error("setinput must be called before makegroundstoplines");
    }

    const double linear_density = std::sqrt(input_.density_points_per_square_meter);
    const auto x_count = static_cast<std::size_t>(
        std::max(1.0, std::round(input_.length_m * linear_density)));
    const auto y_count = static_cast<std::size_t>(
        std::max(1.0, std::round(input_.width_m * linear_density)));
    const double min_x = -input_.length_m * 0.5;
    const double min_y = -input_.width_m * 0.5;
    const double step_x = x_count > 1 ? input_.length_m / static_cast<double>(x_count - 1) : 0.0;
    const double step_y = y_count > 1 ? input_.width_m / static_cast<double>(y_count - 1) : 0.0;

    std::vector<GroundPoint> points;
    points.reserve(input_.placements.size() * x_count * y_count);

    for (const auto& placement : input_.placements) {
        for (std::size_t yi = 0; yi < y_count; ++yi) {
            for (std::size_t xi = 0; xi < x_count; ++xi) {
                const double local_x = x_count > 1 ? min_x + static_cast<double>(xi) * step_x : 0.0;
                const double local_y = y_count > 1 ? min_y + static_cast<double>(yi) * step_y : 0.0;
                points.push_back(TransformPoint(local_x, local_y, placement, input_));
            }
        }
    }

    return points;
}

void GroundStopLineGenerator::ValidateInput(const GroundStopLineInput& input) {
    if (input.length_m <= 0.0) {
        throw std::runtime_error("stop line length_m must be > 0");
    }
    if (input.width_m <= 0.0) {
        throw std::runtime_error("stop line width_m must be > 0");
    }
    if (input.density_points_per_square_meter <= 0.0) {
        throw std::runtime_error("stop line density_points_per_square_meter must be > 0");
    }
    if (input.placements.empty()) {
        throw std::runtime_error("stop_line_count must be > 0");
    }
}

GroundPoint GroundStopLineGenerator::TransformPoint(double local_x,
                                                    double local_y,
                                                    const StopLinePlacement& placement,
                                                    const GroundStopLineInput& input) {
    const double heading_rad = placement.heading_deg * kPi / 180.0;
    const double cos_heading = std::cos(heading_rad);
    const double sin_heading = std::sin(heading_rad);
    const double world_x = placement.center_x_m + local_x * cos_heading - local_y * sin_heading;
    const double world_y = placement.center_y_m + local_x * sin_heading + local_y * cos_heading;

    return GroundPoint{
        world_x,
        world_y,
        input.ground_z_m,
        input.intensity,
        input.classification,
    };
}

}  // namespace virtual_ground

