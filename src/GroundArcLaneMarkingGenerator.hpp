#pragma once

#include "GroundGeneratorInput.hpp"

#include <vector>

namespace virtual_ground {

class GroundArcLaneMarkingGenerator {
public:
    void setinput(const GroundArcLaneMarkingInput& input);
    std::vector<GroundPoint> makegroundarclanemarking() const;

private:
    static void ValidateInput(const GroundArcLaneMarkingInput& input);

    GroundArcLaneMarkingInput input_{};
    bool has_input_{false};
};

}  // namespace virtual_ground

