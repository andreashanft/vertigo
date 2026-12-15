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

// When a unit has arrived at the point of an order: fight::hasArrived

#include "check.hpp"

#include "fight/arrival.hpp"


int main()
{
    using fight::Arrival;
    using fight::hasArrived;

    // A freighter is sent to a point 50 m over the ground and flies 60 m above that point. It
    // has arrived once it is within 20 m of the point on the map, although it never comes within
    // 20 m of the point in space.
    const Vector3D point(1800, 1600, 50);
    CHECK(hasArrived(Vector3D(1790, 1600, 110), point, 20, Arrival::OnTheMap));
    CHECK(!hasArrived(Vector3D(1790, 1600, 110), point, 20, Arrival::InSpace));
    CHECK(hasArrived(Vector3D(1790, 1600, -10), point, 20, Arrival::OnTheMap));

    // The height does not bring the freighter there either: 25 m away on the map is too far.
    CHECK(!hasArrived(Vector3D(1775, 1600, 50), point, 20, Arrival::OnTheMap));
    CHECK(!hasArrived(Vector3D(1800, 1625, 110), point, 20, Arrival::OnTheMap));

    // A boat has to come near the point in space, in every direction.
    CHECK(hasArrived(Vector3D(1790, 1600, 60), point, 20, Arrival::InSpace));
    CHECK(hasArrived(Vector3D(1800, 1600, 69), point, 20, Arrival::InSpace));
    CHECK(!hasArrived(Vector3D(1800, 1600, 71), point, 20, Arrival::InSpace));
    CHECK(!hasArrived(Vector3D(1785, 1585, 50), point, 20, Arrival::InSpace));

    // A unit exactly as far away as the radius has not arrived yet.
    CHECK(!hasArrived(Vector3D(1780, 1600, 50), point, 20, Arrival::InSpace));
    CHECK(!hasArrived(Vector3D(1780, 1600, 50), point, 20, Arrival::OnTheMap));

    return test::result();
}
