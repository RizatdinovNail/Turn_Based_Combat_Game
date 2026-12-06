#pragma once

class Player;

class Consumable
{
public:
    virtual ~Consumable() = default;
    virtual bool Use(Player &player) const = 0;

    int id;
};