//
// Created by Lucas N. Ferreira on 28/09/23.
//

#include "DrawAnimatedComponent.h"
#include "../../Actors/Actor.h"
#include "../../Game.h"
#include "../../AssetPath.h"
#include "../../Json.h"
#include <fstream>

DrawAnimatedComponent::DrawAnimatedComponent(class Actor* owner, const std::string &spriteSheetPath, const std::string &spriteSheetData, int drawOrder)
        :DrawSpriteComponent(owner, spriteSheetPath, 0, 0, drawOrder)
{
    const auto path = AssetPath(spriteSheetData);
    try {
        LoadSpriteSheet(path);
    } catch (const nlohmann::json::exception& e) {
        SDL_Log("Failed to load sprite frames %s: %s", path.c_str(), e.what());
        mSpriteSheetData.clear();
    }
}

void DrawAnimatedComponent::LoadSpriteSheet(const std::string& dataPath)
{
    // Load sprite sheet data
    std::ifstream spriteSheetFile(dataPath);
    nlohmann::json spriteSheetData = nlohmann::json::parse(spriteSheetFile);

    const auto& frames = spriteSheetData.at("frames");
    mSpriteSheetData.reserve(frames.size());
    for (size_t i = 0; i < frames.size(); ++i) {
        // Some exports store frame indices as object keys.
        const auto& frame = (frames.is_array() ? frames.at(i) : frames.at(std::to_string(i))).at("frame");
        mSpriteSheetData.push_back({
            frame.at("x").get<int>(),
            frame.at("y").get<int>(),
            frame.at("w").get<int>(),
            frame.at("h").get<int>()
        });
    }
}

void DrawAnimatedComponent::Draw(SDL_Renderer* renderer, const Vector3 &modColor)
{
    if (!mSpriteSheetSurface || mSpriteSheetData.empty())
        return;
    int spriteIdx = mAnimations[mAnimName][static_cast<int>(mAnimTimer)];
    if (spriteIdx < 0 || static_cast<size_t>(spriteIdx) >= mSpriteSheetData.size())
        return;
    const SDL_Rect* srcRect = &mSpriteSheetData[spriteIdx];

    SDL_Rect dstRect = {
            static_cast<int>(mOwner->GetPosition().x - mOwner->GetGame()->GetCameraPos().x),
            static_cast<int>(mOwner->GetPosition().y - mOwner->GetGame()->GetCameraPos().y),
            (int) (srcRect->w*SIZE_MULTIPLIER),
            (int) (srcRect->h*SIZE_MULTIPLIER),
    };

    SDL_RendererFlip flip = SDL_FLIP_NONE;
    auto rotation = mOwner->GetRotation();
    if (mOwner->GetRotation() == Math::Pi) {
        flip = SDL_FLIP_HORIZONTAL;
        rotation = 0;
    }

    SDL_SetTextureBlendMode(mSpriteSheetSurface, SDL_BLENDMODE_BLEND);
    SDL_SetTextureColorMod(mSpriteSheetSurface,
                           static_cast<Uint8>(modColor.x),
                           static_cast<Uint8>(modColor.y),
                           static_cast<Uint8>(modColor.z));

    SDL_RenderCopyEx(renderer, mSpriteSheetSurface, srcRect, &dstRect, rotation, nullptr, flip);
}

void DrawAnimatedComponent::Update(float deltaTime)
{
    if (mIsPaused) {
        return;
    }
    if(mAnimations.count(mAnimName) == 0){
        SDL_Log("Animation not found! Shutting down!");
        exit(1);
    }

    mAnimTimer += mAnimFPS * deltaTime;
    if (mAnimTimer >= mAnimations[mAnimName].size()) {
        while (mAnimTimer >= mAnimations[mAnimName].size()) {
            mAnimTimer -= mAnimations[mAnimName].size();
        }
    }
}

void DrawAnimatedComponent::SetAnimation(const std::string& name)
{
    if (name != mAnimName) {
        mAnimTimer = 0;
    }

    mAnimName = name;
    Update(0.0f);
}

void DrawAnimatedComponent::AddAnimation(const std::string& name, const std::vector<int>& spriteNums)
{
    mAnimations.emplace(name, spriteNums);
}

