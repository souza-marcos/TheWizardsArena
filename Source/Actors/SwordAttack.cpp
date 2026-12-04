#include "SwordAttack.h"

#include "../Components/DrawComponents/DrawAnimatedComponent.h"
#include "../Game.h"
#include "Player/Player.h"

namespace {
constexpr int AttackWidth = 50 * SIZE_MULTIPLIER;
constexpr int AttackHeight = 45 * SIZE_MULTIPLIER;
}

SwordAttack::SwordAttack(Game* game, Player* owner, float deathTimer)
    : Projectile(game, owner, ProjectileType::MeleeProjectile, deathTimer)
{
    mColliderComponent = new AABBColliderComponent(
        this, 0, 0, AttackWidth, AttackHeight, ColliderLayer::Attack, true, false);

    mDrawComponent = new DrawAnimatedComponent(this, "Sprites/Warrior/Slash.png", "Sprites/Warrior/Slash.json");
    mDrawComponent->AddAnimation("Attack", {0, 1});
    mDrawComponent->SetAnimFPS(10.0f);
    mDrawComponent->SetAnimation("Attack");

    FollowOwner();
}

void SwordAttack::FollowOwner()
{
    const auto* ownerCollider = mOwner->GetComponent<AABBColliderComponent>();
    const bool facingLeft = mOwner->GetForward().x < 0.0f;
    const float x = facingLeft ? ownerCollider->GetMin().x - AttackWidth : ownerCollider->GetMax().x;
    SetPosition(Vector2(x, ownerCollider->GetMin().y));
    SetRotation(mOwner->GetRotation());
}

void SwordAttack::OnUpdate(float deltaTime)
{
    Projectile::OnUpdate(deltaTime);
    if (GetState() == ActorState::Destroy)
        return;

    if (GetGame()->GetPlayer() != mOwner || mOwner->GetState() != ActorState::Active) {
        SetState(ActorState::Destroy);
        return;
    }

    FollowOwner();
    for (auto* collider : GetGame()->GetNearbyColliders(GetPosition())) {
        if (!collider->IsEnabled() || collider->GetOwner()->GetState() != ActorState::Active)
            continue;

        switch (collider->GetLayer()) {
            case ColliderLayer::Goblin:
            case ColliderLayer::Ghost:
            case ColliderLayer::Wizard:
                if (mColliderComponent->Intersect(*collider))
                    collider->GetOwner()->Kill();
                break;
            default:
                break;
        }
    }
}
