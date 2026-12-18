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

#ifndef FIGHT_SURFACE_GROUNDSHAPE_HPP
#define FIGHT_SURFACE_GROUNDSHAPE_HPP


namespace fight {


// The ground inside one cell of the height map (docs/KNOWLEDGE.md 3.2).
//
// The ground runs straight between the map's points. Each cell is two triangles, which meet along
// the diagonal from the cell's eastern corner (x + 1, y) to its southern corner (x, y + 1). So the
// ground in the middle of a cell is the mean of those two corners, whatever the other two are.
//
// h00, h10, h01 and h11 are the heights of the corners (x, y), (x + 1, y), (x, y + 1) and
// (x + 1, y + 1). u and v run from 0 to 1 across the cell, along x and y.
inline float cellHeight(float h00, float h10, float h01, float h11, float u, float v)
{
    if (u + v <= 1)
        return h00 + u*(h10 - h00) + v*(h01 - h00);
    return h11 + (1 - u)*(h01 - h11) + (1 - v)*(h10 - h11);
}


// The slope of that ground along x and along y, in heights per cell.
inline void cellSlope(float h00, float h10, float h01, float h11, float u, float v, float &alongX, float &alongY)
{
    if (u + v <= 1)
    {
        alongX = h10 - h00;
        alongY = h01 - h00;
    }
    else
    {
        alongX = h11 - h01;
        alongY = h11 - h10;
    }
}


} // namespace fight


#endif // FIGHT_SURFACE_GROUNDSHAPE_HPP
