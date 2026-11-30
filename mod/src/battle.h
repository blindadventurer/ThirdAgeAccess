// Battles spoken: the chosen target (enemy or party member), health changes with who and how much (battle.cpp).
#pragma once
#include <string>

namespace acc
{
    void battleReset();
    void battleFrame();          // game thread, every frame
    std::string battleSummary(); // every participant with health, "" outside a battle
}
