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

#ifndef FIGHT_OBJECT_H
#define FIGHT_OBJECT_H


#include "fight/boundingbox.h"
#include "fight/condition.h"
#include <memory>


namespace txt { class DesFile; }


namespace fight {


class Scenario;


class Object
{
public:
    Object(Scenario *scenario);
    Object(Scenario *scenario, txt::DesFile &file, float scale = 1/32.0f);
    Object(const Object& x) = delete;
    virtual ~Object() { }

public:
    void setEnabled(bool);
    void enable();
    void disable();
    bool isEnabled() const { return m_enabled; }
    // left out of the mission (difficulty): stays disabled
    bool isAbsent() const { return m_absent; }

    virtual void setPosition(const Vector3D &pos);
    const Vector3D& position() const { return m_position; }
    // A step of the mission begins: the object's way in it starts here.
    void stepBegins() { m_stepStart = m_position; m_stepped = true; }
    // Where the object is drawn: its position, moved on along its way in the mission's last step
    // by the part of a step the frame is ahead of that step (Scenario::setDrawAhead()). An
    // object made in that step is drawn where it is.
    Vector3D drawPosition() const { return m_position + drawShift(); }
    // how far that is from its position
    Vector3D drawShift() const;
    const BoundingBox& box() const { return m_box; }
    virtual Vector3D center() const { return (m_box.minPoint() + m_box.maxPoint())*0.5f; }
    // The radius of the sphere about the object's position that stands for it when two units
    // meet, or 0 for an object that is met by its shape (KNOWLEDGE.md 7.1).
    virtual float contactRadius() const { return 0; }
    // The radius of the sphere about the object's position that a shot or a torpedo hits, or 0
    // for an object that they hit by its shape (KNOWLEDGE.md 7.1).
    virtual float shotRadius() const { return 0; }
    bool isStatic() const { return m_static; }

    int kineticStrength() const { return m_kineticStrength; };
    int shockStrength() const { return m_shockStrength; };

    Condition* condEnable() { return &m_condEnable; }

public:
    virtual bool update(float elapsedTime);
    virtual void draw();
    // the object alone, in world coordinates, for the master monitor's picture of the target
    virtual void drawPreview() { draw(); }
    virtual bool intersect(const Vector3D &start, const Vector3D &dir, float radius, float &distance, Vector3D &normal);

protected:
    Scenario *m_scenario;

    bool m_enabled;
    bool m_absent = false;
    Vector3D m_position;
    Vector3D m_stepStart;       // the position when the mission's last step began...
    bool m_stepped = false;     // ...if the object was there then

    BoundingBox m_box;
    bool m_static;

    int m_kineticStrength;
    int m_shockStrength;

    ConditionEnable m_condEnable;
};


} // namespace fight


#endif // FIGHT_OBJECT_H
