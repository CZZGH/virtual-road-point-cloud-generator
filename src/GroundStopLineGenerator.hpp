#pragma once

#include "GroundGeneratorInput.hpp"

#include <vector>

namespace virtual_ground {

class GroundStopLineGenerator {
public:
    void setinput(const GroundStopLineInput& input);
    std::vector<GroundPoint> makegroundstoplines() const;

private:
    static void ValidateInput(const GroundStopLineInput& input);
    static GroundPoint TransformPoint(double local_x,
                                      double local_y,
                                      const StopLinePlacement& placement,
                                      const GroundStopLineInput& input);

    GroundStopLineInput input_{};
    bool has_input_{false};
};

}  // namespace virtual_ground

