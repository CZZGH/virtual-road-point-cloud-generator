#pragma once

#include "GroundGeneratorInput.hpp"

#include <vector>

namespace virtual_ground {

class GroundCrosswalkGenerator {
public:
    void setinput(const GroundCrosswalkInput& input);
    std::vector<GroundPoint> makegroundcrosswalks() const;

private:
    static void ValidateInput(const GroundCrosswalkInput& input);
    static bool IsInsideStripe(double local_y, const GroundCrosswalkInput& input);
    static GroundPoint TransformPoint(double local_x,
                                      double local_y,
                                      const CrosswalkPlacement& placement,
                                      const GroundCrosswalkInput& input);

    GroundCrosswalkInput input_{};
    bool has_input_{false};
};

}  // namespace virtual_ground
