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

Status IsPlayerNear::tick(Blackboard &bb, float) {}

Status MoveTowardPlayer::tick(Blackboard &bb, float dt) {}

Status IsLowHp::tick(Blackboard &bb, float) {}

Status HasConsumable::tick(Blackboard &bb, float) {}

Status InMeleeRange::tick(Blackboard &bb, float) {}

Status UseConsumable::tick(Blackboard &bb, float dt) {}

Status JumpAction::tick(Blackboard &bb, float dt) {}
