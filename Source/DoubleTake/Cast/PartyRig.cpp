#include "Cast/PartyRig.h"
#include <algorithm>
#include <initializer_list>
#include <iterator>

namespace DoubleTakeCast
{
constexpr float Pi = 3.14159265359f;
inline constexpr float Rad = Pi / 180.f;
constexpr Color Gold = 0xe7bf72, Pearl = 0xfff8df, Ink = 0x141922;
constexpr Color Ivory = 0xf2ebd9, Chrome = 0xcccac3, Navy = 0x1b283b;

static float limit(float a, float low = 0, float high = 1) { return std::clamp(a, low, high); }
static float mix(float a, float b, float t) { return a + (b - a) * t; }
static V mix(V a, V b, float t) { return a + (b - a) * t; }
static float smooth(float a, float b, float t)
{
    const float u = limit((t - a) / (b - a));
    return u * u * (3 - 2*u);
}
static Color rgb(float r, float g, float b)
{
    return (Color(limit(r + .5f, 0, 255)) << 16) | (Color(limit(g + .5f, 0, 255)) << 8)
           | Color(limit(b + .5f, 0, 255));
}
static V channels(Color c) { return V(float(c>>16), float((c>>8)&255), float(c&255)); }
static Color tint(Color c, float f)
{
    const V v = channels(c) * f;
    return rgb(v.x, v.y, v.z);
}
static Color blend(Color a, Color b, float t)
{
    const V v = mix(channels(a), channels(b), t);
    return rgb(v.x, v.y, v.z);
}

// Positive pitch lifts the gaze. Roll is positive about the forward axis.
static Frame axes(V p, float yaw = 0, float pitch = 0, float roll = 0)
{
    const float cy = std::cos(yaw), sy = std::sin(yaw), cp = std::cos(pitch), sp = std::sin(pitch);
    const V x(cy * cp, sy * cp, sp), y(-sy, cy, 0), z = x.cross(y);
    const float cr = std::cos(roll), sr = std::sin(roll);
    return {p, x, y * cr + z * sr, z * cr - y * sr};
}

static Frame blendAxes(Frame a, Frame b, float t)
{
    if (t <= .0001f) return a;
    if (t >= .9999f) return b;
    const V x = mix(a.x, b.x, t).unit(a.x);
    const V z = x.cross(mix(a.y, b.y, t)).unit(a.z);
    return {mix(a.p, b.p, t), x, z.cross(x).unit(a.y), z};
}

// These values describe the look only and contain no controller or team data.
struct Dye
{
    Color color;
    const char* name;
};

struct Picker
{
    std::uint32_t seed;
    std::uint32_t next()
    {
        seed = seed * 747796405u + 2891336453u;
        const std::uint32_t n = ((seed >> ((seed >> 28) + 4)) ^ seed) * 277803737u;
        return (n >> 22) ^ n;
    }
    float fraction() { return float(next() >> 8) / 16777216.f; }
    float between(float low, float high) { return mix(low, high, fraction()); }
    template <typename T, std::size_t N>
    T pick(const T (&array)[N]) { return array[next() % N]; }
};

Profile::Profile(std::uint32_t look, EDTOutfit uniform, bool local)
{
    seed = look;
    outfit = uniform;
    firstPerson = local;
    feminine = (look & 1u) != 0;
    Picker r{look ^ 0xc2b2ae35u};
    size = r.between(.963f, 1.056f) * (feminine ? .956f : 1.f);
    width = r.between(.935f, 1.09f) * (feminine ? .922f : 1.f);
    if (local) size = 1.f;
    weight = r.between(.90f, 1.155f);
    jaw = r.between(.92f, 1.10f);
    brow = r.between(.95f, 1.035f);
    phase = r.fraction() * 2 * Pi;
    age = r.fraction();
    hue = r.between(.88f, 1.035f);
    const auto primary = r.next() % 3;
    const auto secondary = (primary + 1 + r.next() % 2) % 3;
    origin[primary] = r.between(.55f, .98f);
    origin[secondary] = 1.f - origin[primary];
    const Color skinPalette[3] = {0xe6b391, 0xdba481, 0x88543f};
    skin = tint(blend(skinPalette[primary], skinPalette[secondary], origin[secondary]), hue);
    const Color hairPalette[] = {0x251912, 0x1b1411, 0x2b211c, 0x463023, 0x181516,
                                  0x241b18, 0x433125, 0x835535, 0x70371d, 0xb38b56, 0xd9ae76};
    hair = r.pick(hairPalette);
    if (r.fraction() < origin[2] * .7f) hair = hairPalette[r.next() % 5];
    hair = blend(hair, 0xd6cab8, .72f * smooth(.76f, 1.f, age));
    const Color eyePalette[] = {0x53382c, 0x2c221b, 0x334d5d, 0x483323, 0x618078, 0x684f39};
    eyes = r.pick(eyePalette);
    beard = !feminine && r.fraction() < .4f;
    earrings = feminine && r.fraction() < .78f;
    hairstyle = r.next() % 5;
    silver = r.next() % 3 == 0;
    const Dye guestColors[] = {
        {0xeae4cf,"Ivory"}, {0xd8bd98,"Sand"}, {0x61a3a0,"Aqua"}, {0x20334d,"Navy"},
        {0x933747,"Wine"}, {0x253f3e,"Teal"}, {0xd68261,"Coral"}, {0x48698f,"Blue"},
        {0xd3e1e2,"Ice blue"}, {0xe3bac0,"Rose"}, {0x302736,"Plum"}, {0xeec47b,"Honey"}
    };
    const Dye chosen = r.pick(guestColors);
    shirt = chosen.color;
    colour = chosen.name;
    trousers = r.fraction() < .42f ? 0xe4ceb1 : (r.fraction() < .5f ? 0x232735 : 0x443a34);
    trim = silver ? Chrome : Gold;
    shoes = r.fraction() < .5f ? 0x3b261f : 0x211c1c;
    garment = "shirt";
    if (uniform == EDTOutfit::Guest)
    {
        dress = feminine && r.fraction() < .64f;
        jacket = !dress && r.fraction() < .44f;
        longSleeve = jacket || (!dress && r.fraction() < .4f);
        shades = r.fraction() < .31f;
        garment = dress ? "dress" : jacket ? "blazer" : "shirt";
    }
    else if (uniform == EDTOutfit::Security)
    {
        shirt = 0x19263c; trousers = 0x1e2736; trim = Gold; shoes = Ink;
        colour = "Navy"; garment = "security jacket"; jacket = longSleeve = true;
        shades = r.fraction() < .38f;
    }
    else if (uniform == EDTOutfit::Crew)
    {
        shirt = 0xf7f3e8; trousers = Navy; trim = 0x2d4872; shoes = Ivory;
        colour = "White"; garment = "deck polo";
    }
    else if (uniform == EDTOutfit::Chef)
    {
        shirt = 0xf7f4e9; trousers = 0x373739; trim = 0x983929;
        colour = "White"; garment = "chef coat"; longSleeve = true;
    }
    else if (uniform == EDTOutfit::Waiter)
    {
        shirt = 0x332f35; trousers = 0x24212a; trim = 0xcb9d63; shoes = Ink;
        colour = "Black"; garment = "waistcoat"; jacket = longSleeve = true;
    }
    else if (uniform == EDTOutfit::Performer)
    {
        shirt = silver ? 0xbac0c4 : 0xbc8854; trim = Ink; trousers = 0x261f2c;
        colour = silver ? "Silver" : "Bronze"; dress = feminine;
        jacket = longSleeve = !dress;
        garment = dress ? "gown" : "suit";
    }
    else if (uniform == EDTOutfit::Photographer)
    {
        shirt = 0x544939; trousers = 0x28252c; trim = 0xe9b781; shoes = 0x302b26;
        colour = "Olive"; garment = "field shirt";
    }
    else
    {
        shirt = 0x83333a; trousers = 0x2e2631; trim = Gold; jacket = longSleeve = true;
        colour = "Burgundy"; garment = "host blazer";
    }
    accessory = uniform == EDTOutfit::Chef ? "toque" : shades ? "sunglasses" :
                beard ? "beard" : earrings ? "earrings" :
                hairstyle == 2 ? "curls" : silver ? "silver watch" : "gold watch";
}

// Cross-section moving along local +Z, with optional blend into the next joint.
struct Ring
{
    float z, rx, ry;
    float x = 0, y = 0, tone = 1, blend = 0;
};

struct Tailor
{
    Geometry& g;
    int joint = Spine, nextJoint = Spine;
    V delta;
    Frame basis;

    explicit Tailor(Geometry& geometry) : g(geometry) {}

    void use(int id, Frame transform = {})
    {
        joint = id;
        nextJoint = id;
        delta = {};
        basis = transform;
    }

    void jointBlend(int next, V offset) { nextJoint = next; delta = offset; }

    int count() const { return int(g.vertices.size()); }
    void vertex(V p, Color color, float amount = 0)
    {
        g.vertices.push_back({basis.point(p), {}, color, (unsigned char)joint, (unsigned char)nextJoint, delta, amount});
    }
    void tri(int a, int b, int c)
    {
        g.triangles.push_back(Index(a));
        g.triangles.push_back(Index(b));
        g.triangles.push_back(Index(c));
    }
    void quad(int a, int b, int c, int d)
    {
        tri(a, b, c);
        tri(a, c, d);
    }
    void seam(int begin, int n)
    {
        for (int k = 0; k < n; ++k)
        {
            const int a = begin + k, b = begin + (k + 1) % n;
            quad(a, a+n, b+n, b);
        }
    }

    void loft(Color cloth, int n, std::initializer_list<Ring> rings, float folds = 0)
    {
        const int start = count();
        int j = 0;
        for (const Ring& row : rings)
        {
            const int begin = count();
            for (int k = 0; k < n; ++k)
            {
                const float a = k * (2 * Pi / n);
                const float fold = folds > 0 ? folds * std::sin(5*a + j*.71f) : 0;
                const float dx = row.x + (row.rx + fold) * std::cos(a);
                const float dy = row.y + (row.ry + fold) * std::sin(a);
                vertex({dx, dy, row.z}, tint(cloth, row.tone * (1 + .12f * fold)), row.blend);
            }
            if (j) seam(begin-n, n);
            ++j;
        }
        // Separate rings at the poles keep sharp cuffs reasonably flat.
        const int end = count() - n;
        for (int i = 1; i < n-1; ++i)
        {
            tri(start, start+i, start+i+1);
            tri(end, end+i+1, end+i);
        }
    }
    void ellipse(V center, V scale, Color c, int n = 10, int m = 6)
    {
        const int base = count();
        vertex(center - Up*scale.z, tint(c, .86f));
        for (int i = 1; i < m; ++i)
        {
            const float theta = Pi * i / m;
            const float r = std::sin(theta), z = -std::cos(theta);
            for (int k = 0; k < n; ++k)
            {
                const float a = k * (2*Pi/n);
                vertex(center + V(scale.x*r*std::cos(a), scale.y*r*std::sin(a), scale.z*z),
                       tint(c, 1 + std::min(0.f, z) * .14f));
            }
            if (i > 1) seam(count() - n*2, n);
        }
        const int top = count();
        vertex(center + Up*scale.z, c);
        const int end = top - n;
        for (int i = 0; i < n; ++i)
        {
            const int j = (i+1) % n;
            tri(base, base+1+i, base+1+j);
            tri(top, end+j, end+i);
        }
    }

    // A tapered, parallel-transported trim strip or lock of hair.
    struct Point { V p; float r; float tone = 1; };
    void sweep(Color c, std::initializer_list<Point> path, int n = 6, float aspect = 1)
    {
        if (path.size() < 2) return;
        V u = Up;
        const int base = count();
        for (const Point* q = path.begin(); q != path.end(); ++q)
        {
            const V a = (q == path.begin() ? q : q - 1)->p;
            const V b = (q + 1 == path.end() ? q : q + 1)->p;
            const V dir = (b-a).unit();
            if (std::abs(dir.dot(u)) > .995f) u = std::abs(dir.x) < .95f ? Forward : Right;
            const V v = dir.cross(u).unit(Right);
            u = v.cross(dir).unit();
            for (int k = 0; k < n; ++k)
            {
                const float t = 2*Pi*k/n;
                vertex(q->p + (u * (aspect*std::cos(t)) + v * std::sin(t)) * q->r,
                       tint(c, q->tone * (1 + .05f * std::cos(t))));
            }
            if (q != path.begin()) seam(count() - 2*n, n);
        }
        const int end = count() - n;
        for (int i = 1; i < n-1; ++i)
        {
            tri(base, base+i, base+i+1);
            tri(end, end+i+1, end+i);
        }
    }

    // Faced seams for collars, lapels and shirt details. A single mirrored
    // panel receives the same normals on both sides of the shirt opening.
    void panel(Color c, std::initializer_list<V> path)
    {
        if (path.size() < 3) return;
        const int start = count();
        for (V p : path) vertex(p, c);
        for (int i = start+1; i < count()-1; ++i)
        {
            const V a = g.vertices[i].p - g.vertices[start].p;
            const V b = g.vertices[i+1].p - g.vertices[start].p;
            if (a.cross(b).dot(basis.x) < 0) tri(start, i, i+1);
            else tri(start, i+1, i);
        }
    }

    // Unreal front faces are clockwise when viewed from outside.
    void normals()
    {
        auto& v = g.vertices;
        const auto& t = g.triangles;
        for (std::size_t i = 0; i < t.size(); i += 3)
        {
            Vertex& a = v[t[i]];
            Vertex& b = v[t[i+1]];
            Vertex& c = v[t[i+2]];
            const V normal = (c.p - a.p).cross(b.p - a.p);
            a.n = a.n + normal;
            b.n = b.n + normal;
            c.n = c.n + normal;
        }
        for (auto& a : v) a.n = a.secondaryNormal = a.n.unit(Forward);
    }
};
}
namespace DoubleTakeCast
{
#include "PartyFace.inl"
#include "PartyWardrobe.inl"
#include "PartyMotion.inl"

Rig::Rig(Profile appearance) : style(appearance)
{
    Tailor face(head);
    portrait(face, *this);
    face.normals();
    Tailor clothing(body);
    dressFigure(clothing, style);
    clothing.normals();
    hands(clothing, style, -1);
    hands(clothing, style, 1);
}

}
