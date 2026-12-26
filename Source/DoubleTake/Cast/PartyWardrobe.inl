// Tailored pieces are constructed once per change of clothes, in bind space.
// A shared set of joint indices keeps the outfits usable with every gesture.
constexpr float ThighLength = 43.f, ShinLength = 41.5f, FootHeight = 8.25f;
constexpr float UpperLength = 31.0f, ForeLength = 26.6f;
constexpr float FingerLength[5][3] = {
    {3.35f,2.34f,1.88f},{3.75f,2.59f,1.94f},{3.48f,2.53f,1.88f},
    {2.69f,1.97f,1.58f},{3.15f,3.02f,2.31f}
};
inline float shoulderWidth(const Profile& s) { return 18.2f * s.width; }
inline float hipWidth(const Profile& s) { return 8.32f * (s.feminine ? 1.02f : .97f) * s.width; }

static void watch(Tailor& t, const Profile& s)
{
    const Color frame = s.silver ? Chrome : Gold;
    const Color band = s.silver ? 0x655957 : 0x392820;
    t.loft(band,13,{{-24.6f,3.72f,3.12f},{-24.32f,3.84f,3.22f},
                    {-22.58f,3.94f,3.31f},{-22.34f,3.84f,3.26f}});
    t.basis = {{0,-3.21f,-23.5f},Forward,Up,-Right};
    t.loft(frame,16,{{-.22f,1.91f,1.91f},{.45f,2.03f,2.03f},{.61f,1.91f,1.91f}});
    t.loft(Navy,16,{{.58f,1.7f,1.7f},{.69f,1.67f,1.67f}});
    t.ellipse({1.99f,0,.32f},{.32f,.25f,.24f},frame,6,4);
    if (s.firstPerson)
    {
        for (int i=0; i<12; ++i)
        {
            const V dir(std::cos(i*Pi/6),std::sin(i*Pi/6),0);
            t.sweep(Ivory, {{{dir * 1.51f + Up*.73f},.053f},
                              {{dir * (i%3 ? 1.29f : 1.1f) + Up*.73f},.047f}},4);
        }
        t.sweep(frame, {{{.73f,.61f,.75f},.057f},{{0,0,.75f},.065f},
                         {{-.21f,1.23f,.75f},.055f}},5);
    }
    t.basis = {};
}

#include "HandData.inl"

// Positions and normals are expressed in each of the two influencing joints.
// The seam-free surface includes the palm, webbing, nail beds and knuckles.
// Use a reduced topology on distant figures while preserving their poses.
static void hands(Tailor& t, const Profile& s, float side)
{
    const int first = t.count();
    const int wrist = side < 0 ? LeftHand : RightHand;
    const float size = s.feminine ? .925f : 1.f;
    const V base = channels(s.skin);
    const auto add = [&](const FHandPoint& src)
    {
        auto point = [side,size](const short* a, int joint)
        {
            const V p(a[0],a[1]*side,a[2]);
            return p * (.001f*(joint ? size : 1.f));
        };
        auto normal = [side](const signed char* v)
        {
            return V(v[0],v[1]*side,v[2]).unit();
        };
        V a = point(src.A,src.JointA), b = point(src.B,src.JointB);
        Color color = rgb(base.x*src.R/128.f,base.y*src.G/128.f,base.z*src.Bc/128.f);
        const V n = normal(src.N);
        if (src.JointA && src.JointA%3 == 0)
        {
            const float direction = src.JointA == 15 ? -1.f : 1.f;
            const float polish = smooth(.06f,.79f,n.y*side*direction)*smooth(.43f,.94f,a.x);
            const Color nails = s.feminine && s.outfit == EDTOutfit::Guest ? 0x942d38 :
                                blend(color,0xffe3d1,.52f);
            color = blend(color,nails,polish);
        }
        if (src.JointA == 0 && a.x < 2.64f)
        {
            // The base of the palm blends into the distal forearm. The
            // extra joint accommodates wrist flexion and forearm roll.
            const float influence = smooth(2.64f,-.71f,a.x);
            // Extend the wrist under the cuff. The last ring is tucked
            // inside the bare forearm on short sleeves.
            const float end = s.longSleeve ? 5.33f : 4.63f;
            const float taper = smooth(.08f,-.71f,a.x);
            a.x = mix(a.x,-end+a.x*.23f,taper);
            a.y *= 1+.06f*influence+(s.longSleeve ? .18f : -.07f)*taper;
            a.z *= 1+.09f*influence+(s.longSleeve ? .15f : -.075f)*taper;
            const Joint baseJoint = side < 0 ? LeftCarpus : RightCarpus;
            t.g.vertices.push_back({a,n,color,(unsigned char)wrist,baseJoint,{},influence,n});
        }
        else
        {
            t.g.vertices.push_back({a,n,color,(unsigned char)(wrist+src.JointA),
                    (unsigned char)(wrist+src.JointB),b-a,src.Weight/255.f,normal(src.M)});
        }
    };
    const auto triangles = [&](const auto& indices)
    {
        for (std::size_t i=0; i<std::size(indices); i+=3)
        {
            const int a = first+indices[i], b = first+indices[i+1], c = first+indices[i+2];
            if (side < 0) t.tri(a,c,b);
            else t.tri(a,b,c);
        }
    };
    if (s.firstPerson)
    {
        for (const auto& p : Palm) add(p);
        triangles(HandTriangles);
    }
    else
    {
        for (const Index i : HandSubset) add(Palm[i]);
        triangles(DistantHandTriangles);
    }
}

static void sleeves(Tailor& t, const Profile& s, float side)
{
    const int arm = side < 0 ? LeftUpper : RightUpper;
    const int fore = arm+1;
    const float r = (s.feminine? .915f : 1.f) * (.5f + .5f*s.weight);
    const bool sleeveless = s.dress;
    const bool waiter = s.outfit == EDTOutfit::Waiter;
    const Color cloth = waiter ? Ivory : s.shirt;
    const Color trim = s.jacket || waiter ? Ivory : blend(cloth, Ink, .17f);
    const int n = s.firstPerson ? 16 : 10;
    t.use(arm);
    t.jointBlend(fore, {0,0,UpperLength});
    if (s.longSleeve)
    {
        // The cuff, elbow and sleeve share a continuous set of edge loops.
        t.loft(cloth,n,{{-53.2f,4.4f,4.05f,0,0,.84f,1},{-52.83f,4.78f,4.41f,0,0,1,1},
             {-48.5f,4.91f,4.6f,.16f,0,.99f,1},{-45.52f,5.12f,4.78f,.32f,0,1,1},
             {-40.36f,5.42f*r,5.22f*r,0,0,.95f,1},{-36.3f,5.99f*r,5.68f*r,0,0,.96f,1},
             {-34.8f,5.66f*r,5.6f*r,0,0,.87f,1},{-33.2f,6.15f*r,5.88f*r,-.33f,0,.8f,.82f},
             {-31.2f,6.53f*r,6.18f*r,-.64f,0,.92f,.48f},{-28.4f,6.13f*r,5.8f*r,-.2f,0,.78f,.14f},
             {-26.8f,6.25f*r,5.81f*r,0,0,.94f},{-17.f,6.68f*r,6.17f*r},
             {-7,7.48f*r,6.63f*r,0,0,.97f},{-1,7.72f*r,6.86f*r},
             {3.8f,6.53f*r,6.105f*r,0,-.64f*side},{5.42f,4.05f*r,4.83f*r,0,-1.3f*side},
             {6.17f,2.25f*r,2.37f*r,0,-1.34f*side}},.19f);
        t.use(fore);
        t.loft(trim,n,{{-23.27f,4.14f,3.61f},{-22.94f,4.34f,3.95f},
                       {-20.85f,4.34f,3.95f,0,0,.9f}});
        t.ellipse({0,4.24f*side,-21.48f},{.59f,.42f,.59f},s.trim,7,4);
    }
    else
    {
        t.loft(s.skin,n,{{-55.64f,1.79f,1.54f,0,0,1,1},{-53.98f,2.79f,2.36f,0,0,1,1},
            {-52,3.17f*r,2.54f*r,0,0,1,1},{-45.24f,3.69f*r,3.31f*r,0,0,1,1},
            {-39.41f,4.48f*r,4.09f*r,-.11f,0,1,1},{-36.12f,4.61f*r,4.44f*r,-.18f,0,1,1},
            {-34.84f,4.515f*r,4.38f*r,0,0,1,1},{-32.91f,4.55f*r,4.44f*r,-.24f,0,.94f,.82f},
            {-31,4.65f*r,4.42f*r,-.73f,0,.94f,.5f},{-27.31f,4.27f*r,4.18f*r,0,0,1,.06f},
            {-20.33f,5.3f*r,4.81f*r,.47f},{-14.74f,5.63f*r,5.14f*r,.37f},
            {-7,5.84f*r,5.53f*r},{-1,5.87f*r,5.57f*r},{2.85f,5.18f*r,4.97f*r,0,-side},
            {4.87f,3.37f*r,3.59f*r,0,-1.52f*side},{5.34f,2.9f*r,2.98f*r,0,-1.87f*side}});
        if (!sleeveless)
        {
            t.loft(cloth,n,{{-17.4f,6.43f*r,5.96f*r,.25f,0,.87f},{-16.8f,6.72f*r,6.32f*r,.25f},
                {-11.1f,6.87f*r,6.46f*r},{-4,7.04f*r,6.59f*r},
                {2.33f,6.72f*r,6.19f*r,0,-.89f*side},{4.91f,5.46f*r,5.f*r,0,-1.47f*side},
                {5.73f,3.31f*r,3.23f*r,0,-1.73f*side}},.14f);
            t.loft(s.outfit == EDTOutfit::Crew ? Navy : trim,n,
                    {{-17.64f,6.51f*r,6.21f*r,.25f},{-16.34f,6.82f*r,6.62f*r,.25f}});
        }
        t.use(fore);
    }
    if (side < 0) watch(t,s);

}

// Two garment tubes meet along a tailored inner seam. Near the waist this
// becomes one oval bound to the pelvis so a long step never exposes the joint.
static void waistSeam(Tailor& t, const Profile& s, int n, float side)
{
    const float hip = hipWidth(s)*side;
    const float waist = (s.feminine ? 13.99f : 14.98f) * s.width * (.52f+.48f*s.weight);
    const int begin = t.count() - n*6;
    const float width[] = {17.8f*s.width,17.5f*s.width,17.1f*s.width,waist+1.24f,waist+.63f,waist-.56f};
    const float depth[] = {12.1f,12.94f,12.98f,12.64f,11.85f,10.64f};
    const float shape[] = {.23f,.82f,1.f,1.f,1.f,1.f};
    const float hold[] = {.055f,.40f,.76f,.963f,1.f,1.f};
    const float center[] = {-1.39f,-1.22f,-.98f,-.62f,-.13f,-.04f};
    for (int row=0; row<6; ++row)
    {
        for (int k=0; k<n; ++k)
        {
            Vertex& v = t.g.vertices[begin+row*n+k];
            const int section = ((side < 0 ? n-k : k) + n/4) % n;
            const float phase = float(section)/n;
            const float u = limit((phase-.125f) / .75f);
            const float angle = Pi * u;
            const float pathX = phase < .125f ? phase*8 : phase > .875f ? (phase-1)*8 : std::cos(angle);
            const float pathY = (phase <= .125f || phase >= .875f) ? 0.f : std::sin(angle);
            const V target(center[row]+pathX*depth[row]*s.weight,side*pathY*width[row]-hip,v.p.z);
            const float inner = smooth(.13f,.04f,std::min(phase,1-phase));
            v.p = mix(v.p,target,mix(shape[row],1,inner));
            v.b = Pelvis;
            v.delta = {0,hip,0};
            v.weight = mix(hold[row],1,inner);
        }
    }
}

static void legwear(Tailor& t, const Profile& s, float side)
{
    const int leg = side < 0 ? LeftThigh : RightThigh;
    const int shoe = leg+2;
    const int n = 16;
    const float w = (s.feminine ? .958f : 1.f) * (.45f + .55f * s.weight);
    t.use(leg);
    t.jointBlend(leg+1,{0,0,ThighLength});
    if (s.dress)
    {
        t.loft(s.skin,12,{{-85.3f,3.35f,2.83f,0,0,1,1},{-79.6f,3.31f,2.78f,0,0,1,1},
            {-71.95f,3.89f,3.43f,-.28f,0,1,1},{-64.f,4.96f*w,4.31f*w,-.7f,0,1,1},
            {-59.1f,5.74f*w,4.86f*w,-.6f,0,1,1},{-54.2f,5.74f*w,5.16f*w,-.26f,0,1,1},
            {-50.61f,5.37f*w,5.04f*w,0,0,1,1},{-49.2f,5.27f*w,4.93f*w,0,0,.96f,1},
            {-45.42f,5.48f*w,5.f*w,.32f,0,1,.8f},{-43,6.23f*w,5.f*w,.74f,0,1,.48f},
            {-39.15f,5.67f*w,5.45f*w},{-34.58f,6.28f*w,5.95f*w},{-30.1f,6.91f*w,6.3f*w},{-20.1f,7.22f*w,6.73f*w}});
        // Matching fitted lining stays below the outer panels in every pose.
        t.loft(tint(s.shirt,.86f),n,{{-25.75f,7.41f*w,7.17f*w,0,0,.94f},{-24.89f,7.67f*w,7.43f*w},
            {-21.34f,7.82f*w,7.51f*w},{-17.f,8.41f*w,7.54f*w},{-12.f,9.68f*w,8.21f*w},
            {-6.8f,11.58f*w,9.57f*w},{-2.4f,11.72f*w,9.3f*w},{3.71f,11.43f*w,9.36f*w},
            {7.2f,11.91f*w,8.85f*w},{11,10.74f*w,8.01f*w}},.19f);
    }
    else
    {
        t.loft(s.trousers,n,{{-86.2f,6.1f*w,5.91f*w,1.41f,0,.82f,1},
            {-85.36f,6.36f*w,6.13f*w,1.25f,0,1,1},{-82.61f,6.28f*w,5.87f*w,.86f,0,1,1},
            {-80.41f,5.78f*w,5.73f*w,.62f,0,.76f,1},{-78.22f,6.03f*w,5.81f*w,.19f,0,1,1},
            {-71,6.19f*w,5.99f*w,0,0,1,1},{-58.4f,6.96f*w,6.33f*w,-.43f,0,1,1},
            {-52.4f,7.16f*w,6.81f*w,-.18f,0,1,1},{-49.76f,6.79f*w,6.71f*w,0,0,.96f,1},
            {-46.6f,6.61f*w,6.52f*w,.19f,0,.8f,.91f},{-44.34f,7.21f*w,6.84f*w,.53f,0,1,.67f},
            {-41.9f,7.34f*w,6.71f*w,.71f,0,.92f,.35f},{-39.2f,7.23f*w,6.64f*w,.36f,0,.76f,.08f},
            {-35.3f,7.82f*w,7.31f*w,.23f},{-25.7f,8.79f*w,7.65f*w,.07f},
            {-17.f,9.99f*w,8.25f*w},{-12.f,10.51f*w,8.34f*w},{-6.8f,11.61f*w,9.13f*w,-.56f,0,.97f},
            {-2.4f,12.56f*w,9.82f*w,-1.49f},{3.71f,11.43f*w,9.36f*w},
            {7.2f,11.91f*w,8.85f*w,-.92f},{11,10.74f*w,8.01f*w}},.21f);
    }
    waistSeam(t,s,n,side);
    t.use(shoe);
    const Color sole = s.outfit == EDTOutfit::Crew ? 0xad8361 : 0x251d19;
    // Shoe cross-sections follow the length from heel to tapered toe.
    t.basis = {{},Right,Up,Forward};
    t.loft(sole,10,{{-7.12f,2.5f,.79f,0,-7.21f},{-5.91f,4.41f,.96f,0,-7.28f},
            {2.86f,4.49f,.93f,0,-7.31f},{7.83f,4.8f,.95f,0,-7.29f},
            {13.35f,5.51f,1,0,-7.24f},{17.76f,4.98f,.84f,0,-6.99f},
            {20.42f,2.78f,.72f,-.44f*side,-6.24f},{21.11f,.58f,.43f,-.52f*side,-6.04f}});
    t.loft(s.shoes,12,{{-6.93f,2.45f,2.96f,0,-3.39f},{-5.38f,4.16f,4.79f,0,-2.89f},
           {-.21f,4.45f,5.39f,0,-2.19f},{3.76f,4.51f,4.94f,0,-2.68f},
           {8.1f,4.86f,4.31f,0,-3.29f},{13.46f,5.42f,3.15f,0,-4.38f},
           {17.51f,4.8f,2.83f,0,-4.51f},{20.14f,2.82f,1.71f,-.5f*side,-5.12f},
           {20.88f,.75f,.63f,-.67f*side,-5.92f}});
    t.basis={};
    t.sweep(tint(s.shoes,1.41f), {{{9.8f,-4.42f,-3.32f},.24f},{{10.21f,-3,-.91f},.27f},
                  {{10.31f,0,.28f},.26f},{{10.16f,3,-.91f},.27f},{{9.8f,4.42f,-3.32f},.24f}},5);
    t.ellipse({10.21f,0,.26f},{.53f,1.44f,.24f},s.trim,8,4);
}

static void skirt(Tailor& t, const Profile& s)
{
    const bool concert = s.outfit == EDTOutfit::Performer;
    const float length = concert ? 42.f : 37.9f+2.53f*std::sin(s.phase);
    const float fullness = concert ? 1.5f : .77f;
    const int n = 32;
    t.use(HemBack);
    t.jointBlend(HemFront,{});
    // Vertices run from the folded hem into a high, fitted waist. Store the
    // front-to-back blend, waist constraint and side expansion once per look.
    const Ring rows[] = {
        {-length+.52f,15.83f+fullness,21.17f+fullness,0,0,.78f},
        {-length,16.37f+fullness,21.68f+fullness,0,0,.92f},
        {-length+.59f,16.42f+fullness,21.74f+fullness},
        {-length*.81f,15.83f+fullness*.77f,21.19f+fullness*.74f},
        {-length*.54f,14.07f+fullness*.46f,19.96f+fullness*.44f,-.28f,0,.98f},
        {-12.f,13.42f,19.68f,-.61f,0,.96f},
        {-6.8f,13.53f,19.08f,-1.1f,0,.99f},
        {-.44f,13.72f,18.4f,-.82f},
        {4.81f,13.43f,17.92f,-.38f},
        {9.41f,12.72f,16.91f,-.11f,0,.94f}
    };
    const float waist = s.width*(.53f+.47f*s.weight);
    const int start = t.count();
    for (const auto& row : rows)
    {
        for (int k=0; k<n; ++k)
        {
            const float a = k*(2*Pi/n);
            const float ripple = std::sin(7*a+s.phase+.041f*row.z);
            const float fold = ripple*smooth(1.f,-length,row.z)*fullness*.51f;
            const float x = row.x+(row.rx*s.weight+fold)*std::cos(a);
            const float y = (row.ry*waist+fold)*std::sin(a);
            const float z = row.z+.77f*fold;
            t.delta = {smooth(5.f,-12.f,z),std::sin(a)*std::max(-z,0.f),0};
            const float shade = (1.f+.09f*fold)*row.tone;
            t.vertex({x,y,z},tint(s.shirt,shade),smooth(-.52f,.52f,std::cos(a)));
        }
        if (&row != rows) t.seam(t.count()-2*n,n);
    }
    // A darker, independently wound facing keeps the folds solid at sitting
    // and low viewing angles when the shared vertex material culls back faces.
    const int back = t.count();
    for (int i=start; i<back; ++i)
    {
        Vertex lining = t.g.vertices[i];
        lining.p.x *= .997f;
        lining.p.y *= .997f;
        lining.color = tint(lining.color,.69f);
        t.g.vertices.push_back(lining);
    }
    for (int i=back; i<t.count()-n; ++i)
    {
        const int j = (i-back+1)%n == 0 ? i+1-n : i+1;
        t.quad(i,j,j+n,i+n);
    }
}

static void torso(Tailor& t, const Profile& s)
{
    const float w = s.width, thick = s.weight;
    const float shoulder = 19.64f*w;
    const float waist = (s.feminine ? 13.99f : 14.98f) * w * (.52f+.48f*thick);
    const float chest = (s.feminine ? 13.31f : 12.83f) * thick;
    const float narrow = (s.feminine ? 9.66f : 11.57f)*thick;
    const bool official = s.outfit == EDTOutfit::Crew || s.outfit == EDTOutfit::Security;
    const bool kitchen = s.outfit == EDTOutfit::Chef;
    const bool waiter = s.outfit == EDTOutfit::Waiter;
    const Color cloth = s.shirt;

    t.use(Pelvis);
    if (!s.dress && !s.jacket)
    {
        t.loft(0x352823,18,{{6.46f,12.34f*thick,waist+.93f},{9.47f,11.94f*thick,waist+.85f}});
        t.ellipse({12.02f*thick,0,7.862f},{.61f,2.68f,1.53f},s.trim,10,5);
        t.ellipse({12.42f*thick,0,7.862f},{.28f,2.11f,1.f},0x543f2e,10,5);
    }
    t.use(Spine);
    t.loft(cloth,22,{{s.jacket ? 4.95f : 8.64f,12.93f*thick,waist+2.24f,-.34f,0,.87f},
           {s.jacket ? 6.62f : 9.36f,13.13f*thick,waist+2.33f,-.36f,0,.98f},
           {12.3f,12.05f*thick,waist+1.18f,-.24f,0,.89f},
           {17.95f,narrow,waist,-.2f,0,.99f},{24.36f,narrow+.54f,waist+1.15f,-.53f,0,.96f},
           {30.2f,chest-.8f,waist+1.62f,-.58f,0,.89f},
           {37.5f,chest,shoulder-.78f,-.14f},{42.5f,chest-.33f,shoulder,-.26f},
           {49.32f,chest-1.57f,shoulder+.73f,-.98f},
           {53.22f,10.31f*thick,shoulder+.34f,-.78f},
           {56.27f,8.58f*thick,shoulder-2.28f,-.86f},
           {57.9f,7.41f*thick,11.28f*w,-.72f},{58.96f,6.69f,7.33f,-.28f}},.19f);

    // A tapered neck joins the head below the jaw and disappears into the collar.
    {
        const float neck = s.feminine ? .90f : 1.f;
        t.loft(s.skin,16,{{54.12f,8.48f*neck,9.01f*neck,0,0,.86f},
            {57.37f,6.43f*neck,6.47f*neck,0,0,.87f},{61.1f,5.9f*neck,5.81f*neck,0,0,.9f},
            {66.87f,5.65f*neck,5.54f*neck,0,0,.89f},{69.21f,5.81f*neck,5.66f*neck}});
    }

    const float high = 10.23f*thick, mid = chest+.34f;
    if (s.dress)
    {
        t.loft(s.trim,22,{{13.7f,narrow+1.89f,waist+1.29f,0,0,.8f},{15.92f,narrow+1.3f,waist+1.14f}});
        for (float side : {-1.f,1.f})
        {
            t.sweep(s.trim, {{{.1f,6.8f*side,59.32f},.13f},{{7.5f*thick,6.6f*side,56.48f},.14f},
                      {{high,3.9f*side,52.81f},.128f},{{11.94f*thick,0,48.53f},.134f}},5);
        }
        t.ellipse({12.24f*thick,0,48.61f},{.54f,.86f,1.14f},Pearl,8,5);
        return;
    }

    const Color insert = s.jacket ? Ivory : cloth;
    if (s.jacket)
    {
        for (float v : {-1.f,1.f})
        {
            t.panel(insert, {{7.3f*thick,0,58.4f},{7.53f*thick,v*6.51f,57.1f},
                            {high,v*8.23f,51.21f},{high+.54f,0,51.21f}});
            t.panel(insert, {{high+.54f,0,51.21f},{high,v*8.23f,51.21f},
                            {mid-.27f,v*5.59f,42.67f},{mid,0,42.67f}});
            t.panel(insert, {{mid,0,42.67f},{mid-.27f,v*5.59f,42.67f},{mid+.32f,0,32.67f}});
            const Color lapel = tint(cloth, waiter ? .86f : 1.18f);
            t.panel(lapel, {{7.51f*thick,v*6.47f,57.35f},{7.94f*thick,v*11.75f,54.91f},
                            {high-.85f,v*9.71f,51.07f},{high+.19f,v*8.17f,50.78f}});
            t.panel(lapel, {{high+.19f,v*8.17f,50.78f},{high-.89f,v*12.3f,49.5f},
                        {mid-1.38f,v*8.94f,41.31f},{mid+.37f,v*4.02f,37.65f}});
            t.panel(lapel, {{mid+.37f,v*4.02f,37.65f},{mid-1.38f,v*8.94f,41.31f},
                            {mid-.92f,v*7,33.41f},{narrow+.76f,0,21.9f},{mid+.54f,0,32.71f}});
            t.sweep(tint(lapel,1.09f), {{{7.51f*thick,v*6.48f,57.25f},.17f},
                {{high+.31f,v*8.11f,50.65f},.185f},{{mid,v*5.79f,42.51f},.19f},
                {{mid+.57f,v*3.93f,37.59f},.19f},{{mid+.57f,0,32.64f},.14f}},5);
            t.sweep(tint(cloth,.85f), {{{narrow-.13f,v*6.83f,17.45f},.32f},
                  {{narrow-1.75f,v*10.43f,17.75f},.37f},{{narrow-4.76f,v*13.62f,17.76f},.28f}},5);
        }
    }
    t.loft(insert,18,{{56.6f,7.68f,8.27f},{59.68f,6.93f,7.42f},{61.13f,6.55f,6.94f}});
    for (float side : {-1.f,1.f})
    {
        if (!kitchen)
        {
            t.panel(tint(insert,1.03f),{{6.5f,0,60.8f},{6.37f,6.28f*side,60.39f},
                    {high+.31f,7.73f*side,52.78f},{high+1.41f,1.51f*side,55.39f}});
        }
        if (official)
        {
            t.ellipse({-.18f,14.74f*w*side,57.46f},{3.17f,5.69f,.85f},Navy,10,5);
            for (int j=0; j<3; ++j)
                t.ellipse({-.33f,(15.68f+j*1.32f)*w*side,57.98f},{2.34f,.46f,.43f},Gold,7,4);
        }
    }
    if (official || kitchen || waiter || s.outfit == EDTOutfit::Host)
    {
        const float badge = -9.64f*w;
        t.panel(s.trim,{{chest-.88f,badge-2.74f,46.4f},{chest-1.76f,badge-2.74f,43.95f},
                        {chest-.22f,badge+2.72f,43.95f},{chest+.14f,badge+2.72f,46.4f}});
        t.sweep(Ink, {{{chest-1.07f,badge-2.f,45.29f},.11f},
                      {{chest+.17f,badge+1.61f,45.29f},.112f}},4);
    }
    if (waiter || s.outfit == EDTOutfit::Host)
    {
        for (float side : {-1.f,1.f})
        {
            t.ellipse({high+.8f,side*2.15f,55.23f},{1.32f,2.66f,1.94f},Ink,8,5);
        }
        t.ellipse({high+1.54f,0,55.23f},{1,1.17f,1.28f},0x3f3740,7,5);
    }
    if (s.outfit == EDTOutfit::Security)
    {
        t.panel(0x222d43,{{high+1.05f,-1.53f,55.54f},{high+1.05f,1.53f,55.54f},
                           {mid+.24f,1.31f,42.81f},{mid+.24f,-1.31f,42.81f}});
        t.panel(0x222d43,{{mid+.24f,-1.31f,42.81f},{mid+.24f,1.31f,42.81f},
                           {mid+.72f,1.77f,36.2f},{mid+.82f,0,32.41f},{mid+.72f,-1.77f,36.2f}});
    }
    for (int j=0;j<6;++j)
    {
        const float buttonHeight = 14.3f+j*6.42f;
        const float depth = j<2 ? narrow+.41f : j<3 ? narrow+.62f : chest+.27f;
        if (s.jacket && j>2) continue;
        if (kitchen)
        {
            for (float side : {-1.f,1.f})
                t.ellipse({depth-.74f,side*4.4f,buttonHeight},{.4f,.63f,.63f},Ink,7,4);
        }
        else t.ellipse({depth,0,buttonHeight},{.39f,.57f,.57f},s.jacket ? s.trim : Pearl,7,4);
    }
    if (s.outfit == EDTOutfit::Photographer)
    {
        for (float v : {-1.f,1.f})
        {
            t.sweep(Ink, {{{-1.57f,8.34f*v,59.61f},.81f},{{7.32f,7.91f*v,57.31f},.92f},
                   {{high+.73f,6.96f*v,49.41f},1.13f},{{mid+.12f,5.61f*v,39.26f},.99f},
                   {{mid+1.64f,4.87f*v,30.86f},.88f}},6);
        }
        t.loft(0x26272a,12,{{26.84f,2.18f,6.38f,mid+1.73f},{27.32f,2.71f,6.81f,mid+1.73f},
                            {32.52f,2.61f,6.79f,mid+1.73f},{33.24f,2.29f,6.43f,mid+1.73f}});
        t.ellipse({mid+4.84f,0,29.82f},{2.46f,3.2f,3.2f},0x1a1720);
        t.ellipse({mid+6.81f,0,29.82f},{.59f,2.37f,2.37f},0x455f6a);
    }
}

static void dressFigure(Tailor& t, const Profile& s)
{
    torso(t,s);
    if (s.dress) skirt(t,s);
    for (float side : {-1.f,1.f})
    {
        legwear(t,s,side);
        sleeves(t,s,side);
    }
}
