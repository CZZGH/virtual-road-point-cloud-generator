#pragma once

#include "GroundGeneratorInput.hpp"

#include <vector>

namespace virtual_ground {

void SaveLasFile(const std::vector<GroundPoint>& points, const LasSaveOptions& options);

}  // namespace virtual_ground

