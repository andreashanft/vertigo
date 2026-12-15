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

#ifndef FIGHT_ARRIVAL_HPP
#define FIGHT_ARRIVAL_HPP

#include "util/geometry3d.h"

#include <glm/geometric.hpp>

namespace fight {

// How a unit's distance from the point of an order is measured. A boat has to come near the point
// in space. A big ship and a ground vehicle only have to come near it on the map: how far above or
// below the point they are does not count.
enum class Arrival { InSpace, OnTheMap };

// Whether a unit at position has arrived at point. It has arrived once its distance from the
// point is below radius.
inline bool hasArrived(const Vector3D &position, const Vector3D &point, float radius, Arrival arrival)
{
    const Vector3D way = point - position;
    return (arrival == Arrival::OnTheMap ? glm::length(Vector2D(way)) : glm::length(way)) < radius;
}

} // namespace fight

#endif // FIGHT_ARRIVAL_HPP
