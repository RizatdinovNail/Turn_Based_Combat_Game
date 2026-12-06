#include <iostream>
#include "concretePlayerStates.h"

void Wait::enter(Player *player)
{
}

void Wait::toggle(Player *player)
{
    player->setState(Play::getInstance());
}

void Wait::exit(Player *player)
{
}

PlayerState &Wait::getInstance()
{
    static Wait singleton;
    return singleton;
}

void Play::enter(Player *player)
{
    player->speed = player->DEFAULT_SPEED;
    player->action_points = player->player_class.DEFAULT_ACTION_POINTS;
}

void Play::toggle(Player *player)
{
    player->setState(Pass::getInstance());
}

void Play::exit(Player *player)
{
}

PlayerState &Play::getInstance()
{
    static Play singleton;
    return singleton;
}

void Pass::enter(Player *player)
{
}

void Pass::toggle(Player *player)
{
    player->setState(Wait::getInstance());
}

void Pass::exit(Player *player)
{
}

PlayerState &Pass::getInstance()
{
    static Pass singleton;
    return singleton;
}