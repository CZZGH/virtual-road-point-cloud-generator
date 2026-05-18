#include "GroundPointGenerator.hpp"

#include <algorithm>
#include <cmath>
#include <random>
#include <stdexcept>

namespace virtual_ground {

void GroundPointGenerator::setinput(const GroundGeneratorInput& input) {
    ValidateInput(input);
    input_ = input;
    has_input_ = true;
}

std::vector<GroundPoint> GroundPointGenerator::makegroundpoints() const {
    if (!has_input_) {
        throw std::runtime_error("setinput must be called before makegroundpoints");
    }

    if (input_.mode == "random") {
        return GenerateRandomGround(input_);
    }
    return GenerateGridGround(input_);
}

void GroundPointGenerator::ValidateInput(const GroundGeneratorInput& input) {
    if (input.mode != "grid" && input.mode != "random") {
        throw std::runtime_error("ground mode must be 'grid' or 'random'");
    }
    if (input.width_m <= 0.0) {
        throw std::runtime_error("ground width_m must be > 0");
    }
    if (input.length_m <= 0.0) {
        throw std::runtime_error("ground length_m must be > 0");
    }
    if (input.density_points_per_square_meter <= 0.0) {
        throw std::runtime_error("ground density_points_per_square_meter must be > 0");
    }
    if (input.z_noise_stddev_m < 0.0) {
        throw std::runtime_error("ground z_noise_stddev_m must be >= 0");
    }
}

std::vector<GroundPoint> GroundPointGenerator::GenerateGridGround(const GroundGeneratorInput& input) {
    const double linear_density = std::sqrt(input.density_points_per_square_meter);
    const auto x_count = static_cast<std::size_t>(
        std::max(1.0, std::round(input.width_m * linear_density)));
    const auto y_count = static_cast<std::size_t>(
        std::max(1.0, std::round(input.length_m * linear_density)));

    std::vector<GroundPoint> points;
    points.reserve(x_count * y_count);

    const double min_x = input.center_x_m - input.width_m * 0.5;
    const double min_y = input.center_y_m - input.length_m * 0.5;
    const double step_x = x_count > 1 ? input.width_m / static_cast<double>(x_count - 1) : 0.0;
    const double step_y = y_count > 1 ? input.length_m / static_cast<double>(y_count - 1) : 0.0;

    std::mt19937 rng(input.random_seed);
    std::normal_distribution<double> z_noise(0.0, input.z_noise_stddev_m);

    for (std::size_t yi = 0; yi < y_count; ++yi) {
        for (std::size_t xi = 0; xi < x_count; ++xi) {
            const double x = x_count > 1 ? min_x + static_cast<double>(xi) * step_x : input.center_x_m;
            const double y = y_count > 1 ? min_y + static_cast<double>(yi) * step_y : input.center_y_m;
            const double z = input.ground_z_m +
                             (input.z_noise_stddev_m > 0.0 ? z_noise(rng) : 0.0);
            points.push_back(GroundPoint{x, y, z, input.intensity, input.classification});
        }
    }

    return points;
}

std::vector<GroundPoint> GroundPointGenerator::GenerateRandomGround(const GroundGeneratorInput& input) {
    const double area = input.width_m * input.length_m;
    const auto point_count = static_cast<std::size_t>(
        std::max(1.0, std::round(area * input.density_points_per_square_meter)));

    std::vector<GroundPoint> points;
    points.reserve(point_count);

    std::mt19937 rng(input.random_seed);
    std::uniform_real_distribution<double> x_distribution(
        input.center_x_m - input.width_m * 0.5,
        input.center_x_m + input.width_m * 0.5);
    std::uniform_real_distribution<double> y_distribution(
        input.center_y_m - input.length_m * 0.5,
        input.center_y_m + input.length_m * 0.5);
    std::normal_distribution<double> z_noise(0.0, input.z_noise_stddev_m);

    for (std::size_t i = 0; i < point_count; ++i) {
        const double z = input.ground_z_m +
                         (input.z_noise_stddev_m > 0.0 ? z_noise(rng) : 0.0);
        points.push_back(GroundPoint{
            x_distribution(rng),
            y_distribution(rng),
            z,
            input.intensity,
            input.classification,
        });
    }

    return points;
}

}  // namespace virtual_ground

