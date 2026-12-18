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


// The ground inside one cell of the height map: fight::cellHeight and fight::cellSlope

#include "check.hpp"

#include "fight/surface/groundshape.hpp"


using fight::cellHeight;
using fight::cellSlope;


int main()
{
    // the corners of a cell of S02205's canyon: the floor at 23 and the wall's top at 216
    const float h00 = 216, h10 = 23, h01 = 216, h11 = 23;

    // the ground meets the map's points
    CHECK_EQUAL(cellHeight(h00, h10, h01, h11, 0, 0), 216.0f);
    CHECK_EQUAL(cellHeight(h00, h10, h01, h11, 1, 0), 23.0f);
    CHECK_EQUAL(cellHeight(h00, h10, h01, h11, 0, 1), 216.0f);
    CHECK_EQUAL(cellHeight(h00, h10, h01, h11, 1, 1), 23.0f);

    // it runs straight along the cell's edges
    CHECK_EQUAL(cellHeight(h00, h10, h01, h11, 0.5f, 0), 119.5f);
    CHECK_EQUAL(cellHeight(h00, h10, h01, h11, 1, 0.25f), 23.0f);

    // the middle of a cell is the mean of its eastern and southern corners, whatever the other
    // two are: a mine hangs over that height
    CHECK_EQUAL(cellHeight(255, 23, 38, 255, 0.5f, 0.5f), 30.5f);
    CHECK_EQUAL(cellHeight(0, 23, 38, 0, 0.5f, 0.5f), 30.5f);

    // the two triangles meet along the diagonal between those corners without a step
    CHECK_EQUAL(cellHeight(255, 23, 38, 0, 0.25f, 0.75f), 34.25f);
    CHECK(cellHeight(255, 23, 38, 0, 0.2501f, 0.75f) - 34.25f < 0.05f && cellHeight(255, 23, 38, 0, 0.2501f, 0.75f) - 34.25f > -0.05f);
    CHECK(cellHeight(255, 23, 38, 0, 0.2499f, 0.75f) - 34.25f < 0.05f && cellHeight(255, 23, 38, 0, 0.2499f, 0.75f) - 34.25f > -0.05f);

    // each triangle has its own slope: the north-western one from the corner (x, y), the
    // south-eastern one from the corner (x + 1, y + 1)
    float alongX, alongY;
    cellSlope(10, 30, 50, 100, 0.25f, 0.25f, alongX, alongY);
    CHECK_EQUAL(alongX, 20.0f);
    CHECK_EQUAL(alongY, 40.0f);
    cellSlope(10, 30, 50, 100, 0.75f, 0.75f, alongX, alongY);
    CHECK_EQUAL(alongX, 50.0f);
    CHECK_EQUAL(alongY, 70.0f);

    // a flat cell has no slope
    cellSlope(7, 7, 7, 7, 0.5f, 0.5f, alongX, alongY);
    CHECK_EQUAL(alongX, 0.0f);
    CHECK_EQUAL(alongY, 0.0f);

    return test::result();
}
