#include "GroundArcLaneMarkingGenerator.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace virtual_ground {

namespace {

constexpr double kPi = 3.14159265358979323846;

double ToRadians(double degrees) {
    return degrees * kPi / 180.0;
}

}  // namespace

void GroundArcLaneMarkingGenerator::setinput(const GroundArcLaneMarkingInput& input) {
    ValidateInput(input);
    input_ = input;
    has_input_ = true;
}

std::vector<GroundPoint> GroundArcLaneMarkingGenerator::makegroundarclanemarking() const {
    if (!has_input_) {
        throw std::runtime_error("setinput must be called before makegroundarclanemarking");
    }

    const double start_rad = ToRadians(input_.start_angle_deg);
    const double end_rad = ToRadians(input_.end_angle_deg);
    const double delta_rad = end_rad - start_rad;
    const double arc_length = input_.radius_m * std::abs(delta_rad);
    const double linear_density = std::sqrt(input_.density_points_per_square_meter);
    const auto radial_count = static_cast<std::size_t>(
        std::max(1.0, std::round(input_.line_width_m * linear_density)));
    const auto angle_count = static_cast<std::size_t>(
        std::max(1.0, std::round(arc_length * linear_density)));
    const double min_radius = input_.radius_m - input_.line_width_m * 0.5;
    const double radial_step =
        radial_count > 1 ? input_.line_width_m / static_cast<double>(radial_count - 1) : 0.0;
    const double angle_step =
        angle_count > 1 ? delta_rad / static_cast<double>(angle_count - 1) : 0.0;

    std::vector<GroundPoint> points;
    points.reserve(radial_count * angle_count);

    for (std::size_t ri = 0; ri < radial_count; ++ri) {
        const double radius = radial_count > 1 ? min_radius + static_cast<double>(ri) * radial_step
                                               : input_.radius_m;
        for (std::size_t ai = 0; ai < angle_count; ++ai) {
            const double angle = angle_count > 1 ? start_rad + static_cast<double>(ai) * angle_step
                                                 : start_rad;
            points.push_back(GroundPoint{
                input_.center_x_m + radius * std::cos(angle),
                input_.center_y_m + radius * std::sin(angle),
                input_.ground_z_m,
                input_.intensity,
                input_.classification,
            });
        }
    }

    return points;
}

void GroundArcLaneMarkingGenerator::ValidateInput(const GroundArcLaneMarkingInput& input) {
    if (input.radius_m <= 0.0) {
        throw std::runtime_error("arc lane marking radius_m must be > 0");
    }
    if (input.line_width_m <= 0.0) {
        throw std::runtime_error("arc lane marking line_width_m must be > 0");
    }
    if (input.line_width_m >= input.radius_m * 2.0) {
        throw std::runtime_error("arc lane marking line_width_m is too large for radius_m");
    }
    if (input.density_points_per_square_meter <= 0.0) {
        throw std::runtime_error("arc lane marking density_points_per_square_meter must be > 0");
    }
    if (input.start_angle_deg == input.end_angle_deg) {
        throw std::runtime_error("arc lane marking start_angle_deg and end_angle_deg must differ");
    }
}

}  // namespace virtual_ground

