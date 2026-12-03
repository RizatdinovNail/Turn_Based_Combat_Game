#pragma once

#include <raylib.h>
#include <memory>
#include <vector>

enum class Status
{
    Running,
    Success,
    Failure
};

struct Blackboard
{
    Vector2 selfPos{0.0f, 0.0f};
    Vector2 targetPos{0.0f, 0.0f};
    float moveSpeed = 140.0f;
    float velocityY = 0.0f;
    bool isGrounded = true;
    float detectRadius = 5.0f;

    // Combat & consumables
    float hp = 50.0f;
    float maxHp = 100.0f;
    int healthPotions = 2;
    float meleeRange = 40.0f;
    float rangeAttackRadius = 260.0f;
    float attackCooldown = 0.0f;
    float actionTimer = 0.0f;
};

class Node
{
public:
    virtual ~Node() = default;
    virtual Status tick(Blackboard &bb, float dt) = 0;
    virtual void reset() {}
};

class Sequence : public Node
{
public:
    explicit Sequence(std::vector<std::unique_ptr<Node>> children);
    Status tick(Blackboard &bb, float dt) override;
    void reset() override;

private:
    std::vector<std::unique_ptr<Node>> children_;
    size_t currentIndex_ = 0;
};

class Selector : public Node
{
public:
    explicit Selector(std::vector<std::unique_ptr<Node>> children);

    Status tick(Blackboard &bb, float dt) override;
    void reset() override;

private:
    std::vector<std::unique_ptr<Node>> children_;
    size_t currentIndex_ = 0;
};

class IsPlayerNear : public Node
{
public:
    Status tick(Blackboard &bb, float dt) override;
};

class MoveTowardPlayer : public Node
{
public:
    Status tick(Blackboard &bb, float dt) override;
};

class IsLowHp : public Node
{
public:
    Status tick(Blackboard &bb, float) override;
};

class HasConsumable : public Node
{
public:
    Status tick(Blackboard &bb, float) override;
};

class InMeleeRange : public Node
{
public:
    Status tick(Blackboard &bb, float) override;
};

class UseConsumable : public Node
{
public:
    Status tick(Blackboard &bb, float dt) override;
};

class JumpAction : public Node
{
public:
    Status tick(Blackboard &bb, float dt) override;
};