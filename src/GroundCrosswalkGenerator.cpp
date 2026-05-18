#include "GroundCrosswalkGenerator.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace virtual_ground {

namespace {

constexpr double kPi = 3.14159265358979323846;

}  // namespace

void GroundCrosswalkGenerator::setinput(const GroundCrosswalkInput& input) {
    ValidateInput(input);
    input_ = input;
    has_input_ = true;
}

std::vector<GroundPoint> GroundCrosswalkGenerator::makegroundcrosswalks() const {
    if (!has_input_) {
        throw std::runtime_error("setinput must be called before makegroundcrosswalks");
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
                if (IsInsideStripe(local_y, input_)) {
                    points.push_back(TransformPoint(local_x, local_y, placement, input_));
                }
            }
        }
    }

    return points;
}

void GroundCrosswalkGenerator::ValidateInput(const GroundCrosswalkInput& input) {
    if (input.length_m <= 0.0) {
        throw std::runtime_error("crosswalk length_m must be > 0");
    }
    if (input.width_m <= 0.0) {
        throw std::runtime_error("crosswalk width_m must be > 0");
    }
    if (input.stripe_width_m <= 0.0) {
        throw std::runtime_error("crosswalk stripe_width_m must be > 0");
    }
    if (input.stripe_gap_m < 0.0) {
        throw std::runtime_error("crosswalk stripe_gap_m must be >= 0");
    }
    if (input.density_points_per_square_meter <= 0.0) {
        throw std::runtime_error("crosswalk density_points_per_square_meter must be > 0");
    }
    if (input.placements.empty()) {
        throw std::runtime_error("crosswalk_count must be > 0");
    }
}

bool GroundCrosswalkGenerator::IsInsideStripe(double local_y, const GroundCrosswalkInput& input) {
    const double normalized_y = local_y + input.width_m * 0.5;
    const double period = input.stripe_width_m + input.stripe_gap_m;
    if (period <= 0.0) {
        return true;
    }

    const double position_in_period = std::fmod(normalized_y, period);
    return position_in_period <= input.stripe_width_m;
}

GroundPoint GroundCrosswalkGenerator::TransformPoint(double local_x,
                                                     double local_y,
                                                     const CrosswalkPlacement& placement,
                                                     const GroundCrosswalkInput& input) {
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
