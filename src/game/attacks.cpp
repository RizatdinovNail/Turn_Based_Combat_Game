#include "attack.h"

class MeleeAttack : public Attack
{
public:
    MeleeAttack()
    {
        id = 1;
        name = "Melee Attack";
        type = MELEE;
        damage = 12;
        range = 1;
    }
};

class RangeAttack : public Attack
{
public:
    RangeAttack()
    {
        id = 2;
        name = "Range Attack";
        type = RANGE;
        damage = 12;
        range = 5;
    }
};

class Fireball : public Attack
{
public:
    Fireball()
    {
        id = 3;
        name = "Fireball";
        type = SPELL;
        damage = 6;
        range = 8;
    }
};
