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

#ifndef FIGHT_DEFENCE_HPP
#define FIGHT_DEFENCE_HPP


#include <algorithm>
#include <limits>


namespace fight {


// A unit's armour or its energy defence: what is left of it and its full value. The target
// display and the damage effects measure the first against the second.
struct Defence
{
    int value;
    int full;
};


// A unit's armour or energy defence at the start of a mission. The scenario gives it in percent
// of the value of the unit's type (inte and eint; docs/KNOWLEDGE.md 2.3). Below 100 % the unit
// starts damaged, and its full value stays the type's. From 100 % on the full value grows with
// it. The value never exceeds what an int holds.
inline Defence startDefence(int typeValue, int percent)
{
    const long long scaled = (long long)typeValue*percent/100;
    const int value = int(std::min<long long>(std::numeric_limits<int>::max(), scaled));
    return { value, std::max(value, typeValue) };
}


} // namespace fight


#endif // FIGHT_DEFENCE_HPP
