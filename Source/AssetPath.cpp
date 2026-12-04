#include "AssetPath.h"
#include <SDL.h>
#include <filesystem>
#include <memory>

std::string AssetPath(const std::string& relativePath)
{
    static const auto root = [] {
        std::unique_ptr<char, decltype(&SDL_free)> base(SDL_GetBasePath(), SDL_free);
        return base ? std::filesystem::path(base.get()) / "Assets" : std::filesystem::path();
    }();

    return (root / relativePath).string();
}
