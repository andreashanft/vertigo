/***************************************************************************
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

#ifndef FIGHT_MINEHEIGHT_HPP
#define FIGHT_MINEHEIGHT_HPP

#include <algorithm>


namespace fight {


// The height of the lowest mine of a mission's mine entry, in metres.
//
// The original hangs it hei metres over its own ground in the middle of the cell (originalGround),
// which runs straight between the map's corners. Vertigo's ground is a spline (drawnGround) that
// can run above the original's, in a narrow canyon by several metres. So the mine rises as far as
// it must to keep the clearance over the drawn ground, or hei if hei is less than the clearance
// (docs/KNOWLEDGE.md 3.2)
inline float lowestMineHeight(float originalGround, float drawnGround, float hei, float clearance)
{
    return std::max(originalGround + hei, drawnGround + std::min(hei, clearance));
}


} // namespace fight


#endif // FIGHT_MINEHEIGHT_HPP
