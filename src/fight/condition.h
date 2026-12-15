/***************************************************************************
 *  Copyright (C) 2010  Philipp Nordhus                                    *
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

#ifndef CONDITION_H
#define CONDITION_H


#include <vector>
#include "util/geometry3d.h"
#include "util/string.hpp"


namespace fight {


class Object;
class Scenario;
class Condition;


class ConditionEvent
{
public:
    ConditionEvent();

public:
    void addDependency(Condition *cond, bool positive = true);

public:
    virtual void complete();
    bool isCompleted() const { return m_completed; }
    // the mission makes something depend on it
    bool isUsed() const { return m_used || !m_dependInc.empty() || !m_dependDec.empty(); }
    // marks the event as one the mission depends on, for a condition that looks at the event
    // when it is checked instead of counting it
    void setUsed() { m_used = true; }

protected:
    bool m_completed;
    bool m_used = false;
    std::vector<Condition *> m_dependInc;
    std::vector<Condition *> m_dependDec;
};


class Condition : public ConditionEvent
{
    friend class ConditionEvent;

public:
    Condition(Scenario *scenario, int limit = 0);

public:
    void setLimit(int limit);
    int limit() const { return m_limit; }
    void tryComplete();
    void inc();
    void dec();
    void setDelay(int delay);

public:

protected:
    Scenario *m_scenario;
    int m_current;
    int m_limit;
    int m_delay;
};


class ConditionSuccess : public Condition
{
public:
    ConditionSuccess(Scenario *scenario);

public:
    void complete();
};


class ConditionFailure : public Condition
{
public:
    ConditionFailure(Scenario *scenario);

public:
    void complete();
    // true once the "mission failed" message has had time to play and the mission should end
    bool ended() const { return m_ended; }

private:
    bool m_ended;
};


class ConditionEnable : public Condition
{
public:
    ConditionEnable(Scenario *scenario, Object *object);

public:
    void complete();

private:
    Object *m_object;
};


// An area of the map (typ 2060) that the player enters (docs/KNOWLEDGE.md 2.5). The area is a
// rectangle with one corner at x, y: it reaches dimx from there towards greater x and dimy
// towards smaller y, and from minz to maxz over the ground. All lengths are in metres.
class ConditionSpace : public ConditionEvent
{
public:
    ConditionSpace(Scenario *scenario, int x, int y, int dimx, int dimy, int minz, int maxz);

public:
    Condition* condEnable() { return &m_condEnable; }
    // completes the event if the area is enabled and the point lies in it; height is the
    // point's height over the ground
    void test(float x, float y, float height);

private:
    int m_x;
    int m_y;
    int m_dimx;
    int m_dimy;
    int m_minz;
    int m_maxz;
    Condition m_condEnable;
};


class ConditionRadio : public Condition
{
public:
    ConditionRadio(Scenario *scenario, const Vector3D &pos, const String &text);

public:
    const Vector3D& pos() const { return m_pos; }
    const String& text() const { return m_text; }
    float time() const { return m_time; }

public:
    void complete();

private:
    Vector3D m_pos;
    String m_text;
    float m_time;
};


} // namespace fight


#endif // CONDITION_H
