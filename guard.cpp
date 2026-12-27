#include "guard.h"
#include <algorithm>
#include <cmath>
#include <unordered_map>

GuardResult limitFrame(Node* now, const RestNode* rest, const float* cap,
                       const uint8_t* centre, int count, const Limits& limits)
{
    GuardResult result;
    if (count <= 0) return result;

    float halfWidth = 0, low = rest[0].z, front = rest[0].y, back = rest[0].y;
    for (int i = 0; i < count; i++) {
        halfWidth = std::max(halfWidth, std::fabs(rest[i].x));
        low = std::min(low, rest[i].z);
        front = std::max(front, rest[i].y);
        back = std::min(back, rest[i].y);
    }
    const float middle = (front + back) / 2;
    const float maxLengthways = (1 - limits.minLength) * (front - back) / 2;
    result.width = 1;

    for (int i = 0; i < count; i++) {
        const RestNode& r = rest[i];
        Node& n = now[i];
        if (!std::isfinite(n.x) || !std::isfinite(n.y) || !std::isfinite(n.z) || !std::isfinite(n.w)) {
            n = {r.x, r.y, r.z, r.z};
            result.broken++;
            continue;
        }

        const Node before = n;
        float dx = n.x - r.x, dy = n.y - r.y, dz = n.z - r.z;
        const float dent = std::sqrt(dx * dx + dy * dy + dz * dz);
        result.largestDent = std::max(result.largestDent, dent);

        const float reach = centre[i] ? limits.maxCentre : cap[i];
        if (dent > reach && reach >= 0) {
            const float scale = reach / dent;
            dx *= scale; dy *= scale; dz *= scale;
        }

        const float side = r.x < 0 ? -1.0f : 1.0f;
        if (std::fabs(r.x) > halfWidth * 0.5f)
            result.width = std::min(result.width, n.x * side / std::fabs(r.x));
        const float inward = (1 - limits.minWidth) * std::fabs(r.x);
        dx = side * std::clamp(dx * side, -std::max(inward, 0.05f), limits.maxOutward);

        const float end = r.y < middle ? -1.0f : 1.0f;
        dy = end * std::clamp(dy * end, -maxLengthways, limits.maxOutward);

        const float down = std::max((1 - limits.minHeight) * (r.z - low), 0.10f);
        dz = std::clamp(dz, -down, limits.maxOutward);

        // Leave the point exactly as it was unless a limit applied, so that
        // rounding does not change the shape a little on every call.
        const float x = r.x + dx, y = r.y + dy, z = r.z + dz;
        const float back2 = (x - before.x) * (x - before.x) + (y - before.y) * (y - before.y) +
                            (z - before.z) * (z - before.z);
        if (back2 < 1e-6f) continue;
        n = {x, y, z, z};
        result.moved++;
        result.worst = std::max(result.worst, std::sqrt(back2));
    }
    return result;
}

float moveToNewShape(Node* saved, const std::vector<RestNode>& before, const RestNode* after)
{
    float largest = 0;
    for (size_t i = 0; i < before.size(); i++) {
        const float dx = after[i].x - before[i].x, dy = after[i].y - before[i].y, dz = after[i].z - before[i].z;
        largest = std::max(largest, std::sqrt(dx * dx + dy * dy + dz * dz));
        saved[i].x += dx;
        saved[i].y += dy;
        saved[i].z += dz;
        saved[i].w += dz;
    }
    return largest;
}

static float distance(const RestNode& a, const RestNode& b)
{
    const float x = a.x - b.x, y = a.y - b.y, z = a.z - b.z;
    return std::sqrt(x * x + y * y + z * z);
}

static uint64_t pairKey(const Link& link)
{
    return uint64_t(uint32_t(std::min(link.a, link.b))) << 32 | uint32_t(std::max(link.a, link.b));
}

void moveLinksToNewShape(float* savedLengths, uint8_t* savedIntact, const Link* links, int count,
                         const FrameShape& before)
{
    std::unordered_map<uint64_t, const Link*> byPair;
    byPair.reserve(before.links.size());
    for (const Link& link : before.links) byPair[pairKey(link)] = &link;

    const int points = int(before.rest.size());
    for (int i = 0; i < count; i++) {
        savedLengths[i] = links[i].length;
        savedIntact[i] = links[i].intact;
        const auto found = byPair.find(pairKey(links[i]));
        if (found == byPair.end()) continue;
        const Link& old = *found->second;
        savedIntact[i] = old.intact;
        if (old.a < 0 || old.b < 0 || old.a >= points || old.b >= points) continue;
        const float dent = old.length - distance(before.rest[old.a], before.rest[old.b]);
        savedLengths[i] = std::max(0.0f, links[i].length + dent);
    }
}
