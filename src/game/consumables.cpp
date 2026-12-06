#include "consumables.h"
#include "player.h"

HealthPotion::HealthPotion()
{
    id = 1;
}

bool HealthPotion::Use(Player &player) const
{
    player.Heal(10);
    return true;
}