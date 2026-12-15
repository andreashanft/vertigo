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

#ifndef FIGHT_BREAKCONDITION_HPP
#define FIGHT_BREAKCONDITION_HPP


#include <functional>
#include <utility>


namespace fight {


// The two condition codes that name no event (docs/KNOWLEDGE.md 2.5): code 0 always holds and
// code 47 never holds.
const int ConditionAlways = 0;
const int ConditionNever = 47;


// What the two codes of a condition (bccond1, bccond2) and its operation (bcop) come to before
// any event is looked at. Never and Always need no event. First and Second name the one code
// that decides. Both and Either need the events of the two codes.
enum class ConditionOutcome { Never, Always, First, Second, Both, Either };


// The operation 0 needs both codes to hold and the operation 1 needs one of them. A condition
// with any other operation is never met.
inline ConditionOutcome conditionOutcome(int cond1, int op, int cond2)
{
    const bool always1 = cond1 == ConditionAlways, never1 = cond1 == ConditionNever;
    const bool always2 = cond2 == ConditionAlways, never2 = cond2 == ConditionNever;
    if (op == 0)
    {
        if (never1 || never2)
            return ConditionOutcome::Never;
        if (always1)
            return always2 ? ConditionOutcome::Always : ConditionOutcome::Second;
        return always2 ? ConditionOutcome::First : ConditionOutcome::Both;
    }
    if (op == 1)
    {
        if (always1 || always2)
            return ConditionOutcome::Always;
        if (never1)
            return never2 ? ConditionOutcome::Never : ConditionOutcome::Second;
        return never2 ? ConditionOutcome::First : ConditionOutcome::Either;
    }
    return ConditionOutcome::Never;
}


// An order slot's break condition (o<N>bccond1/2, o<N>bcop, o<N>bcdel; docs/KNOWLEDGE.md 5.3).
// The unit checks it once a step, and only while the slot is its current order, so the
// condition is judged by what holds at that time. The first check at which the condition holds
// starts the delay. The first check after the delay ends the order, and that is the next check
// at the earliest. From then on the condition stays met: when the slot comes round again, its
// first check ends it.
class BreakCondition
{
public:
    // A term tells whether one of the condition's two codes holds at the moment.
    using Term = std::function<bool()>;

    // delay is the time in seconds between the check at which the condition holds and the end
    // of the order
    BreakCondition(Term first, int op, Term second, float delay) :
        m_first(std::move(first)),
        m_second(std::move(second)),
        m_op(op),
        m_delay(delay)
    {
    }

    // Checks the condition at the mission's time in seconds. Returns true if the order has to
    // end.
    bool check(float time)
    {
        switch (m_state)
        {
        case State::Open:
            if (holds())
            {
                m_state = State::Delayed;
                m_end = time + m_delay;
            }
            return false;
        case State::Delayed:
            if (time <= m_end)
                return false;
            m_state = State::Met;
            return true;
        case State::Met:
            break;
        }
        return true;
    }

    // Returns whether a check has ended the order. Every later check ends it too.
    bool isMet() const { return m_state == State::Met; }

private:
    enum class State { Open, Delayed, Met };

    bool holds() const
    {
        if (m_op == 0)
            return m_first() && m_second();
        if (m_op == 1)
            return m_first() || m_second();
        return false;
    }

    Term m_first;
    Term m_second;
    int m_op;
    float m_delay;
    State m_state = State::Open;
    float m_end = 0;
};


} // namespace fight


#endif // FIGHT_BREAKCONDITION_HPP
