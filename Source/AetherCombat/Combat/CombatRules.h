#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace Aether
{
enum class Action : uint8_t { Strike, Dodge, Burst, Focus, Count };

struct Ability
{
    double Cooldown, Lock;
    int Cost;
    float Damage, Range, Radius;
};

constexpr Ability Abilities[] = {
    {0.50, 0.29,  0, 20, 150, 40},
    {1.20, 0.30, 20,  0,   0,  0},
    {4.00, 0.45, 35, 35,   0, 250},
    {9.00, 0.15, 25,  0,   0,  0}
};
static_assert(sizeof(Abilities) / sizeof(Ability) == int(Action::Count));

struct Timeline
{
    double Ready[int(Action::Count)]{};
    double BusyUntil = 0, ComboUntil = 0, ImmuneUntil = 0, BuffUntil = 0;
    int Combo = 0;

    // Only accepted requests spend energy or advance the combo.
    bool Try(Action Kind, double Now, int& Energy)
    {
        if (Kind >= Action::Count || !std::isfinite(Now)) return false;
        const int Index = int(Kind);
        const auto& Skill = Abilities[Index];
        if (Now < BusyUntil || Now < Ready[Index] || Energy < Skill.Cost) return false;
        Energy -= Skill.Cost;
        BusyUntil = Now + Skill.Lock;
        Ready[Index] = Now + Skill.Cooldown;
        if (Kind == Action::Strike)
        {
            Combo = Now < ComboUntil ? Combo % 3 + 1 : 1;
            ComboUntil = Now + 1.1;
        }
        if (Kind == Action::Dodge) ImmuneUntil = Now + 0.30;
        if (Kind == Action::Focus) BuffUntil = Now + 4.0;
        return true;
    }

    float Power(Action Kind, double Now) const
    {
        if (Kind >= Action::Count) return 0;
        return Abilities[int(Kind)].Damage * (Kind == Action::Strike && Combo == 3 ? 1.5f : 1.f)
            * (Now < BuffUntil ? 1.5f : 1.f);
    }
};

inline float AfterDamage(float Health, float Amount, float Defense, bool Immune)
{
    if (Immune || Health <= 0 || !std::isfinite(Amount) || Amount <= 0) return Health;
    return std::max(0.f, Health - std::max(0.f, Amount - Defense));
}
}
