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
// sphere's centre. With sides, sixteen points of its lower half around that are tested too, each
// against the ground under it, so the sphere also meets a wall beside it.
float Tesselator::penetration(const Vector3D &center, float radius, bool sides, Vector3D &normal) const
{
    // nothing of the ground near the sphere reaches up to it
    const Vector3D &scale = m_surface->scale();
    const int x0 = int(std::floor((center.x - radius)/scale.x)), x1 = int(std::floor((center.x + radius)/scale.x)) + 1;
    const int y0 = int(std::floor((center.y - radius)/scale.y)), y1 = int(std::floor((center.y + radius)/scale.y)) + 1;
    float highest = -1e9f;
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++)
            highest = std::max(highest, m_surface->height(x, y)*scale.z);
    if (highest <= center.z - radius)
        return highest - (center.z - radius);

    float deepest = worldHeight(center.x, center.y) - (center.z - radius);
    normal = worldNormal(center.x, center.y);
    if (!sides || radius < 0.01f)
        return deepest;
    static const float rings[] = { 0.6f, 0.95f };
    for (const float ring : rings)
    {
        const float reach = ring*radius;
        const float below = std::sqrt(radius*radius - reach*reach);
        for (int i = 0; i < 8; i++)
        {
            const float angle = i*0.78539816f;
            const Vector2D offset(reach*std::cos(angle), reach*std::sin(angle));
            const float depth = worldHeight(center.x + offset.x, center.y + offset.y) - (center.z - below);
            if (depth > deepest)
            {
                deepest = depth;
                normal = glm::normalize(Vector3D(-offset.x, -offset.y, below));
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
            position += normal*std::min(depth*normal.z + 1e-4f, std::max(0.5f*radius, 0.1f));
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
