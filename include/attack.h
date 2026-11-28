#pragma once
#include <string>

class Attack
{
public:
    enum AttackType
    {
        SPELL,
        MELEE,
        RANGE
    };
    // Attack();
    int id;
    std::string name;
    AttackType type;
    int damage;
    int range;

private:
};