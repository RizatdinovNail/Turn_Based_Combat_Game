#include "player.h"
#include <random>
#include <iostream>
#include "concretePlayerStates.h"

Player::Player()
{
    currentState = &Wait::getInstance();
    currentState->enter(this);
}

void Player::MoveDown(float gridSpacing)
{
    if (!EnoughMovement())
        return;
    position = Vector3{position.x, 0.0f, position.z + gridSpacing};
    speed -= 5;
}

void Player::MoveUp(float gridSpacing)
{
    if (!EnoughMovement())
        return;
    position = Vector3(position.x, 0.0f, position.z - gridSpacing);
    speed -= 5;
}

void Player::MoveLeft(float gridSpacing)
{
    if (!EnoughMovement())
        return;
    position = Vector3(position.x - gridSpacing, 0.0f, position.z);
    speed -= 5;
}

void Player::MoveRight(float gridSpacing)
{
    if (!EnoughMovement())
        return;
    position = Vector3(position.x + gridSpacing, 0.0f, position.z);
    speed -= 5;
}

void Player::Jump(Vector3 position)
{
    this->position = position;
}

void Player::ReciveDamage(int damage)
{
    hp -= damage;
    if (hp <= 0)
    {
        printf("Player %d has been defeated!\n", id);
    }
}

void Player::Heal(int health)
{
    printf("Player %d healed by %d hp\n", id, health);
    hp += health;
    if (hp > DEFAULT_HP)
        hp = DEFAULT_HP;
}

bool Player::AttackOponent(Player &enemy, size_t attackIndex)
{
    if (action_points <= 0 ||
        attackIndex >= player_class.attacks.size())
        return false;

    const Attack &attack = player_class.attacks[attackIndex];
    --action_points;

    const int roll = RollDice(20);
    const bool hit = roll >= enemy.ac;
    int damage = hit ? RollDice(attack.damage) : 0;

    if (hit)
    {
        if (roll == 20)
        {
            damage *= 2;
        }
        enemy.ReciveDamage(damage);
    }

    printf("Attack roll: %d/20, damage: %d/%d, %s\n",
           roll, damage, attack.damage, hit ? "hit" : "miss");
    return true;
}

bool Player::UseConsumable(int consumableId)
{
    auto item = inventory.find(consumableId);
    if (item == inventory.end() || item->second.quantity <= 0 ||
        !item->second.consumable)
        return false;

    if (!item->second.consumable->Use(*this))
        return false;

    if (--item->second.quantity == 0)
        inventory.erase(item);

    return true;
}

int Player::RollDice(int diceSize)
{
    if (diceSize <= 0)
        throw std::invalid_argument("Dice size must be positive");

    static std::mt19937 rng{std::random_device{}()};
    std::uniform_int_distribution<int> dist(1, diceSize);
    return dist(rng);
}

bool Player::EnoughMovement()
{
    if (speed < 5)
    {
        std::cout << "NOT ENOUGH MOVEMENT" << std::endl;
        return false;
    }

    return true;
}

void Player::setState(PlayerState &newState)
{
    currentState->exit(this);
    currentState = &newState;
    currentState->enter(this);
}

void Player::toggle()
{
    currentState->toggle(this);
}