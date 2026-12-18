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

#ifndef FIGHT_SIMPLEOBJECT_H
#define FIGHT_SIMPLEOBJECT_H


#include "activeobject.h"


namespace fight {


class Scenario;
class Module;


class SimpleObject : public ActiveObject
{
public:
    SimpleObject(Scenario *scenario, txt::DesFile &file, const ObjectInfo &info, float scale = 1/32.0f);

public:
    // turns the model about the vertical; a yaw turns it clockwise, as a boat's heading does
    void setYaw(float yaw);

public:
    void draw();
    bool intersect(const Vector3D &start, const Vector3D &dir, float radius, float &distance, Vector3D &normal);
    // the hull's box in its own frame
    const BoundingBox& localBox() const { return m_localBox; }

protected:
    // The sphere of the hull about the object's position: the distance of the hull's farthest
    // point from the model's origin, times the object file's [Collision] RadiusScale. 0 without
    // a model. The classes that meet other units as spheres return it as contactRadius().
    float hullSphere() const { return m_hullSphere; }
    // the distance of the hull's farthest point from the model's origin; 0 without a model
    float modelRadius() const { return m_modelRadius; }

protected:
    Module *m_base;
    float m_scale;
    float m_hullSphere = 0;
    float m_modelRadius = 0;
    float m_yaw = 0;
    BoundingBox m_localBox; // m_box before it is turned and moved to the object's position
};


} // namespace fight


#endif // FIGHT_SIMPLEOBJECT_H
