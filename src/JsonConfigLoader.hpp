#pragma once

#include "road_layout.h"

#include <filesystem>

namespace virtual_ground {

bool IsJsonConfigPath(const std::filesystem::path& path);
GlobalSceneConfig LoadJsonSceneConfig(const std::filesystem::path& path);

}  // namespace virtual_ground

