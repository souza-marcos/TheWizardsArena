#include "Check.h"
#include "Actors/Enemy/Goblin.h"
#include "Actors/Player/Player.h"
#include "Components/DrawComponents/DrawAnimatedComponent.h"
#include "Game.h"
#include <SDL_mixer.h>
#include <cmath>
#include <memory>
#include <vector>

namespace {

using Scene = Game::GameScene;
using PlayState = Game::GamePlayState;
using Result = Game::RunResult;

struct Arena
{
    Game game{1080, 720};

    Arena()
    {
        if (!game.Initialize()) {
            game.Shutdown();
            throw std::runtime_error("could not initialize the game");
        }
        game.RunFrame(0.016f);
    }

    ~Arena() { game.Shutdown(); }
};

void Press(SDL_Keycode key, bool repeat = false)
{
    SDL_Event event{};
    event.type = SDL_KEYDOWN;
    event.key.keysym.sym = key;
    event.key.repeat = repeat;
    Check(SDL_PushEvent(&event) == 1, "could not enqueue key press");
}

void Frames(Game& game, int count)
{
    for (int i = 0; i < count; ++i)
        game.RunFrame(0.05f);
}

void WaitForScene(Game& game, Scene target)
{
    for (int i = 0; i < 100 && game.GetGameScene() != target; ++i)
        Frames(game, 1);
    Check(game.GetGameScene() == target, "scene did not change");
}

void Start(Game& game)
{
    Press(SDLK_RETURN);
    WaitForScene(game, Scene::Level1);
    Check(game.GetPlayer() && game.GetHUD(), "first round should create a player and HUD");
}

std::vector<Actor*> Enemies(Game& game)
{
    std::vector<Actor*> enemies;
    for (auto* actor : game.GetSpatialHashing()->QueryOnCamera(
             Vector2::Zero, Game::LEVEL_WIDTH * Game::TILE_SIZE, Game::LEVEL_HEIGHT * Game::TILE_SIZE)) {
        const auto* collider = actor->GetComponent<AABBColliderComponent>();
        if (!collider)
            continue;
        const auto layer = collider->GetLayer();
        if (layer == ColliderLayer::Goblin || layer == ColliderLayer::Ghost || layer == ColliderLayer::Wizard)
            enemies.push_back(actor);
    }
    return enemies;
}

void Startup()
{
    Arena arena;
    auto& game = arena.game;
    Check(game.GetGameScene() == Scene::MainMenu && game.GetUIStack().size() == 1,
          "first frame should load the main menu");
    Check(game.GetPlayer() == nullptr, "main menu should not spawn a player");
    Start(game);
    Check(game.GetPlayer()->GetHealth() == 10, "player should start with ten health points");
}

void StartupFailure()
{
    Check(SDL_setenv("SDL_VIDEODRIVER", "arena-nonexistent-driver", 1) == 0,
          "could not configure the failure case");
    Game game(1080, 720);
    const bool initialized = game.Initialize();
    game.Shutdown();
    Check(!initialized, "invalid video driver should fail initialization");
}

void Audio()
{
    Arena arena;
    auto& audio = *arena.game.GetAudio();
    audio.StopAllSounds();
    const auto first = audio.PlaySound("Bump.wav", true);
    Check(first.IsValid() && Mix_Playing(0), "first sound should play in channel zero");
    Mix_HaltChannel(0); // Simulate a channel finishing before AudioSystem::Update().
    const auto next = audio.PlaySound("Bump.wav", true);
    Check(next.IsValid() && next != first, "reused channel should get a new handle");
    audio.StopSound(first);
    Check(audio.GetSoundState(first) == SoundState::Stopped && Mix_Playing(0),
          "old handle must not stop the new sound");
    audio.PauseSound(next);
    Check(Mix_Paused(0) && audio.GetSoundState(next) == SoundState::Paused, "sound should pause");
    audio.ResumeSound(next);
    Check(!Mix_Paused(0) && audio.GetSoundState(next) == SoundState::Playing, "sound should resume");
    audio.StopSound(next);
    Check(!Mix_Playing(0) && audio.GetSoundState(next) == SoundState::Stopped, "sound should stop");
}

void Pause()
{
    Arena arena;
    auto& game = arena.game;
    Start(game);
    Press(SDLK_RETURN);
    Frames(game, 1);
    Check(game.GetGamePlayState() == PlayState::Paused, "Enter should pause");
    const auto position = game.GetPlayer()->GetPosition();
    Press(SDLK_RETURN, true);
    Frames(game, 2);
    const auto after = game.GetPlayer()->GetPosition();
    Check(game.GetGamePlayState() == PlayState::Paused && (after - position).LengthSq() == 0.0f,
          "key repeat should leave the game paused with actors frozen");
    Press(SDLK_RETURN);
    Frames(game, 1);
    Check(game.GetGamePlayState() == PlayState::Playing, "next press should resume");
}

void Rounds()
{
    Arena arena;
    auto& game = arena.game;
    Start(game);
    game.GetPlayer()->TakeDamage();
    for (const auto next : {Scene::Level2, Scene::Level3, Scene::Level4, Scene::Level5, Scene::GameOver}) {
        const auto enemies = Enemies(game);
        Check(!enemies.empty(), "each shipped round should spawn enemies");
        for (auto* enemy : enemies)
            enemy->Kill();
        Frames(game, 1);
        Check(game.GetGamePlayState() == PlayState::LevelComplete, "last enemy should end the round");
        game.GetPlayer()->TakeDamage();
        Check(game.GetPlayer()->GetHealth() == 9, "health should stay fixed during a completed round");
        WaitForScene(game, next);
        if (next != Scene::GameOver)
            Check(game.GetPlayer() && game.GetPlayer()->GetHealth() == 9, "health should carry over");
    }
    Check(game.GetRunResult() == Result::Victory, "winning five rounds should record a victory");
    Frames(game, 25);
    Press(SDLK_RETURN);
    WaitForScene(game, Scene::MainMenu);
    Check(game.GetRunResult() == Result::InProgress, "returning to the menu should reset the result");
}

void Defeat()
{
    Arena arena;
    auto& game = arena.game;
    Start(game);
    // The level has been loaded, but its entrance fade is still active.
    auto* player = game.GetPlayer();
    for (int i = 0; i < 10; ++i)
        player->TakeDamage();
    for (auto* enemy : Enemies(game))
        enemy->Kill();

    Check(game.GetRunResult() == Result::Defeat && game.GetGamePlayState() == PlayState::Leaving,
          "death should take priority over clearing the round in the same frame");
    WaitForScene(game, Scene::GameOver);
    Check(game.GetRunResult() == Result::Defeat, "death during a fade should survive the transition");
}

class CollisionProbe : public Actor
{
public:
    explicit CollisionProbe(Game* game) : Actor(game) {}
    void OnVerticalCollision(float, AABBColliderComponent* other) override { verticalHit = other; }
    AABBColliderComponent* verticalHit = nullptr;
};

void Platforms()
{
    Arena arena;
    auto& game = arena.game;
    auto* player = new CollisionProbe(&game);
    auto* body = new RigidBodyComponent(player, 1.0f, 0.0f, false);
    new AABBColliderComponent(player, 0, 0, 10, 10, ColliderLayer::Player);

    auto* platform = new Actor(&game);
    platform->SetPosition(Vector2(100, 101));
    auto* platformCollider = new AABBColliderComponent(platform, 0, 0, 20, 10, ColliderLayer::Platform, true);

    auto* wall = new Actor(&game);
    wall->SetPosition(Vector2(100, 90));
    auto* wallCollider = new AABBColliderComponent(wall, 0, 0, 10, 15, ColliderLayer::Blocks, true);

    player->SetPosition(Vector2(100, 110));
    body->SetVelocity(Vector2(0, -100));
    body->Update(0.1f);
    Check(player->verticalHit == wallCollider && player->GetPosition().y == 105.0f,
          "an ascending player should skip the platform and still collide with the wall");

    wallCollider->SetEnabled(false);
    player->verticalHit = nullptr;
    player->SetPosition(Vector2(90, 102));
    body->SetVelocity(Vector2(150, 0));
    body->Update(0.1f);
    Check(player->GetPosition().x == 105.0f, "platform sides should not block horizontal movement");

    player->SetPosition(Vector2(100, 81));
    body->SetVelocity(Vector2(0, 150));
    body->Update(0.1f);
    Check(player->verticalHit == platformCollider && player->GetPosition().y == 91.0f,
          "descending through the top should land on the platform");
}

class Target : public Actor
{
public:
    Target(Game* game, const Vector2& pos, int& counter) : Actor(game), hits(counter)
    {
        SetPosition(pos);
        new AABBColliderComponent(this, 0, 0, 10, 10, ColliderLayer::Ghost, true);
    }

    void Kill() override
    {
        ++hits;
        SetState(ActorState::Destroy);
    }

private:
    int& hits;
};

void Sword()
{
    int hitsRight = 0;
    int hitsLeft = 0;
    Arena arena;
    auto& game = arena.game;
    Start(game);
    auto* player = game.GetPlayer();
    player->GetComponent<RigidBodyComponent>()->SetEnabled(false);
    player->SetPosition(Vector2(500, 100));
    game.SetCameraPos(Vector2::Zero);

    new Target(&game, Vector2(610, 110), hitsRight);
    new Target(&game, Vector2(500, 110), hitsLeft);

    Press(SDLK_k);
    Frames(game, 1);
    Check(hitsRight == 1 && hitsLeft == 0, "sword should hit a stationary enemy in front of the player");

    Frames(game, 17); // The slash and animation are done, but the one-second cooldown is not.
    player->SetRotation(Math::Pi);
    Press(SDLK_k);
    Frames(game, 1);
    Check(hitsLeft == 0, "second press within the cooldown should not hit");

    Frames(game, 4);
    Press(SDLK_k, true);
    Frames(game, 1);
    Check(hitsLeft == 0, "repeating K should not attack after cooldown");
    Press(SDLK_k);
    Frames(game, 1);
    Check(hitsLeft == 1, "a new press should hit in the opposite direction");
}

void GoblinAlignment()
{
    Arena arena;
    auto& game = arena.game;
    Start(game);
    auto* player = game.GetPlayer();
    player->SetPosition(Vector2(500, 100));
    for (auto* enemy : Enemies(game)) {
        if (auto* goblin = dynamic_cast<Goblin*>(enemy)) {
            goblin->SetPosition(Vector2(500, 200));
            goblin->Update(0.016f);
            goblin->Update(0.016f);
            const auto velocity = goblin->GetComponent<RigidBodyComponent>()->GetVelocity();
            Check(velocity.x == 0.0f && std::isfinite(velocity.y), "aligned goblin should keep finite velocity");
            return;
        }
    }
    Check(false, "expected a goblin in round one");
}

class TrackedActor : public Actor
{
public:
    TrackedActor(Game* game, int& deaths) : Actor(game), counter(deaths) {}
    ~TrackedActor() override { ++counter; }
private:
    int& counter;
};

void ActorLifetime()
{
    int destroyed = 0;
    {
        Arena arena;
        auto& game = arena.game;
        Start(game);
        auto* tracked = new TrackedActor(&game, destroyed);
        tracked->SetPosition(Vector2(-1000, -1000));

        const auto enemies = Enemies(game);
        Check(!enemies.empty(), "need an enemy to leave the grid");
        for (auto* enemy : enemies)
            enemy->SetPosition(Vector2(2000, 2000));

        Frames(game, 1);
        Check(destroyed == 1, "actor should be destroyed when it leaves the grid");
        Check(game.GetGamePlayState() == PlayState::LevelComplete, "out-of-grid enemies should count as removed");
        WaitForScene(game, Scene::Level2);

        auto* atShutdown = new TrackedActor(&game, destroyed);
        atShutdown->SetPosition(Vector2(2000, 2000));
    }
    Check(destroyed == 2, "shutdown should free an actor that is absent from the grid");
}

void CheckFrame(Game& game, const std::string& basePath, const SDL_Rect& source)
{
    auto* actor = new Actor(&game);
    auto* sprite = new DrawAnimatedComponent(actor, basePath + ".png", basePath + ".json");
    sprite->AddAnimation("frame", {2});
    sprite->SetAnimation("frame");

    auto* renderer = game.GetRenderer();
    const SDL_Rect region{0, 0, static_cast<int>(source.w * SIZE_MULTIPLIER),
                               static_cast<int>(source.h * SIZE_MULTIPLIER)};
    const auto pixels = [&] {
        std::vector<Uint32> result(region.w * region.h);
        Check(SDL_RenderReadPixels(renderer, &region, SDL_PIXELFORMAT_RGBA8888,
                                   result.data(), region.w * sizeof(Uint32)) == 0, "could not read rendered sprite");
        return result;
    };

    SDL_SetRenderDrawColor(renderer, 255, 0, 255, 255);
    SDL_RenderClear(renderer);
    sprite->Draw(renderer, Vector3(255, 255, 255));
    const auto actual = pixels();

    std::unique_ptr<SDL_Texture, decltype(&SDL_DestroyTexture)> texture(
        game.LoadTexture(basePath + ".png"), SDL_DestroyTexture);
    Check(texture != nullptr, "could not load expected texture");
    SDL_RenderClear(renderer);
    SDL_SetTextureBlendMode(texture.get(), SDL_BLENDMODE_BLEND);
    Check(SDL_RenderCopy(renderer, texture.get(), &source, &region) == 0, "could not render expected frame");
    Check(actual == pixels(), "animation frame should match the expected sprite sheet rectangle");
    delete actor;
}

void SpriteOrder()
{
    Arena arena;
    CheckFrame(arena.game, "Sprites/Explosion/RedExplosion", SDL_Rect{100, 0, 50, 50});
    CheckFrame(arena.game, "Sprites/Goblin/Goblin", SDL_Rect{0, 48, 48, 48});
}

void BadLevel()
{
    Arena arena;
    auto& game = arena.game;
    Press(SDLK_RETURN);
    Frames(game, 75);
    Check(game.GetGameScene() == Scene::MainMenu && !game.GetPlayer() && !game.GetHUD(),
          "invalid level should return to the menu without creating actors");
}

}

int main(int argc, char** argv)
{
    const TestCase tests[] = {
        {"startup", Startup},
        {"startup_failure", StartupFailure},
        {"audio", Audio},
        {"pause", Pause},
        {"rounds", Rounds},
        {"defeat", Defeat},
        {"platforms", Platforms},
        {"sword", Sword},
        {"goblin", GoblinAlignment},
        {"actor_lifetime", ActorLifetime},
        {"sprite_order", SpriteOrder},
        {"bad_level", BadLevel}
    };
    return RunTest(argc, argv, tests);
}
