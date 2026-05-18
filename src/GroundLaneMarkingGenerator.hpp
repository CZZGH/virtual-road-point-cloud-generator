#pragma once

#include "GroundGeneratorInput.hpp"

#include <vector>

namespace virtual_ground {

class GroundLaneMarkingGenerator {
public:
    void setinput(const GroundLaneMarkingInput& input);
    std::vector<GroundPoint> makegroundlanemarkings() const;

private:
    static void ValidateInput(const GroundLaneMarkingInput& input);
    static GroundPoint TransformPoint(double local_x,
                                      double local_y,
                                      const LaneMarkingPlacement& placement,
                                      const GroundLaneMarkingInput& input);

    GroundLaneMarkingInput input_{};
    bool has_input_{false};
};

}  // namespace virtual_ground

