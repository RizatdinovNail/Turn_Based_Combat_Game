#pragma once
#include <string>
#include <vector>
#include "attack.h"

class PlayerClass
{
public:
    // PlayerClass();
    int DEFAULT_ACTION_POINTS;
    std::string name;
    std::vector<Attack> attacks;

private:
};