#include "playerClass.h"
#include "attacks.cpp"

class Barbarian : public PlayerClass
{
public:
    Barbarian()
    {
        DEFAULT_ACTION_POINTS = 2;
        name = "Barbarian";
        attacks = {MeleeAttack()};
    }
};

class Fighter : public PlayerClass
{
public:
    Fighter()
    {
        DEFAULT_ACTION_POINTS = 1;
        name = "Fighter";
        attacks = {MeleeAttack(), RangeAttack()};
    }
};

class Wizard : public PlayerClass
{
public:
    Wizard()
    {
        DEFAULT_ACTION_POINTS = 1;
        name = "Wizard";
        attacks = {Fireball()};
    }
};

class Paladin : public PlayerClass
{
public:
    Paladin()
    {
        DEFAULT_ACTION_POINTS = 1;
        name = "Paladin";
        attacks = {MeleeAttack(), Fireball()};
    }
};