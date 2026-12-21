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

#ifndef SURFACE_TESSELATOR_H
#define SURFACE_TESSELATOR_H

#include <vector>
#include "util/geometry3d.h"

namespace fight {

class Element;
class Surface;

// The ground as the height map gives it: two flat triangles per cell (groundshape.hpp).
class Tesselator
{
public:
    explicit Tesselator(Surface *surface);

public:
    // the ground's height at a point of the map, both in the map's units (cells and heights)
    float heightAt(const Vector2D &pos) const;
    // the same, with the ground's normal in the map's units
    float heightAt(const Vector2D &pos, Vector3D &normal) const;
    // adds the triangles of the element's cells to it
    void tesselate(Element &element, const Vector3D &scale, const std::vector<char> &textureMap, const std::vector<char> &textureDir, int mapping) const;
    // Where a sphere of this radius first meets the ground on its way from start to end, in
    // metres. position is the last free place of its centre, normal points away from the ground.
    // Without sides, only the sphere's lowest point is tested, against the ground under its
    // centre. With sides, the whole sphere is tested against the ground's triangles.
    bool intersect(const Vector3D &start, const Vector3D &end, float radius, bool sides, Vector3D &position, Vector3D &normal) const;

private:
    // how far the sphere reaches into the ground (above 0 when it does), and the direction out
    float penetration(const Vector3D &center, float radius, bool sides, Vector3D &normal) const;
    float worldHeight(float x, float y) const;
    Vector3D worldNormal(float x, float y) const;
    // the vector that shades a point of the map: the normalised sum of the normalised normals of
    // the six triangles around it, as long as the share of the light the ground gets there
    Vector3D shadingNormal(int x, int y, const Vector3D &scale) const;
    void addCell(Element &element, const Vector3D &scale, int x, int y, int textureId, const Vector2D &t0, const Vector2D &tu, const Vector2D &tv) const;

private:
    Surface *m_surface;
};

} // namespace fight

#endif // SURFACE_TESSELATOR_H
