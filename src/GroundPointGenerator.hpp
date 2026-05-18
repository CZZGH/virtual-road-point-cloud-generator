#pragma once

#include "GroundGeneratorInput.hpp"

#include <vector>

namespace virtual_ground {

class GroundPointGenerator {
public:
    void setinput(const GroundGeneratorInput& input);
    std::vector<GroundPoint> makegroundpoints() const;

private:
    static void ValidateInput(const GroundGeneratorInput& input);
    static std::vector<GroundPoint> GenerateGridGround(const GroundGeneratorInput& input);
    static std::vector<GroundPoint> GenerateRandomGround(const GroundGeneratorInput& input);

    GroundGeneratorInput input_{};
    bool has_input_{false};
};

}  // namespace virtual_ground

