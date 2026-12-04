#pragma once

#include "Projectile.h"

class SwordAttack : public Projectile
{
public:
    SwordAttack(class Game* game, class Player* owner, float deathTimer);
    void OnUpdate(float deltaTime) override;

private:
    void FollowOwner();
};
