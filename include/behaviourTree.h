#pragma once

#include <raylib.h>
#include <memory>
#include <vector>
#include <functional>

enum class Status
{
    Running,
    Success,
    Failure
};

struct Blackboard
{
    bool isGrounded = true;
    float detectRadius = 5.0f;

    std::function<bool()> inMeleeRange;
    std::function<Status(float)> moveTowardPlayer;
    std::function<Status()> attackPlayer;
    std::function<bool()> isLowHp;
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

class IsPlayerFar : public Node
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

class AttackAction : public Node
{
public:
    Status tick(Blackboard &bb, float dt) override;
};