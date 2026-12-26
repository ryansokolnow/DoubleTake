#pragma once

#include "DTTypes.h"

#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

// All figure construction is local, cosmetic and independent of the game clock.
// These small float transforms keep CPU skinning in centimetres near the origin.
// The same geometry and pose code is exercised by Tools/Cast without an editor.
namespace DoubleTakeCast
{
using Color = std::uint32_t; // sRGB 0xRRGGBB
using Index = std::uint16_t;

struct V
{
    float x = 0, y = 0, z = 0;
    constexpr V() = default;
    constexpr V(float X, float Y, float Z) : x(X), y(Y), z(Z) {}
    V operator+(V b) const { return {x + b.x, y + b.y, z + b.z}; }
    V operator-(V b) const { return {x - b.x, y - b.y, z - b.z}; }
    V operator-() const { return {-x, -y, -z}; }
    V operator*(float k) const { return {x * k, y * k, z * k}; }
    float dot(V b) const { return x * b.x + y * b.y + z * b.z; }
    V cross(V b) const { return {y*b.z-z*b.y, z*b.x-x*b.z, x*b.y-y*b.x}; }
    float length() const { return std::sqrt(dot(*this)); }
    V unit(V fallback = {0, 0, 1}) const
    {
        const float len = length();
        return len > .00001f ? *this * (1.f / len) : fallback;
    }
};

constexpr V Forward(1, 0, 0), Right(0, 1, 0), Up(0, 0, 1);
struct Frame
{
    V p, x = Forward, y = Right, z = Up;
    V rotate(V v) const { return x * v.x + y * v.y + z * v.z; }
    V point(V v) const { return p + rotate(v); }
    Frame compose(Frame b) const { return {point(b.p), rotate(b.x), rotate(b.y), rotate(b.z)}; }
};

// Axes point forward, right and up in the wearer's reference frame.
struct Input
{
    float dt = 0, motion = 1, lean = 0;
    Frame eye;
    V velocity;
    EDTGesture gesture = EDTGesture::Idle;
    EDTItem held = EDTItem::None;
    bool focus = false, crouching = false, airborne = false;
};

struct Profile
{
    bool feminine = false, firstPerson = false, jacket = false, dress = false;
    bool shades = false, beard = false, earrings = false, silver = false, longSleeve = false;
    float size = 1, width = 1, weight = 1, jaw = 1, brow = 1;
    float phase = 0, age = 0, hue = 0;
    float origin[3] = {};
    unsigned int seed = 0, hairstyle = 0;
    Color skin = 0, hair = 0, eyes = 0, shirt = 0, trim = 0, trousers = 0, shoes = 0;
    const char* garment = "";
    const char* colour = "";
    const char* accessory = "";
    EDTOutfit outfit = EDTOutfit::Guest;
    Profile(std::uint32_t look, EDTOutfit uniform, bool local);
};

// Identical joint graph for staff, guests and both playable teams.
// Each hand uses a separate metacarpal and three segments per finger.
enum Joint : unsigned char
{
    Spine = 0, Pelvis, LeftThigh, LeftShin, LeftShoe, RightThigh, RightShin, RightShoe,
    LeftUpper, LeftFore, RightUpper, RightFore, LeftHand,
    RightHand = LeftHand + 16, HemBack = RightHand + 16, HemFront, LeftCarpus, RightCarpus, JointCount
};

struct Vertex
{
    V p, n;
    Color color = 0;
    unsigned char a = 0, b = 0;
    V delta;
    float weight = 0;
    V secondaryNormal = {};
};

struct Geometry
{
    std::vector<Vertex> vertices;
    std::vector<Index> triangles;
};

struct ExpressionPoint
{
    Index index;
    V rest, motion;
    V sample(float weight) const { return rest + motion * weight; }
};

struct Rig
{
    Profile style;
    Geometry body, head;
    std::vector<ExpressionPoint> eyelids, lips;
    float blink = 0, speech = 0;
    std::array<Frame, JointCount> bones;
    Frame headPose, grip;
    float clock = 0, stride = 0, move = 0, crouch = 0, sitting = 0, inspecting = 0;
    float carrying = 0, talk = 0, dance = 0, wave = 0, sip = 0, work = 0, photo = 0;
    float call = 0, serve = 0, jumps = 0, run = 0, lean = 0;
    V drift;
    float hemSpread = 0;
    bool initialized = false;
    EDTItem lastItem = EDTItem::None;
    explicit Rig(Profile appearance);
    void advance(const Input& input);
    void drape(const Vertex& v, V& p, V& n) const;
    void skin(const Vertex& v, V& p, V& n) const
    {
        if (v.a == HemBack) { drape(v,p,n); return; }
        const Frame& j = bones[v.a];
        p = j.point(v.p);
        n = j.rotate(v.n);
        if (v.weight > 0)
        {
            const Frame& k = bones[v.b];
            p = p + (k.point(v.p + v.delta) - p) * v.weight;
            n = (n + (k.rotate(v.secondaryNormal) - n) * v.weight).unit(n);
        }
    }
};
}
