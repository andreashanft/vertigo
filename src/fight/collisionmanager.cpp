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

#include "collisionmanager.h"
#include "spherecontact.hpp"
#include "objects/object.h"

#include <glm/geometric.hpp>
#include <algorithm>


namespace fight {


CollisionCache::CollisionCache()
{
}


void CollisionCache::addObject(Object *object, bool collision, const Vector3D &position, const Vector3D &normal)
{
    m_entries.emplace_back();
    CacheEntry &entry = m_entries.back();
    entry.object = object;
    entry.collision = collision;
    entry.position = position;
    entry.normal = normal;
}


bool CollisionCache::testObject(Object *object, bool &collision, Vector3D &position, Vector3D &normal)
{
    for (const CacheEntry &entry :  m_entries)
        if (entry.object == object)
        {
            collision = entry.collision;
            position = entry.position;
            normal = entry.normal;
            return true;
        }
    return false;
}


CollisionManager::CollisionManager()
{
}


void CollisionManager::addObject(Object *object)
{
    m_objects.push_back(object);
}


void CollisionManager::removeObject(Object *object)
{
    auto it = std::find(m_objects.begin(), m_objects.end(), object);
    (*it) = m_objects.back();
    m_objects.pop_back();
}


Object* CollisionManager::testCollision(const Vector3D &start, const Vector3D &end, float radius, Vector3D &position, Vector3D &normal, CollisionCache *collisionCache, const Object *ignore,
                                        const std::function<bool(const Object *)> &accept)
{
    return test(start, end, radius, position, normal, collisionCache, ignore, accept, false);
}


Object* CollisionManager::testShot(const Vector3D &start, const Vector3D &end, float radius, Vector3D &position, Vector3D &normal, CollisionCache *collisionCache, const Object *ignore,
                                   const std::function<bool(const Object *)> &accept)
{
    return test(start, end, radius, position, normal, collisionCache, ignore, accept, true);
}


Object* CollisionManager::test(const Vector3D &start, const Vector3D &end, float radius, Vector3D &position, Vector3D &normal, CollisionCache *collisionCache, const Object *ignore,
                               const std::function<bool(const Object *)> &accept, bool shot)
{
    Vector3D dir = end - start;
    float distance = glm::length(dir);
    dir /= distance;

    Object *collisionObject = NULL;
    for (Object *object : m_objects)
    {
        if (object == ignore || !object->isEnabled())
            continue;
        const float sphere = shot ? object->shotRadius() : 0;
        if ((sphere > 0 || object->box().test(end, radius)) && (!accept || accept(object)))
        {
            bool collision = false;
            float d;
            Vector3D pos, norm;

            if (sphere > 0)
                collision = sphereContact(start, dir, object->position(), radius + sphere, d, norm);
            else if (object->isStatic() && collisionCache)
            {
                if (collisionCache->testObject(object, collision, pos, norm))
                    d = glm::dot(pos - start, dir);
                else
                {
                    collision = object->intersect(start, dir, radius, d, norm);
                    collisionCache->addObject(object, collision, start + dir*d, norm);
                }
            }
            else
                collision = object->intersect(start, dir, radius, d, norm);

            if (collision && distance > d)
            {
                distance = d;
                position = start;
                if (distance > 0)
                    position += dir*distance;
                normal = norm;
                collisionObject = object;
            }
        }
    }
    return collisionObject;
}


Object* CollisionManager::testContact(const Vector3D &start, const Vector3D &end, float radius, Vector3D &position, Vector3D &normal, const Object *ignore,
                                      const std::function<bool(const Object *)> &accept)
{
    Vector3D dir = end - start;
    float distance = glm::length(dir);
    if (distance <= 0)
        return nullptr;
    dir /= distance;

    Object *contactObject = nullptr;
    for (Object *object : m_objects)
    {
        if (object == ignore || !object->isEnabled() || (accept && !accept(object)))
            continue;
        const float sphere = object->contactRadius();
        float d = 0;
        Vector3D norm;
        if (sphere > 0)
        {
            if (!sphereContact(start, dir, object->position(), radius + sphere, d, norm))
                continue;
        }
        else if (!object->box().test(end, radius) || !object->intersect(start, dir, radius, d, norm))
            continue;
        if (distance > d)
        {
            distance = d;
            position = start;
            if (distance > 0)
                position += dir*distance;
            normal = norm;
            contactObject = object;
        }
    }
    return contactObject;
}


} // namespace fight
