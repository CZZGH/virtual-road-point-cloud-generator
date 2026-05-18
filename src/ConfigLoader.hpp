#pragma once

#include "GroundGeneratorInput.hpp"

#include <filesystem>

namespace virtual_ground {

GroundRunConfig LoadGroundConfig(const std::filesystem::path& path);
GroundArrowInput LoadGroundArrowConfig(const std::filesystem::path& path);
GroundLaneMarkingInput LoadGroundLaneMarkingConfig(const std::filesystem::path& path);
GroundCrosswalkInput LoadGroundCrosswalkConfig(const std::filesystem::path& path);
GroundStopLineInput LoadGroundStopLineConfig(const std::filesystem::path& path);

}  // namespace virtual_ground
