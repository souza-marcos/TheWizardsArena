#pragma once

#include <string>

// Resolve a path relative to the Assets directory beside the executable.
std::string AssetPath(const std::string& relativePath);
