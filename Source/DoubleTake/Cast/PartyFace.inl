// Included inside DoubleTakeCast by PartyRig.cpp.
#include "HeadData.inl"

static void hairStyle(Tailor& t, const Profile& s)
{
    const Color c = s.hair;
    const bool curls = s.hairstyle == 2;
    const bool longHair = s.feminine && (s.hairstyle == 0 || s.hairstyle == 4);
    const bool bun = s.feminine && s.hairstyle == 1;
    const bool crop = !s.feminine && s.hairstyle == 4;
    const bool chef = s.outfit == EDTOutfit::Chef;
    const bool quiff = !chef && !s.feminine && s.hairstyle == 1;
    const bool fringe = !chef && s.hairstyle == 3;
    const bool parting = !chef && s.hairstyle == 0;
    const float bulk = chef || crop ? .19f : curls ? 1.72f : longHair ? .94f :
                       bun ? .23f : fringe ? 1.1f : quiff ? .65f : .43f;
    const float skull = s.feminine ? .95f : 1;
    const float centre = s.feminine ? -6.3f : -7.55f;
    const float part = (s.seed & 4u) ? -1.f : 1.f;
    const float front = 5.4f + s.age * .95f + (crop ? 1.1f : fringe ? -1.36f : 0.f);
    // Preserve the natural forehead and ears. The hidden crown tucks under
    // the hair so blended skull shapes cannot poke through a close crop.
    for (auto& vertex : t.g.vertices)
    {
        V& p = vertex.p;
        if (p.z < 1.21f) continue;
        const float behind = smooth(-2.31f, -8.6f, p.x);
        const float under = smooth(1.36f,5.89f,p.z) * behind + .75f*smooth(7.28f,9.26f,p.z);
        p = mix(p,{centre,0,1.35f},.198f*limit(under));
    }
    Picker r{s.seed + 0xa9312u};
    auto position = [&](float theta, float u, float raise)
    {
        const float f = std::cos(theta);
        const float atSides = smooth(.85f, .14f, f);
        const float temple = std::exp(-std::pow((f-.24f)*10.f, 2.f));
        const float lateral = std::sin(theta)*part;
        const float frontBand = smooth(.1f,.96f,f);
        const float partLine = std::exp(-std::pow((lateral-.61f)*7.9f,2.f)) * frontBand;
        const float fade = .54f*std::sin(theta*4)*part + .11f*std::sin(13*theta);
        const float edge = mix(.48f,front,1-atSides) + fade - 2.34f*temple
                           - 6.7f*smooth(.04f,-.54f,f) - (curls ? 1.04f : 0.f)
                           + (parting ? 1.41f*partLine : 0.f)
                           + (crop ? 1.07f*std::sin(Pi*atSides) : 0.f)
                           - (fringe ? frontBand*(1.12f+.9f*std::sin(5*theta)) : 0.f);
        const float angle = std::acos(limit((edge-1.35f)/10.3f,-.96f,.96f)) * (1-u);
        const float sweep = (parting ? -1.34f : fringe ? 1.08f : .47f) * u * (1-u) * part;
        const float radial = std::sin(angle);
        const float ridge = curls ? .41f * std::sin(13*theta + std::sin(19*u)) * std::cos(16*u)
                                  : .14f * std::sin(19*theta + u*11);
        float volume = ridge + bulk + raise;
        if (parting) volume += frontBand*(.75f-.97f*partLine-.42f*lateral);
        if (quiff) volume += frontBand*(2.18f-.61f*lateral)*std::sin(Pi*u);
        if (fringe) volume += frontBand*.52f*(1+std::sin(5*theta+.7f));
        const float thick = mix(volume,bulk,smooth(.59f,.998f,u)) * smooth(-.10f, .17f, u);
        const float x = centre + (10.9f*skull + thick + .28f*f) * radial * std::cos(theta + sweep);
        const float y = (7.6f*s.brow + thick) * radial * std::sin(theta + sweep);
        const float z = 1.35f + (10.12f * (s.feminine ? .98f : 1.f) + thick)
                         * std::cos(angle) - .58f*std::max(0.f,-f) * radial;
        return V(x, y, z);
    };
    const int n = curls || quiff || fringe ? 43 : 35, rows = curls ? 14 : 11;
    for (int row = 0; row <= rows; ++row)
    {
        const float u = .998f * row / rows;
        for (int col = 0; col < n; ++col)
        {
            const float a = 2*Pi*col/n;
            const V p = position(a,u,0);
            const float texture = .97f + .12f*std::sin(19*a + u*11) + r.between(-.06f,.07f);
            const float shadow = .82f + .19f*smooth(0,.4f,u);
            const float fade = crop ? .42f*(1-smooth(.19f,.62f,u)) : 0.f;
            t.vertex(p,blend(tint(c,texture*shadow),s.skin,fade));
        }
        if (row) t.seam(t.count()-2*n,n);
    }
    // Taper into the scalp, leaving no suspended fringe over the ears.
    const int rim = t.count() - (rows+1)*n;
    for (int i=0; i<n; ++i)
    {
        const V q = t.g.vertices[rim+i].p;
        t.vertex(mix(q, {centre,0,1}, .21f), tint(c,.7f));
    }
    const int low = t.count()-n;
    for (int i=0; i<n; ++i)
    {
        const int j = (i+1)%n;
        t.quad(low+i,rim+i,rim+j,low+j);
    }

    if (!crop && !chef)
    {
        if (curls)
        {
            for (int i=0; i<32; ++i)
            {
                const float a = 2*Pi*i/32;
                const float top = r.between(.36f,.65f);
                const float fall = r.between(.37f,1.68f);
                const float w = i%2 ? -.062f : .062f;
                t.sweep(tint(c,r.between(.81f,1.31f)), {
                    {position(a,.02f,-.14f) - Up*fall,.24f,.74f},
                    {position(a+w,.07f,.48f) - Up*fall*.84f,.71f,.95f},
                    {position(a-w,.18f,.43f),.91f,1.24f},
                    {position(a+w,top*.61f,.17f),.79f},
                    {position(a-w,top*.82f,.51f),.74f,1.14f},
                    {position(a+.1f,top,-.83f),.29f}},5);
            }
        }
        else
        {
            // Swept locks follow the local part. The leading ends form a
            // loose fringe, while the back tracks the crown into the nape.
            for (int i=0; i<24; ++i)
            {
                const float a = (2*Pi*i/24 + .37f) * part;
                const float high = r.between(.16f,.53f);
                const float direction = part * (parting ? (std::sin(a)*part < .59f ? -.96f : .57f) : .67f);
                const float forward = smooth(.32f,.96f,std::cos(a));
                const float ends = fringe ? r.between(.63f,1.73f)*forward : r.between(.0f,.43f)*forward;
                const V tip = position(a-.13f*direction,0,-.13f) - Up*ends;
                t.sweep(tint(c,r.between(.83f,1.21f)), {
                    {tip,.084f,.69f}, {position(a,.098f,.06f)-Up*(.51f*ends),.45f,.92f},
                    {position(a+.08f*direction,.26f,high),.62f,1.12f},
                    {position(a+.24f*direction,.45f,high*.67f),.52f,1.18f},
                    {position(a+.48f*direction,.73f,-.29f),.14f}},5);
            }
        }
        if (longHair || (s.feminine && curls))
        {
            const float length = curls ? 13.f : s.hairstyle == 4 ? 22.f : 15.f;
            const float turn = curls ? 1.44f : s.hairstyle == 4 ? .93f : .69f;
            for (int i=0; i<19; ++i)
            {
                const float a = 1.37f + (2*Pi-2.74f)*i/18 + .056f*part;
                const float x = centre + 9.66f*std::cos(a), y = 7.46f*std::sin(a);
                const float len = length + r.between(-1.41f,1.23f) + std::cos(a*3)*.47f;
                const float arc = .47f*std::sin(a*4);
                const float off = std::cos(a*5)*turn;
                const float side = std::sin(a);
                const float point = s.hairstyle == 4 ? .45f : .73f;
                t.sweep(tint(c,r.between(.83f,1.19f)), {
                    {position(a,.49f,-1.1f),.75f},
                    {position(a,.30f,-.51f),1.21f,1.1f},
                    {{x-.09f,y*.99f,1.1f},1.51f,1.18f},
                    {{x-.74f-arc,y*1.09f,-3.16f},1.63f,1.08f},
                    {{x-1.24f+off,y*1.09f+arc,-len*.54f},1.68f,.89f},
                    {{x-1.48f-off*.61f,y*1.11f,-len*.77f},1.51f,.91f},
                    {{x+off*.56f,y*1.11f-.41f*side,-len*.95f},1.31f,1.03f},
                    {{x+.51f+off*.75f,y*1.12f-.76f*side,-len},point,.88f}},6);
            }
        }
        if (bun)
        {
            t.ellipse({-16.1f,0,2.6f},{4.3f,5.4f,4.5f},c,13,8);
            for (int i=0; i<7; ++i)
            {
                const float a = 2*Pi*i/7;
                t.sweep(tint(c,1.25f), {
                    {{-16.3f,4.6f*std::sin(a),2.4f+4.2f*std::cos(a)},.48f},
                    {{-19.4f,3.2f*std::sin(a+.4f),2.2f+3.f*std::cos(a+.4f)},.66f},
                    {{-20.1f,0,2.2f},.45f}},6);
            }
        }
    }
    if (chef)
    {
        t.loft(Ivory,24,{{3.35f,10.9f,8.2f,-7,0,.87f},{3.6f,11.1f,8.4f,-7},
                         {9,11.2f,8.5f,-7},{9.5f,11.1f,8.3f,-7,0,.86f}});
        t.loft(Pearl,32,{{8.6f,10.5f,8.1f,-7},{11,12.6f,9.7f,-7},{15,12.3f,9.5f,-7},
                         {17.7f,11,8.6f,-7},{18,9.9f,7.9f,-7}},.42f);
    }
}

static V shapeOffset(const FFaceDelta& delta, const Profile& s)
{
    V result;
    for (int i=0; i<3; ++i)
    {
        const auto& d = delta.offset[i];
        result = result + V(d[0],d[1],d[2]) * (.01f * s.origin[i]);
    }
    return result;
}

static void portrait(Tailor& t, Rig& model)
{
    const Profile& s = model.style;
    const int start = s.feminine ? 3 : 0;
    const float intensity = s.hue;
    const float brighten = .31f * s.origin[2];
    const float spread = s.brow;
    float eyes = 0;
    for (int j=0; j<3; ++j) eyes += .01f * EyeSpans[start+j] * s.origin[j];
    eyes *= spread;
    for (std::size_t i=0; i<std::size(Faces[0]); ++i)
    {
        V p, c;
        for (int j=0; j<3; ++j)
        {
            const auto& v = Faces[start+j][i];
            const float w = s.origin[j];
            p = p + V(v.X, v.Y, v.Z) * (w * .01f);
            c = c + V(v.R, v.G, v.B) * w;
        }
        // Facial variation with a stable eye line and a tapered jaw.
        const float a = std::abs(p.y);
        p.y *= mix(spread, s.jaw, smooth(-3,-10,p.z));
        p.x += (s.jaw-1.f) * smooth(-6,-10,p.z) * 2;
        c = c * (intensity * (1+brighten));
        Color color = rgb(c.x, c.y, c.z);
        if (s.beard)
        {
            const float hairline = smooth(-6.3f,-3.1f,p.x) * (1.79f + 1.64f*smooth(3,1,a));
            const float jaw = smooth(-3.75f-hairline,-5.36f-hairline,p.z);
            const float lip = smooth(1.8f,2.9f,a) + smooth(-7.65f,-8.2f,p.z);
            const float beard = jaw*limit(lip)*smooth(-9.2f,-5,p.x);
            const float stache = smooth(3.24f,1.82f,a) * smooth(-5.1f,-5.6f,p.z) *
                                 smooth(-6.89f,-6.17f,p.z) * smooth(.6f,2,p.x);
            color = blend(color, blend(tint(s.hair,.91f),0x2d201c,.31f), .71f*std::max(beard,stache));
        }
        if (s.feminine && p.x > 1 && a < 2.5f && p.z < -5.5f && p.z > -8.2f)
        {
            const float lipstick = smooth(1.46f,1.92f,c.x/std::max(1.f,c.y));
            color = blend(color, 0x922e3d, lipstick * .5f);
        }
        // Blend the irregular neck cut into the smooth upper spine.
        const float join = smooth(-10.9f,-13.28f,p.z);
        p.x = mix(p.x,s.feminine ? -8.17f : -9.34f,join*.89f);
        p.y *= 1-.89f*join;
        t.vertex(p,color);
    }
    for (Index i : FaceTriangles) t.g.triangles.push_back(i);
    const float smile = .28f + .19f*std::cos(s.phase);
    for (const FFaceDelta& delta : SmileDeltas)
    {
        Vertex& point = t.g.vertices[delta.point];
        point.p = point.p + shapeOffset(delta,s)*smile;
    }
    for (const FFaceDelta& delta : BlinkDeltas)
    {
        Vertex& point = t.g.vertices[delta.point];
        const V motion = shapeOffset(delta,s);
        point.p = point.p + motion*.035f;
        if (!s.shades) model.eyelids.push_back({delta.point,point.p,motion*.88f});
    }
    for (const FFaceDelta& delta : SpeechDeltas)
    {
        const Vertex& point = t.g.vertices[delta.point];
        model.lips.push_back({delta.point,point.p,shapeOffset(delta,s)});
    }
    const V mouth = t.g.vertices[LipCentre].p;
    t.ellipse(mouth+V(-1.31f,0,-.41f),{.68f,2.29f,1.17f},0x2a1113,12,7);
    t.ellipse(mouth+V(-.92f,0,.084f),{.33f,1.86f,.21f},0xdbc4a6,12,6);

    // Find the front surface barycentrically so brow geometry follows every
    // blend shape, even when the bridge of the nose changes depth.
    auto depth = [&](float y, float z)
    {
        float x = -50;
        for (std::size_t i=0; i<std::size(FaceTriangles); i+=3)
        {
            const V a = t.g.vertices[FaceTriangles[i]].p;
            const V b = t.g.vertices[FaceTriangles[i+1]].p;
            const V c = t.g.vertices[FaceTriangles[i+2]].p;
            if ((a.z < z && b.z < z && c.z < z) || (a.z > z && b.z > z && c.z > z)) continue;
            const float det = (b.z-c.z)*(a.y-c.y) + (c.y-b.y)*(a.z-c.z);
            if (std::abs(det)<.00001f) continue;
            const float u = ((b.z-c.z)*(y-c.y) + (c.y-b.y)*(z-c.z))/det;
            const float v = ((c.z-a.z)*(y-c.y) + (a.y-c.y)*(z-c.z))/det;
            if (u >= 0 && v >= 0 && u+v <= 1) x = std::max(x, u*a.x + v*b.x + (1-u-v)*c.x);
        }
        return x;
    };

    for (float sign : {-1.f, 1.f})
    {
        const float y = sign * eyes;
        const float z = -.105f - .07f*s.origin[1];
        const float inset = .135f - .19f*s.origin[1];
        // Eye, iris, pupil and a small corneal highlight.
        const int eyeStart = t.count();
        t.ellipse({inset,y,z},{1.486f,1.57f,1.42f},0xd9c9b4,16,11);
        t.ellipse({inset+1.411f,y,z},{.122f,.604f,.604f},0x271f1b,14,9);
        t.ellipse({inset+1.438f,y,z},{.123f,.525f,.525f},s.eyes,14,9);
        t.ellipse({inset+1.501f,y,z},{.085f,.286f,.286f},0x130f0f,10,7);
        t.ellipse({inset+1.58f,y-.146f,z+.142f},{.044f,.074f,.068f},0xfffcee,6,4);

        if (!s.shades)
        {
            for (int i=eyeStart; i<t.count(); ++i)
            {
                const V p = t.g.vertices[i].p;
                model.eyelids.push_back({Index(i),p,{- .36f,0,-.11f}});
            }
        }
        auto brow = [&](float lateral, float height) -> V
        {
            const float yy = sign * lateral * spread;
            const float zz = height + (s.feminine ? .16f : 0.f) - .18f*s.origin[1];
            return {depth(yy,zz)+.028f,yy,zz};
        };
        const Color browColor = blend(s.hair,0x341f18,.42f);
        t.sweep(browColor, {{brow(1.14f,1.07f),.084f,1.1f},{brow(1.73f,1.27f),.226f},
                 {brow(2.57f,1.49f),.235f},{brow(3.68f,1.67f),.196f},
                 {brow(4.49f,1.57f),.153f},{brow(5.32f,1.04f),.048f}},6,s.feminine ? .91f : 1.18f);
        if (s.earrings)
        {
            const float ey = 7.28f * sign * spread;
            const Color metal = s.silver ? Chrome : Gold;
            t.ellipse({-5.58f,ey,-4.19f},{.4f,.4f,.42f},metal,7,5);
            t.sweep(metal, {{{-5.58f,ey,-4.23f},.12f},{{-5.48f,ey,-5.6f},.09f}},5);
            t.ellipse({-5.55f,ey,-5.86f},{.39f,.42f,.59f},Pearl,8,6);
        }
        if (s.shades)
        {
            const Color metal = s.silver ? Chrome : Gold;
            t.basis = axes({3.61f,3.59f*sign,-.2f},.205f*sign,-.09f,-.108f*sign);
            t.ellipse({}, {.27f,2.84f,2.31f},metal,18,11);
            t.ellipse({.115f,0,0}, {.27f,2.68f,2.17f},0x20272b,18,11);
            t.sweep(0x495053, {{{.298f,-1.75f,.55f},.055f},{{.357f,0,.81f},.085f},
                                {{.25f,1.95f,.83f},.04f}},4);
            t.basis = {};
            t.sweep(metal, {{{3.04f,6.23f*sign,.73f},.12f},{{.23f,6.85f*sign,.88f},.13f},
                             {{-6.6f,7.47f*sign,.83f},.17f},{{-8.13f,7.15f*sign,-.61f},.113f}},6);
        }
    }
    if (s.shades)
    {
        t.sweep(s.silver ? Chrome : Gold, {{{3.87f,-1.24f,.26f},.149f},{{4.08f,0,.52f},.134f},
                                           {{3.87f,1.24f,.26f},.149f}},6);
    }
    hairStyle(t,s);
}
