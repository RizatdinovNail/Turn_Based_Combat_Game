#pragma once

#include "consumable.h"

class HealthPotion : public Consumable
{
public:
    HealthPotion();
    bool Use(Player &player) const override;
};