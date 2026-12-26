#include "../Source/AetherCombat/Combat/CombatRules.h"
#include <cassert>
#include <limits>
using namespace Aether;

int main()
{
    Timeline t;
    int energy = 100;
    assert(t.Try(Action::Strike, 0, energy));
    assert(!t.Try(Action::Strike, .49, energy));
    assert(t.Try(Action::Strike, .50, energy));
    assert(t.Try(Action::Strike, 1, energy));
    assert(t.Power(Action::Strike, 1) == 30);
    assert(t.Try(Action::Strike, 3, energy) && t.Combo == 1);
    assert(!t.Try(Action::Dodge, 3.1, energy) && energy == 100);
    assert(t.Try(Action::Dodge, 4, energy) && energy == 80);
    assert(AfterDamage(100,20,0,4.1 < t.ImmuneUntil) == 100);
    assert(AfterDamage(100,20,5,4.31 < t.ImmuneUntil) == 85);
    assert(t.Try(Action::Focus, 5, energy));
    assert(t.Try(Action::Burst, 6, energy));
    assert(t.Power(Action::Burst, 6) == 52.5f);
    assert(t.Power(Action::Burst, 9) == 35);
    assert(!t.Try(Action::Burst, 11, energy) && energy == 20);
    assert(!t.Try(static_cast<Action>(255), 11, energy));
    assert(AfterDamage(10,20,0,false) == 0);
    assert(AfterDamage(0,10,0,false) == 0);
    assert(AfterDamage(80,-10,0,false) == 80);
    assert(AfterDamage(80,std::numeric_limits<float>::quiet_NaN(),0,false) == 80);
}
