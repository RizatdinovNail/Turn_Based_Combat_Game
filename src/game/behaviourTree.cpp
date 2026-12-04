#include "behaviourTree.h"
#include "raymath.h"
#include <utility>

Sequence::Sequence(std::vector<std::unique_ptr<Node>> children)
    : children_(std::move(children)) {}

Status Sequence::tick(Blackboard &bb, float dt)
{
    while (currentIndex_ < children_.size())
    {
        Status s = children_[currentIndex_]->tick(bb, dt);
        if (s == Status::Running)
            return Status::Running;
        if (s == Status::Failure)
        {
            reset();
            return Status::Failure;
        }
        ++currentIndex_;
    }
    reset();
    return Status::Success;
}

void Sequence::reset()
{
    currentIndex_ = 0;
    for (auto &child : children_)
        child->reset();
}

Selector::Selector(std::vector<std::unique_ptr<Node>> children)
    : children_(std::move(children)) {}

Status Selector::tick(Blackboard &bb, float dt)
{
    while (currentIndex_ < children_.size())
    {
        Status s = children_[currentIndex_]->tick(bb, dt);
        if (s == Status::Running)
            return Status::Running;
        if (s == Status::Success)
        {
            reset();
            return Status::Success;
        }
        ++currentIndex_;
    }
    reset();
    return Status::Failure;
}

void Selector::reset()
{
    currentIndex_ = 0;
    for (auto &child : children_)
        child->reset();
}

Status MoveTowardPlayer::tick(Blackboard &bb, float dt)
{
    return bb.moveTowardPlayer ? bb.moveTowardPlayer(dt)
                               : Status::Failure;
}

Status IsLowHp::tick(Blackboard &bb, float)
{
    return bb.isLowHp && bb.isLowHp()
               ? Status::Success
               : Status::Failure;
}

Status HasConsumable::tick(Blackboard &bb, float) { return Status::Success; }

Status InMeleeRange::tick(Blackboard &bb, float)
{
    return bb.inMeleeRange && bb.inMeleeRange()
               ? Status::Success
               : Status::Failure;
}

Status UseConsumable::tick(Blackboard &bb, float dt) { return Status::Success; }

Status JumpAction::tick(Blackboard &bb, float dt) { return Status::Success; }

Status AttackAction::tick(Blackboard &bb, float dt)
{
    return bb.attackPlayer ? bb.attackPlayer() : Status::Failure;
}