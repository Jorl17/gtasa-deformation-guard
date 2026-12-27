#pragma once
#include <cstdint>
#include <vector>

struct Limits {
    float minWidth = 0.75f;
    float minLength = 0.70f;
    float minHeight = 0.75f;
    float maxOutward = 0.35f;
    float maxCentre = 0.15f;
};

struct Node { float x, y, z, w; };
struct RestNode { float x, y, z; };

struct GuardResult {
    int moved = 0;         // points we moved back
    int broken = 0;        // points that were not numbers
    float worst = 0;       // furthest distance we moved a point back, in metres
    float largestDent = 0; // before the limits
    float width = 0;       // narrowest pair of sides before the limits, 1 = undamaged
};

// Keep every point of a car frame inside the limits. `cap` has the distance
// each point can move before it reaches the people in the car, and `centre`
// marks the points on the centre line, which have no such distance.
GuardResult limitFrame(Node* now, const RestNode* rest, const float* cap,
                       const uint8_t* centre, int count, const Limits& limits);

// A link between two points of a frame, as it is stored in the mod.
struct Link {
    int32_t a, b;
    float length;
    uint8_t other[0x1E];
    uint8_t intact;
    uint8_t last;
};
static_assert(sizeof(Link) == 0x2C, "the size of a link in the mod");

// The undamaged points and the links of a frame at the time its shape was saved.
struct FrameShape {
    std::vector<RestNode> rest;
    std::vector<Link> links;
};

// Move saved points from the undamaged shape they were saved with to the
// undamaged shape of the rebuilt frame, so that only the dents are kept. The
// two shapes differ when a door was open at one of the two moments. Return the
// largest difference between the shapes, in metres.
float moveToNewShape(Node* saved, const std::vector<RestNode>& before, const RestNode* after);

// Do the same for the saved length and state of every link. The points can be
// linked in different pairs in the two shapes, so we match the links by their
// points. `links` are the links of the rebuilt frame.
void moveLinksToNewShape(float* savedLengths, uint8_t* savedIntact, const Link* links, int count,
                         const FrameShape& before);
