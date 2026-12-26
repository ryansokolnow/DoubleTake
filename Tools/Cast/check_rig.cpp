// Exercise the exact gameplay pose math and figure topology in a small process.
// No renderer or engine timing is inferred from the CPU sample at the end.
#include "Cast/PartyRig.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <map>
#include <numeric>
#include <string_view>

namespace
{
using namespace DoubleTakeCast;

unsigned currentLook = 0;
int currentStyle = 0, currentItem = 0, currentGesture = 0;
bool currentSelf = false;

void require(bool ok, const char* what)
{
    if (!ok)
    {
        std::fprintf(stderr, "FAIL %s. Look %u, outfit %d, local %d, gesture %d, item %d\n",
                     what,currentLook,currentStyle,currentSelf,currentGesture,currentItem);
        std::exit(1);
    }
}

void validate(const Frame& f)
{
    require(f.p.dot(f.p) < 260.f * 260.f, "finite joint position and bounded reach");
    for (V axis : {f.x,f.y,f.z}) require(std::abs(axis.dot(axis)-1) < .002f,"joint axes normalized");
    require(std::abs(f.x.cross(f.y).dot(f.z)-1) < .002f, "right-handed orthonormal pose");
}

void geometry(const Geometry& g)
{
    const auto count = g.vertices.size();
    require(count && count < std::numeric_limits<Index>::max(),"16-bit index space");
    require(!g.triangles.empty() && g.triangles.size()%3 == 0, "complete triangles");
    for (Index i : g.triangles) require(i < count,"vertex index");
    for (const auto& v : g.vertices)
    {
        require(v.a < JointCount && v.b < JointCount, "valid skin palette");
        require(v.weight >= 0 && v.weight <= 1, "valid skin weights");
        require(std::abs(v.n.dot(v.n)-1) < .001f,"unit bind normals");
        require(v.p.dot(v.p) < 125.f*125.f, "finite local geometry");
    }
}

void handTopology(const Rig& r, int wrist)
{
    // One connected skin, open only at the ring covered by the forearm.
    const auto& g = r.body;
    const auto part = [&](Index i)
    {
        return g.vertices[i].a >= wrist && g.vertices[i].a < wrist+16;
    };
    std::vector<int> component(g.vertices.size());
    std::iota(component.begin(),component.end(),0);
    const auto root = [&](int i)
    {
        while (component[i] != i) i=component[i];
        return i;
    };
    std::map<unsigned,std::pair<int,int>> edges;
    for (std::size_t k=0; k<g.triangles.size(); k+=3)
    {
        if (!part(g.triangles[k])) continue;
        for (int j=0; j<3; ++j)
        {
            const Index a = g.triangles[k+j], b = g.triangles[k+(j+1)%3];
            require(part(a) && part(b) && a != b,"complete hand triangle");
            auto& edge = edges[65536u*std::min(a,b)+std::max(a,b)];
            ++edge.first;
            edge.second += a < b ? 1 : -1;
            component[root(a)] = root(b);
        }
    }
    int boundary=0;
    for (const auto& [key,edge] : edges)
    {
        if (edge.first == 1)
        {
            const auto& a = g.vertices[key>>16];
            const auto& b = g.vertices[key&65535];
            require(a.a == wrist && b.a == wrist && a.p.x < -3 && b.p.x < -3,
                    "only the tucked wrist can have an open edge");
            ++boundary;
        }
        else require(edge.first == 2 && edge.second == 0,"consistent two-sided edge winding");
    }
    require(boundary == 22,"single wrist boundary count");
    int first=-1, count=0;
    for (std::size_t i=0; i<g.vertices.size(); ++i)
    {
        if (!part(Index(i))) continue;
        if (first < 0) first = root(int(i));
        require(first == root(int(i)),"no disconnected fingers or palm islands");
        ++count;
    }
    require(count == (r.style.firstPerson ? 1645 : 540),"expected hand detail level");
}

void appearance(const Rig& r, const Profile& base)
{
    const Profile& s = r.style;
    require(s.seed == currentLook && s.feminine == ((currentLook & 1) != 0),"manifest presentation parity");
    require(s.skin == base.skin && s.hair == base.hair && s.eyes == base.eyes &&
            s.hairstyle == base.hairstyle && s.jaw == base.jaw && s.brow == base.brow,
            "disguises preserve underlying identity");
    require(std::string_view(s.garment).size() && std::string_view(s.colour).size() &&
            std::string_view(s.accessory).size(), "available physical description");
    require(s.firstPerson ? s.size == 1 : s.size > .91f && s.size < 1.06f, "body scale");
    geometry(r.head);
    geometry(r.body);
    handTopology(r,LeftHand);
    handTopology(r,RightHand);
    require(!r.lips.empty() && (s.shades || !r.eyelids.empty()), "available expression targets");
    std::vector<bool> used(r.head.vertices.size());
    for (const auto* channel : {&r.lips,&r.eyelids})
    {
        for (auto p : *channel)
        {
            require(p.index < used.size() && !used[p.index], "independent expression streams");
            used[p.index] = true;
            require((r.head.vertices[p.index].p-p.sample(0)).length() < .0001f, "expression reset");
            require(p.motion.length() < 3, "bounded facial motion");
        }
    }
}

Frame eye(float pitch, float yaw, float lean, float height)
{
    const V x(std::cos(pitch)*std::cos(yaw),std::cos(pitch)*std::sin(yaw),std::sin(pitch));
    const V y(-std::sin(yaw),std::cos(yaw),0);
    return {{10.f+std::max(0.f,-pitch)*4.f,lean*32.f,height},x,y,x.cross(y)};
}

void pose(const Rig& r, const Input& in, bool atRest)
{
    for (const auto& b : r.bones) validate(b);
    validate(r.grip);
    validate(r.headPose);
    require(r.bones[LeftShoe].p.y+9.f < r.bones[RightShoe].p.y,"feet never cross");
    require(r.blink >= 0 && r.blink <= 1 && r.speech >= 0 && r.speech <= 1,"expression range");
    require((r.bones[RightHand].p-r.bones[RightUpper].p).length() < 58.f,"right IK reach");
    require((r.bones[LeftHand].p-r.bones[LeftUpper].p).length() < 58.f,"left IK reach");
    require((r.grip.p-r.bones[RightHand].p).length() < 19.f, "item socket bound to right hand");

    float deck = 1000, handTop = -1000;
    for (const Vertex& v : r.body.vertices)
    {
        V p,n;
        r.skin(v,p,n);
        require(p.dot(p) < 260.f*260.f, "finite animated vertices");
        require(std::abs(n.dot(n)-1) < .002f, "unit skinned normals");
        if (v.a == LeftShoe || v.a == RightShoe) deck = std::min(deck,p.z);
        if (v.a >= RightHand && v.a < HemBack)
        {
            p = p-r.grip.p;
            if (p.x*p.x+p.y*p.y < 7.6f*7.6f) handTop = std::max(handTop,p.z);
        }
    }
    if (atRest)
    {
        require(std::abs(deck) < .7f, "standing or seated sole near deck");
        if (in.held == EDTItem::Food || in.held == EDTItem::Tray || in.held == EDTItem::Towel)
        {
            const float bottom = in.held == EDTItem::Towel ? -4.42f : -1.1f;
            require(std::abs(handTop-bottom) < .42f, "flat item rests on palm");
            require(r.grip.z.dot(Up) > .995f,"plate remains level");
        }
        if (in.gesture == EDTGesture::Drink && in.held == EDTItem::Drink)
        {
            const V lip = r.grip.point({0,0,14.62f});
            require(lip.x < r.grip.p.x - 8, "glass tilted towards lips");
            require((lip-r.headPose.p).length() < 22, "raised glass near face");
        }
    }
}

void gripContacts(Rig& r)
{
    if (!r.style.firstPerson) return;
    // These are the authored prop dimensions from DTProps.cpp. Check the
    // settled grip against simple analytic surfaces, independently of metal,
    // bevels, decals and other small geometry added in the Unreal component.
    for (EDTItem item : {EDTItem::Invitation, EDTItem::Book, EDTItem::Radio,
                         EDTItem::Camera, EDTItem::Bottle, EDTItem::Drink})
    {
        for (bool focus : {false,true})
        {
            currentGesture = int(EDTGesture::Idle);
            currentItem = int(item);
            Input in;
            in.eye = eye(0,0,0,168);
            in.held = item;
            in.focus = focus;
            r.initialized = false;
            r.advance(in);
            float thumb=100, fingers=100;
            for (const Vertex& v : r.body.vertices)
            {
                if (v.a <= RightHand || v.a >= HemBack) continue;
                V p,n;
                r.skin(v,p,n);
                const V q = p-r.grip.p;
                p = {q.dot(r.grip.x),q.dot(r.grip.y),q.dot(r.grip.z)};
                const auto box = [&](float depth, float y, float width, float z, float height)
                {
                    return std::max({std::abs(p.x)-depth,std::abs(p.y-y)-width,std::abs(p.z-z)-height});
                };
                float gap=100;
                if (item == EDTItem::Invitation) gap = box(.18f,-5.1f,7.75f,3,5.15f);
                if (item == EDTItem::Book) gap = box(1.54f,0,7,0,9.5f);
                if (item == EDTItem::Radio) gap = box(2.18f,0,3.2f,0,7);
                if (item == EDTItem::Camera)
                {
                    // FYard::Soft rolls the handgrip corners with radius 1.5 cm.
                    const float x = std::max(0.f,std::abs(p.x)-1.8f);
                    const float y = std::max(0.f,std::abs(p.y)-.15f);
                    gap = std::max(std::hypot(x,y)-1.5f,std::abs(p.z+.2f)-3.65f);
                }
                if (item == EDTItem::Bottle) gap = std::hypot(p.x,p.y)-4;
                if (item == EDTItem::Drink) gap = std::hypot(p.x,p.y)-.34f;
                if (v.a >= RightHand+13) thumb = std::min(thumb,gap);
                else fingers = std::min(fingers,gap);
            }
            require(std::abs(thumb) < .63f && std::abs(fingers) < .73f,
                    "thumb and fingers near the physical grip surface");
        }
    }
}

void expressionCycle(Rig& r)
{
    Input in;
    in.dt = 1.f/60;
    in.eye = eye(0,0,0,168);
    bool closed = false, reopened = false, spoke = false;
    for (int i=0; i<480; ++i)
    {
        in.gesture = i<300 ? EDTGesture::Talk : EDTGesture::Idle;
        r.advance(in);
        closed |= r.blink > .98f;
        reopened |= closed && r.blink < .01f;
        spoke |= r.speech > .65f;
    }
    require(closed && reopened && spoke && r.speech == 0, "blink and speech settle");
}

void sample()
{
    constexpr int number = 32, frames = 64;
    using Stopwatch = std::chrono::steady_clock;
    const auto start = Stopwatch::now();
    std::vector<Rig> party;
    std::size_t count = 0;
    for (int i=0; i<number; ++i)
    {
        party.emplace_back(Profile(i*32341u,EDTOutfit(i%8),i==0));
        count += party.back().body.vertices.size();
        party.back().head = Geometry{};
    }
    std::vector<V> positions(count), normals(count);
    const auto ready = Stopwatch::now();
    Input in;
    in.dt = .033f;
    in.eye = eye(0,0,0,168);
    in.velocity = {157,0,0};
    float samplePoint = 0;
    for (int frame=0; frame<frames; ++frame)
    {
        int k=0;
        for (auto& r : party)
        {
            in.gesture = EDTGesture(r.style.seed%12);
            in.held = EDTItem(r.style.seed%11);
            r.advance(in);
            for (const auto& v : r.body.vertices)
            {
                r.skin(v,positions[k],normals[k]);
                ++k;
            }
        }
        samplePoint += positions[frame].z + normals[count-1-frame].z;
    }
    const auto end = Stopwatch::now();
    require(std::isfinite(samplePoint),"sample result");
    using Milliseconds = std::chrono::duration<double,std::milli>;
    std::printf("Standalone CPU sample for %d people, %zu body vertices\n",number,count);
    std::printf("  %.2f ms setup, %.3f ms per batch of %d poses and skins over %d batches\n",
                 Milliseconds(ready-start).count(),Milliseconds(end-ready).count()/frames,number,frames);
    std::puts("  Excludes engine components, render uploads, lighting and draw time.");
}
}

int main()
{
    unsigned people=0, poses=0;
    std::size_t maxHead=0, maxBody=0, maxTris=0;
    for (int i=0; i<8; ++i)
    {
        currentLook = i == 0 ? 0 : i == 7 ? 0x7fffffffu : (i*319561623u)&0x7fffffffu;
        const Profile base(currentLook,EDTOutfit::Guest,false);
        for (currentStyle=0; currentStyle<8; ++currentStyle)
        {
            for (bool self : {false,true})
            {
                currentSelf = self;
                Rig r(Profile(currentLook,EDTOutfit(currentStyle),self));
                appearance(r,base);
                gripContacts(r);
                maxHead = std::max(maxHead,r.head.vertices.size());
                maxBody = std::max(maxBody,r.body.vertices.size());
                maxTris = std::max(maxTris,(r.head.triangles.size()+r.body.triangles.size())/3);
                ++people;
                expressionCycle(r);
                for (currentGesture=0; currentGesture<12; ++currentGesture)
                {
                    for (currentItem=0; currentItem<11; ++currentItem)
                    {
                        Input in;
                        in.held = EDTItem(currentItem);
                        in.gesture = EDTGesture(currentGesture);
                        const bool seated = in.gesture == EDTGesture::Sit;
                        in.eye = eye(0,0,0,seated ? 121.f : 168.f);
                        r.initialized=false;
                        r.advance(in);
                        pose(r,in,in.gesture != EDTGesture::Dance);
                        ++poses;

                        const int mode = (currentGesture + currentItem + i)%5;
                        in.focus = true;
                        in.crouching = mode == 1;
                        in.airborne = mode == 2;
                        in.lean = ((i+currentItem)%2) ? 1.f : -1.f;
                        in.velocity = mode == 3 ? V(-160,230,0) : mode == 0 ? V(470,0,0) : V(0,-72,0);
                        in.motion = mode == 4 ? 0 : 1.5f;
                        in.eye = eye((mode%2 ? -1.36f : 1.26f),.15f*in.lean,in.lean,
                                     seated ? 121.f : in.crouching ? 114.f : 168.f);
                        for (float dt : {.016f,.052f,.25f,.88f})
                        {
                            in.dt=dt;
                            r.advance(in);
                            for (const auto& b : r.bones) validate(b);
                        }
                        pose(r,in,false);
                        ++poses;
                        in.held = EDTItem::None;
                        in.gesture = EDTGesture::Idle;
                        r.advance(in);
                        require(r.carrying == 0 && r.lastItem == EDTItem::None, "drop forgets prop");
                    }
                }
            }
        }
    }
    std::printf("PASS %u looks and outfits, %u fully skinned poses\n",people,poses);
    std::puts("PASS 256 hand topology checks and 768 settled first-person grip checks");
    std::printf("Peak head %zu, body %zu vertices, combined %zu triangles\n",maxHead,maxBody,maxTris);
    sample();
}
