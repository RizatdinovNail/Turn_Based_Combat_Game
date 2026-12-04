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
}

void Player::Heal(int health)
{
    hp += health;
}

bool Player::AttackOponent(Player &enemy, size_t attackIndex)
{
    if (action_points <= 0 ||
        attackIndex >= player_class.attacks.size())
        return false;

    const Attack &attack = player_class.attacks[attackIndex];
    --action_points;

    if (RollDice(20) >= enemy.ac)
        enemy.ReciveDamage(RollDice(attack.damage));
    printf("Player %d attacked Player %d with %s\n", id, enemy.id, attack.name.c_str());
    return true;
}

void Player::UseConsumable() {}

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