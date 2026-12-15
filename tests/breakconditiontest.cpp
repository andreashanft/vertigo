/***************************************************************************
 *  Copyright (C) 2026  Andreas Hanft                                      *
 *                                                                         *
 *  This program is free software: you can redistribute it and/or modify   *
 *  it under the terms of the GNU General Public License as published by   *
 *  the Free Software Foundation, either version 3 of the License, or      *
 *  (at your option) any later version.                                    *
 *                                                                         *
 *  This program is distributed in the hope that it will be useful,        *
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of         *
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the          *
 *  GNU General Public License for more details.                           *
 *                                                                         *
 *  You should have received a copy of the GNU General Public License      *
 *  along with this program.  If not, see <http://www.gnu.org/licenses/>.  *
 ***************************************************************************/


// The break condition of an order slot: fight::conditionOutcome and fight::BreakCondition

#include "check.hpp"

#include "fight/breakcondition.hpp"


using fight::BreakCondition;
using fight::ConditionOutcome;
using fight::conditionOutcome;


namespace {

const int Destroyed = 1; // stands for any code that names an event
const int Attacked = 2;

BreakCondition::Term constant(bool value)
{
    return [value] { return value; };
}

} // namespace


int main()
{
    // Operation 0 needs both codes. Code 47 never holds, so it rules the condition out. Code 0
    // always holds, so the other code decides alone.
    CHECK(conditionOutcome(0, 0, 0) == ConditionOutcome::Always);
    CHECK(conditionOutcome(47, 0, 47) == ConditionOutcome::Never);
    CHECK(conditionOutcome(0, 0, 47) == ConditionOutcome::Never);
    CHECK(conditionOutcome(47, 0, 0) == ConditionOutcome::Never);
    CHECK(conditionOutcome(Destroyed, 0, 47) == ConditionOutcome::Never);
    CHECK(conditionOutcome(47, 0, Destroyed) == ConditionOutcome::Never);
    CHECK(conditionOutcome(Destroyed, 0, 0) == ConditionOutcome::First);
    CHECK(conditionOutcome(0, 0, Destroyed) == ConditionOutcome::Second);
    CHECK(conditionOutcome(Destroyed, 0, Attacked) == ConditionOutcome::Both);

    // Operation 1 needs one code. Code 0 meets the condition alone. Code 47 leaves the decision
    // to the other code.
    CHECK(conditionOutcome(0, 1, 0) == ConditionOutcome::Always);
    CHECK(conditionOutcome(47, 1, 47) == ConditionOutcome::Never);
    CHECK(conditionOutcome(0, 1, 47) == ConditionOutcome::Always);
    CHECK(conditionOutcome(47, 1, 0) == ConditionOutcome::Always);
    CHECK(conditionOutcome(0, 1, Destroyed) == ConditionOutcome::Always);
    CHECK(conditionOutcome(Destroyed, 1, 0) == ConditionOutcome::Always);
    CHECK(conditionOutcome(Destroyed, 1, 47) == ConditionOutcome::First);
    CHECK(conditionOutcome(47, 1, Destroyed) == ConditionOutcome::Second);
    CHECK(conditionOutcome(Destroyed, 1, Attacked) == ConditionOutcome::Either);

    // a condition with any other operation is never met
    CHECK(conditionOutcome(0, 2, 0) == ConditionOutcome::Never);
    CHECK(conditionOutcome(Destroyed, 2, Attacked) == ConditionOutcome::Never);
    CHECK(conditionOutcome(Destroyed, -1, 0) == ConditionOutcome::Never);

    // A condition that holds from the start and has no delay: the first check only notes it, the
    // second check ends the order, and every later check ends it again.
    {
        BreakCondition condition(constant(true), 0, constant(true), 0);
        CHECK(!condition.check(0.0f));
        CHECK(!condition.isMet());
        CHECK(condition.check(1/30.0f));
        CHECK(condition.isMet());
        CHECK(condition.check(2/30.0f));
        CHECK(condition.check(500.0f));
    }

    // The delay counts from the first check at which the condition holds. The order ends at the
    // first check after the delay, not at the check that reaches it.
    {
        bool destroyed = false;
        BreakCondition condition([&destroyed] { return destroyed; }, 0, constant(true), 5);
        CHECK(!condition.check(10.0f));
        CHECK(!condition.check(20.0f));
        destroyed = true;
        CHECK(!condition.check(30.0f));
        CHECK(!condition.check(34.0f));
        CHECK(!condition.check(35.0f));
        CHECK(!condition.isMet());
        CHECK(condition.check(35.5f));
        CHECK(condition.isMet());
    }

    // Only a check looks at the two codes. A code that held while nobody checked, and holds no
    // longer, does not meet the condition.
    {
        bool entered = false;
        BreakCondition condition([&entered] { return !entered; }, 0, constant(true), 0);
        entered = true;
        CHECK(!condition.check(1.0f));
        CHECK(!condition.check(2.0f));
        CHECK(!condition.isMet());
    }

    // Once a check has found the condition true, the delay runs on even if the codes change.
    {
        bool entered = false;
        BreakCondition condition([&entered] { return !entered; }, 0, constant(true), 2);
        CHECK(!condition.check(1.0f));
        entered = true;
        CHECK(!condition.check(2.0f));
        CHECK(condition.check(3.5f));
    }

    // operation 0 needs both codes, operation 1 needs one, any other operation is never met
    {
        bool first = false;
        bool second = false;
        BreakCondition both([&first] { return first; }, 0, [&second] { return second; }, 0);
        BreakCondition either([&first] { return first; }, 1, [&second] { return second; }, 0);
        BreakCondition neither([&first] { return first; }, 2, [&second] { return second; }, 0);
        first = true;
        CHECK(!both.check(1.0f));
        CHECK(!either.check(1.0f));
        CHECK(!neither.check(1.0f));
        CHECK(!both.check(2.0f));
        CHECK(either.check(2.0f));
        CHECK(!neither.check(2.0f));
        second = true;
        CHECK(!both.check(3.0f));
        CHECK(both.check(4.0f));
        CHECK(!neither.check(3.0f));
        CHECK(!neither.check(4.0f));
    }

    return test::result();
}
