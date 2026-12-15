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


// A unit's armour and energy defence at the start of a mission: fight::startDefence

#include "check.hpp"

#include "fight/defence.hpp"

#include <limits>


using fight::Defence;
using fight::startDefence;


int main()
{
    // 100 % is the type's value
    Defence defence = startDefence(60000, 100);
    CHECK_EQUAL(defence.value, 60000);
    CHECK_EQUAL(defence.full, 60000);

    // below 100 % the unit starts damaged: the full value stays the type's
    defence = startDefence(60000, 60);
    CHECK_EQUAL(defence.value, 36000);
    CHECK_EQUAL(defence.full, 60000);
    defence = startDefence(1400, 10);
    CHECK_EQUAL(defence.value, 140);
    CHECK_EQUAL(defence.full, 1400);

    // 0 % leaves nothing of it
    defence = startDefence(25000, 0);
    CHECK_EQUAL(defence.value, 0);
    CHECK_EQUAL(defence.full, 25000);

    // above 100 % the full value grows with it
    defence = startDefence(60000, 250);
    CHECK_EQUAL(defence.value, 150000);
    CHECK_EQUAL(defence.full, 150000);
    defence = startDefence(2000, 1000);
    CHECK_EQUAL(defence.value, 20000);
    CHECK_EQUAL(defence.full, 20000);

    // the value of an indestructible type (10000000) stays high at the lowest percentage in use
    defence = startDefence(10000000, 10);
    CHECK_EQUAL(defence.value, 1000000);
    CHECK_EQUAL(defence.full, 10000000);

    // a value beyond an int stops at the highest int
    defence = startDefence(2000000000, 1000);
    CHECK_EQUAL(defence.value, std::numeric_limits<int>::max());
    CHECK_EQUAL(defence.full, std::numeric_limits<int>::max());

    return test::result();
}
