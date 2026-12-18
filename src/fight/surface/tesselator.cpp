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

#include "tesselator.h"
#include "element.h"
#include "groundshape.hpp"
#include "surface.h"

#include <algorithm>
#include <cmath>
#include <deque>
#include <glm/geometric.hpp>
#include <glm/gtx/norm.hpp>


namespace fight {


namespace {

// the point of the triangle a, b, c that is nearest to p
Vector3D closestPoint(const Vector3D &p, const Vector3D &a, const Vector3D &b, const Vector3D &c)
{
    const Vector3D ab = b - a, ac = c - a, ap = p - a;
    const float d1 = glm::dot(ab, ap), d2 = glm::dot(ac, ap);
    if (d1 <= 0 && d2 <= 0)
        return a;
    const Vector3D bp = p - b;
    const float d3 = glm::dot(ab, bp), d4 = glm::dot(ac, bp);
    if (d3 >= 0 && d4 <= d3)
        return b;
    const float vc = d1*d4 - d3*d2;
    if (vc <= 0 && d1 >= 0 && d3 <= 0)
        return a + ab*(d1/(d1 - d3));
    const Vector3D cp = p - c;
    const float d5 = glm::dot(ab, cp), d6 = glm::dot(ac, cp);
    if (d6 >= 0 && d5 <= d6)
        return c;
    const float vb = d5*d2 - d1*d6;
    if (vb <= 0 && d2 >= 0 && d6 <= 0)
        return a + ac*(d2/(d2 - d6));
    const float va = d3*d6 - d5*d4;
    if (va <= 0 && d4 - d3 >= 0 && d5 - d6 >= 0)
        return b + (c - b)*((d4 - d3)/((d4 - d3) + (d5 - d6)));
    const float denominator = 1/(va + vb + vc);
    return a + ab*(vb*denominator) + ac*(vc*denominator);
}

}


Tesselator::Tesselator(Surface *surface) :
    m_surface(surface)
{
}


float Tesselator::heightAt(const Vector2D &pos) const
{
    const int x = int(std::floor(pos.x)), y = int(std::floor(pos.y));
    return cellHeight(m_surface->height(x, y), m_surface->height(x + 1, y), m_surface->height(x, y + 1), m_surface->height(x + 1, y + 1),
                      pos.x - x, pos.y - y);
}


float Tesselator::heightAt(const Vector2D &pos, Vector3D &normal) const
{
    const int x = int(std::floor(pos.x)), y = int(std::floor(pos.y));
    const float h00 = m_surface->height(x, y), h10 = m_surface->height(x + 1, y);
    const float h01 = m_surface->height(x, y + 1), h11 = m_surface->height(x + 1, y + 1);
    float alongX, alongY;
    cellSlope(h00, h10, h01, h11, pos.x - x, pos.y - y, alongX, alongY);
    normal = Vector3D(-alongX, -alongY, 1);
    return cellHeight(h00, h10, h01, h11, pos.x - x, pos.y - y);
}


float Tesselator::worldHeight(float x, float y) const
{
    const Vector3D &scale = m_surface->scale();
    return heightAt(Vector2D(x/scale.x, y/scale.y))*scale.z;
}


Vector3D Tesselator::worldNormal(float x, float y) const
{
    const Vector3D &scale = m_surface->scale();
    Vector3D normal;
    heightAt(Vector2D(x/scale.x, y/scale.y), normal);
    return glm::normalize(normal/scale);
}


// The sphere is tested at its lowest point: that may be no lower than the ground under the
// sphere's centre. With sides, the whole sphere is tested against the triangles of the ground
// around it, so it also meets a wall beside it, and the direction out is at right angles to the
// ground it meets.
float Tesselator::penetration(const Vector3D &center, float radius, bool sides, Vector3D &normal) const
{
    // nothing of the ground near the sphere reaches up to it
    const Vector3D &scale = m_surface->scale();
    const int x0 = int(std::floor((center.x - radius)/scale.x)), x1 = int(std::floor((center.x + radius)/scale.x));
    const int y0 = int(std::floor((center.y - radius)/scale.y)), y1 = int(std::floor((center.y + radius)/scale.y));
    float highest = -1e9f;
    for (int y = y0; y <= y1 + 1; y++)
        for (int x = x0; x <= x1 + 1; x++)
            highest = std::max(highest, m_surface->height(x, y)*scale.z);
    if (highest <= center.z - radius)
        return highest - (center.z - radius);

    if (!sides || radius < 0.01f)
    {
        normal = worldNormal(center.x, center.y);
        return worldHeight(center.x, center.y) - (center.z - radius);
    }

    float deepest = -1e9f;
    const int ownX = int(std::floor(center.x/scale.x)), ownY = int(std::floor(center.y/scale.y));
    const bool ownFirst = (center.x/scale.x - ownX) + (center.y/scale.y - ownY) <= 1;
    for (int y = y0; y <= y1; y++)
    {
        for (int x = x0; x <= x1; x++)
        {
            const Vector3D p00 = Vector3D(x, y, m_surface->height(x, y))*scale, p10 = Vector3D(x + 1, y, m_surface->height(x + 1, y))*scale;
            const Vector3D p01 = Vector3D(x, y + 1, m_surface->height(x, y + 1))*scale, p11 = Vector3D(x + 1, y + 1, m_surface->height(x + 1, y + 1))*scale;
            const Vector3D triangles[2][3] = { { p00, p10, p01 }, { p11, p01, p10 } };
            for (int i = 0; i < 2; i++)
            {
                const Vector3D &a = triangles[i][0], &b = triangles[i][1], &c = triangles[i][2];
                Vector3D plane = glm::normalize(glm::cross(b - a, c - a));
                if (plane.z < 0)
                    plane = -plane;
                const float above = glm::dot(center - a, plane);
                if (above <= 0)
                {
                    // the centre is in the ground already, under this triangle: out at right
                    // angles to it
                    if (x == ownX && y == ownY && (i == 0) == ownFirst && radius - above > deepest)
                    {
                        deepest = radius - above;
                        normal = plane;
                    }
                    continue;
                }
                const Vector3D way = center - closestPoint(center, a, b, c);
                const float distance = glm::length(way);
                if (distance > 1e-5f && radius - distance > deepest)
                {
                    deepest = radius - distance;
                    normal = way/distance;
                }
            }
        }
    }
    return deepest;
}


bool Tesselator::intersect(const Vector3D &start, const Vector3D &end, float radius, bool sides, Vector3D &position, Vector3D &normal) const
{
    // a sphere that starts in the ground leaves it along the direction out
    float depth = penetration(start, radius, sides, normal);
    if (depth > 0)
    {
        position = start;
        for (int i = 0; i < 16 && depth > 0; i++)
        {
            Vector3D out;
            // (without sides the depth is measured straight down)
            position += normal*(sides ? depth + 1e-4f : std::min(depth*normal.z + 1e-4f, std::max(0.5f*radius, 0.1f)));
            depth = penetration(position, radius, sides, out);
        }
        return true;
    }

    Vector3D ignored;
    if (penetration(end, radius, sides, ignored) <= 0)
        return false;

    Vector3D l = start;
    Vector3D r = end;
    while (glm::distance2(l, r) > 1e-4f)
    {
        const Vector3D m = glm::mix(l, r, 0.5f);
        if (penetration(m, radius, sides, ignored) > 0)
            r = m;
        else
            l = m;
    }
    position = l;
    penetration(r, radius, sides, normal);
    return true;
}


Vector3D Tesselator::shadingNormal(int x, int y, const Vector3D &scale) const
{
    auto height = [this](int x, int y) { return m_surface->height(x, y); };
    // the triangles around the point: one of the cell to the south-east, two each of the cells to
    // the south-west and the north-east, and one of the cell to the north-west
    static const struct { int cellX, cellY; float u, v; } triangles[] = {
        { 0, 0, 0.25f, 0.25f }, { -1, 0, 0.25f, 0.25f }, { -1, 0, 0.75f, 0.75f },
        { 0, -1, 0.25f, 0.25f }, { 0, -1, 0.75f, 0.75f }, { -1, -1, 0.75f, 0.75f },
    };
    Vector3D sum(0);
    for (const auto &triangle : triangles)
    {
        const int cx = x + triangle.cellX, cy = y + triangle.cellY;
        float alongX, alongY;
        cellSlope(height(cx, cy), height(cx + 1, cy), height(cx, cy + 1), height(cx + 1, cy + 1), triangle.u, triangle.v, alongX, alongY);
        sum += glm::normalize(Vector3D(-alongX, -alongY, 1)/scale);
    }
    return glm::normalize(sum)*m_surface->lightFactor(x, y);
}


void Tesselator::addCell(Element &element, const Vector3D &scale, int x, int y, int textureId, const Vector2D &t0, const Vector2D &tu, const Vector2D &tv) const
{
    const int first = element.numVertices(textureId);
    for (int v = 0; v < 2; v++)
        for (int u = 0; u < 2; u++)
            element.addVertex(textureId, Vector3D(x + u, y + v, m_surface->height(x + u, y + v))*scale, shadingNormal(x + u, y + v, scale),
                              t0 + tu*float(u) + tv*float(v));
    // the two triangles meet along the diagonal from the eastern to the southern corner
    element.addTriangle(textureId, first, first + 2, first + 1);
    element.addTriangle(textureId, first + 1, first + 2, first + 3);
}


void Tesselator::tesselate(Element &element, const Vector3D &scale, const std::vector<char> &textureMap, const std::vector<char> &textureDir, int mapping) const
{
    for (int y = element.rect().top(); y <= element.rect().bottom(); y++) {
        for (int x = element.rect().left(); x <= element.rect().right(); x++) {
            const int x1 = ((y & 0xff) << 8) + (x & 0xff);

            const std::uint8_t m = textureMap[x1];
            const std::uint8_t d = textureDir[x1];

            int texture = (m >> 2);

            switch (mapping) {
            case 0:
                if (texture == 9)
                    texture = 15;
                break;
            case 1:
                if (texture == 9)
                    texture = 15;
                else if (texture == 10)
                    texture = 16;
                break;
            case 2:
                if (texture == 9)
                    texture = 15;
                else if (texture == 11)
                    texture = 14;
                break;
            }

            const float subTextureX = (m & 0x01) ? 0.5f : 0.0f;
            const float subTextureY = (m & 0x02) ? 0.5f : 0.0f;
            int rotate = -2 + (d & 0x03);
            if (rotate < 0)
                rotate += 4;
            const bool flip = !(d & 0x04);

            const float margin = 0.002f;
            std::deque<Vector2D> texCoords;
            texCoords.emplace_back(0.5f + subTextureX - margin, 0.0f + subTextureY + margin);
            texCoords.emplace_back(0.0f + subTextureX + margin, 0.0f + subTextureY + margin);
            texCoords.emplace_back(0.0f + subTextureX + margin, 0.5f + subTextureY - margin);
            texCoords.emplace_back(0.5f + subTextureX - margin, 0.5f + subTextureY - margin);

            if (flip) {
                std::swap(texCoords[0], texCoords[1]);
                std::swap(texCoords[2], texCoords[3]);
            }

            for (; rotate > 0; rotate--)
            {
                texCoords.push_back(texCoords.front());
                texCoords.pop_front();
            }

            addCell(element, scale, x, y, texture, texCoords[1], texCoords[0] - texCoords[1], texCoords[2] - texCoords[1]);
        }
    }
}


} // namespace fight
