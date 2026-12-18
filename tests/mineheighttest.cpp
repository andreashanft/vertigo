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


// The height of a mine entry's lowest mine: fight::lowestMineHeight

#include "check.hpp"

#include "fight/mineheight.hpp"


using fight::lowestMineHeight;


int main()
{
    // where Vertigo's ground is the original's, the mine hangs hei metres over it
    CHECK_EQUAL(lowestMineHeight(25.875f, 25.875f, 12.0f, 2.4f), 37.875f);

    // Vertigo's ground below the original's changes nothing
    CHECK_EQUAL(lowestMineHeight(135.0f, 126.0f, 40.0f, 2.4f), 175.0f);

    // Vertigo's ground above the original's, but the mine still clear of it: the original's height
    CHECK_EQUAL(lowestMineHeight(25.875f, 35.0f, 12.0f, 2.4f), 37.875f);

    // the mine would be closer to Vertigo's ground than the clearance, or under it: it rises
    CHECK_EQUAL(lowestMineHeight(82.0f, 90.0f, 10.0f, 2.5f), 92.5f);
    CHECK_EQUAL(lowestMineHeight(50.0f, 70.0f, 10.0f, 2.5f), 72.5f);

    // a mine that the mission hangs lower than the clearance keeps its own height over the ground
    CHECK_EQUAL(lowestMineHeight(50.0f, 50.0f, 1.0f, 2.5f), 51.0f);
    CHECK_EQUAL(lowestMineHeight(50.0f, 60.0f, 1.0f, 2.5f), 61.0f);
    CHECK_EQUAL(lowestMineHeight(50.0f, 50.0f, 0.0f, 2.5f), 50.0f);

    return test::result();
}
