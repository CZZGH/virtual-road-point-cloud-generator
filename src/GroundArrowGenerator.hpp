#pragma once

#include "GroundGeneratorInput.hpp"

#include <vector>

namespace virtual_ground {

class GroundArrowGenerator {
public:
    void setinput(const GroundArrowInput& input);
    std::vector<GroundPoint> makegroundarrows() const;

private:
    static void ValidateInput(const GroundArrowInput& input);
    static bool IsInsideArrow(double local_x, double local_y, double length_m, double width_m);
    static GroundPoint TransformPoint(double local_x,
                                      double local_y,
                                      const ArrowPlacement& placement,
                                      const GroundArrowInput& input);

    GroundArrowInput input_{};
    bool has_input_{false};
};

}  // namespace virtual_ground

