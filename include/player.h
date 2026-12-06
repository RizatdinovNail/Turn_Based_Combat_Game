#pragma once
#include <raylib.h>
#include "playerClass.h"
#include "consumable.h"
#include <map>
#include <memory>
#include "playerState.h"
#include "attack.h"

class PlayerState;

struct ConsumableStack
{
    std::shared_ptr<Consumable> consumable;
    int quantity;
};

class Player
{
public:
    Player();
    void MoveDown(float);
    void MoveUp(float);
    void MoveRight(float);
    void MoveLeft(float);
    void ReciveDamage(int);
    bool AttackOponent(Player &enemy, size_t attackIndex);
    bool UseConsumable(int);
    void Heal(int);
    void Jump(Vector3);

    int id;
    Model model;

    Vector3 DEFAULT_POSITION;
    int DEFAULT_HP;
    int DEFAULT_AC;
    int DEFAULT_SPEED;

    int hp;
    int ac;
    int speed;
    Vector3 position;
    int action_points;

    PlayerClass player_class;
    Attack chosen_attack;
    std::map<int, ConsumableStack> inventory;

    void setState(PlayerState &newState);
    void toggle();
    inline PlayerState *getCurrentState() const { return currentState; }

private:
    int RollDice(int);
    bool EnoughMovement();
    PlayerState *currentState;
};