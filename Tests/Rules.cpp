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
    assert(AfterDamage(100,20,0,t.Effects.Has(Effect::Immunity,4.1)) == 100);
    assert(AfterDamage(100,20,5,t.Effects.Has(Effect::Immunity,4.31)) == 85);
    assert(t.Try(Action::Focus, 5, energy));
    assert(t.Try(Action::Burst, 6, energy));
    assert(t.Power(Action::Burst, 6) == 52.5f);
    assert(t.Power(Action::Burst, 9) == 35);
    t.Effects.Grant(Effect::Weaken,7,3);
    t.Effects.Grant(Effect::Weaken,8,.1);
    assert(t.Power(Action::Strike,8.5) == 21);
    assert(t.Power(Action::Strike,9) == 14);
    assert(t.Power(Action::Strike,10) == 20);
    t.Effects.Grant(Effect::Weaken,9,4);
    assert(t.Effects.Has(Effect::Weaken,12));
    assert(!t.Effects.Has(Effect::Weaken,13));
    assert(!t.Effects.Has(Effect::Count,0));
    assert(!t.Try(Action::Burst, 11, energy) && energy == 20);
    assert(!t.Try(static_cast<Action>(255), 11, energy));
    assert(AfterDamage(10,20,0,false) == 0);
    assert(AfterDamage(0,10,0,false) == 0);
    assert(AfterDamage(80,-10,0,false) == 80);
    assert(AfterDamage(80,std::numeric_limits<float>::quiet_NaN(),0,false) == 80);
}
