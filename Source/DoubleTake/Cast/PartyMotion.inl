// Analytic two-link IK with a joint pole in model coordinates. Limiting reach
// before solving keeps knees and elbows away from the hyperextension singularity.
static V reach(Frame& first, Frame& second, V root, V goal, V pole,
               float upper, float lower, bool arm)
{
    const V direction = (goal-root).unit(-Up);
    const float distance = limit((goal-root).length(), std::abs(upper-lower)+.2f, upper+lower-.18f);
    goal = root + direction*distance;
    const float advance = (upper*upper - lower*lower + distance*distance)/(2*distance);
    const float height = std::sqrt(std::max(0.f, upper*upper-advance*advance));
    const V backup = direction.cross(std::abs(direction.y) < .95f ? Right : Up).unit();
    const V bend = (pole - direction*direction.dot(pole)).unit(backup);
    const V corner = root + direction*advance + bend*height;
    const V high = (root-corner).unit();
    const V low = (corner-goal).unit();
    const V axis = (arm ? low.cross(high) : high.cross(low)).unit(Right);
    first = {root,axis.cross(high),axis,high};
    second = {corner,axis.cross(low),axis,low};
    return goal;
}

static void fingertips(Rig& rig, float side, EDTItem item, float hold, float open)
{
    const int hand = side < 0 ? LeftHand : RightHand;
    const float size = rig.style.feminine ? .92f : 1.f;
    const bool flat = item == EDTItem::Food || item == EDTItem::Tray || item == EDTItem::Towel;
    const bool pinch = item == EDTItem::Invitation || item == EDTItem::Book || item == EDTItem::Key;
    const bool large = item == EDTItem::Bottle;
    const bool small = item == EDTItem::Drink;
    const Frame parent = rig.bones[hand];
    constexpr float rootX[4] = {8.94f,9.12f,8.74f,8.06f};
    constexpr float rootZ[4] = {3.41f,.94f,-.94f,-2.79f};

    constexpr float rootY[4] = {-.55f,-.03f,.03f,-.55f};
    for (int d=0; d<4; ++d)
    {
        V start(rootX[d], side*rootY[d], rootZ[d]);
        const float separate = (1.42f-d) * (.023f + open*.09f + hold*(flat ? .12f : .007f));
        const float rest = (1-open*.87f) * (1+rig.run*.66f);
        V grasp(.65f,1.12f,.61f);
        if (flat) grasp = {};
        else if (pinch)
        {
            // Keep the pads behind the paper. The little finger curls under
            // its lower edge, with a separate wider pinch for the guest book.
            grasp = d == 3 ? V(.93f,1.18f,.92f) : V(1.23f,.286f,.05f);
            if (item == EDTItem::Book) grasp = d == 3 ? V(.54f,1.17f,.31f) : V(.54f,1.34f,.28f);
            if (item == EDTItem::Key) grasp = d < 2 ? V(1.04f,.81f,.52f) : V(.78f,1.29f,.86f);
        }
        else if (small)
        {
            grasp = d == 3 ? V(.64f,1.40f,.81f) : V(.78f,1.59f,.89f);
        }
        else if (large)
        {
            grasp = d == 3 ? V(.31f,.70f,.48f) : V(.46f,.83f,.55f);
        }
        else if (item == EDTItem::Radio || item == EDTItem::Camera)
        {
            grasp = d == 3 ? V(.34f,1.14f,.53f) : V(.58f,1.05f,.47f);
            if (item == EDTItem::Camera && d == 3) grasp = {.18f,.93f,.44f};
        }
        const float bends[] = {mix((.22f+d*.034f)*rest,grasp.x,hold),
                          mix((.37f+d*.041f)*rest,grasp.y,hold),
                          mix((.18f+d*.04f)*rest,grasp.z,hold)};
        float angle = 0;
        for (int j=0; j<3; ++j)
        {
            angle -= side*bends[j];
            const Frame local = axes(start, angle, separate);
            rig.bones[hand+1+d*3+j] = parent.compose(local);
            start = local.point({FingerLength[d][j]*size,0,0});
        }
    }

    // The opposing thumb travels under the palm when picking up a tray and
    // across the back of the object for a pinch or cylindrical grip.
    // Thumb opposition is calibrated against each model's real grip diameter
    // and the rectangular edges of the invitation, book and camera body.
    struct Opposition { float root; V yaw; float pitch; };
    Opposition thumb{1.93f,{1.13f,.41f,.09f},.25f};
    if (flat) thumb = {2.35f,{.04f,.11f,-.14f},1.f};
    else if (item == EDTItem::Invitation) thumb = {2.52f,{1.38f,.50f,.01f},.24f};
    else if (item == EDTItem::Radio) thumb = {1.83f,{1.65f,1.02f,.54f},.16f};
    else if (small) thumb = {2.14f,{1.18f,.28f,-.81f},.19f};
    else if (item == EDTItem::Camera) thumb = {1.66f,{1.79f,1.15f,.83f},.16f};
    else if (large) thumb = {1.89f,{1.79f,1.37f,.74f},.16f};
    else if (item == EDTItem::Book) thumb = {2.17f,{1.30f,1.21f,.14f},.39f};
    V start(mix(3.18f,thumb.root,hold),-.63f*side,2.14f);
    const float bends[] = {mix(.29f,thumb.yaw.x,hold),mix(.21f,thumb.yaw.y,hold),
                           mix(.22f,thumb.yaw.z,hold)};
    for (int j=0; j<3; ++j)
    {
        const float pitch = mix(.71f+.17f*open-.28f*j,thumb.pitch-(flat ? .2f : .28f)*j,hold);
        const Frame local = axes(start,-side*bends[j],pitch,-side*1.02f);
        rig.bones[hand+13+j] = parent.compose(local);
        start = local.point({FingerLength[4][j]*size,0,0});
    }
}

static void armPose(Rig& rig, const Input& input, float side, float swing, float rhythm)
{
    const Profile& s = rig.style;
    const bool right = side > 0;
    const int arm = right ? RightUpper : LeftUpper;
    const int hand = right ? RightHand : LeftHand;
    const float a = rig.clock + s.phase;
    const float comfort = s.firstPerson ? input.motion : 1.f;
    const float move = rig.move, run = rig.run;
    const float sway = swing * move * comfort;
    const float seated = rig.sitting;
    const float localShift = s.firstPerson ? 1.f : 0.f;
    const Frame spine = rig.bones[Spine];
    const V shoulder = spine.point({0,shoulderWidth(s)*side,51.25f});
    const float settle = (1-move)*(1-seated)*(1-rig.dance);
    const float fidget = settle*(.5f+.5f*std::sin(.74f*a+1.8f*side));
    const V atRest(9.8f - 22.f*sway - 5.f*run*sway + 4.2f*fidget + .6f*std::sin(1.73f*a),
                   side * (6.3f + 2.2f*sway*sway - fidget),
                   -55.09f + 7.9f*sway*sway + 16.3f*run + 2.79f*fidget);
    Frame wrist = axes(shoulder + atRest, side*.087f,
                       -1.21f - .34f*sway + .54f*run, -side*.1f);
    wrist = blendAxes(wrist, axes(shoulder + V(28,side*8,-38), -side*.52f,-.87f), rig.crouch);
    wrist = blendAxes(wrist, axes(spine.point({26,14*side,s.dress ? 19.8f : 14.6f}), -side*.18f,-.17f,side*1.17f),seated);
    wrist = blendAxes(wrist, axes(shoulder+V(27.f,side*19.f,-26.f),side*.23f,-.71f), rig.jumps);
    // Distinct gestures, also applied to background people and both substitutes.
    if (!right || rig.carrying < .85f)
    {
        const float gesture = rig.talk * (.63f + .22f*side + .16f*std::sin(a*3.8f+side*2.2f));
        wrist = blendAxes(wrist, axes(shoulder+V(34+3*std::sin(a*2.8f),-side*5,
                            -9+7*std::sin(a*3.6f+side)), -side*.6f,.42f,-side*.69f),gesture);
        const float up = std::sin(rhythm + (right ? 0.f : Pi));
        wrist = blendAxes(wrist, axes(shoulder + V(24+8*up,side*(15+9*std::sin(rhythm*.5f)),
                    12+23*up),-side*.34f,.76f+.23f*up,-side*.4f),rig.dance);
    }
    const float wave = rig.wave * ((right && rig.carrying < .25f) || (!right && rig.carrying >= .25f) ? 1.f : 0.f);
    wrist = blendAxes(wrist, axes(shoulder+V(19,side*(14+8*std::sin(a*7.7f)),26+2*std::cos(a*7.7f)),
                      -side*.25f,1.29f,-side*.47f),wave);

    Frame itemPose;
    const float hold = right ? rig.carrying : 0.f;
    const EDTItem object = right ? rig.lastItem : EDTItem::None;
    const bool expose = s.firstPerson && rig.lastItem == EDTItem::Camera &&
                        (input.focus || input.gesture == EDTGesture::Photo || rig.photo > .1f);
    if (right)
    {
        const bool card = object == EDTItem::Invitation || object == EDTItem::Book;
        const bool linen = object == EDTItem::Towel;
        const bool flat = object == EDTItem::Food || object == EDTItem::Tray || linen;
        const bool glass = object == EDTItem::Drink || object == EDTItem::Bottle;
        const bool camera = object == EDTItem::Camera;
        const float width = object == EDTItem::Tray ? 18.f : (flat ? 9.f : 4.f);
        const float radius = object == EDTItem::Bottle ? 4.f : object == EDTItem::Drink ? 1.35f : 2.82f;
        const float lift = std::max(rig.inspecting,card ? rig.work*.93f : 0.f);
        const float headHeight = 75.f;
        const Frame reference = s.firstPerson ? input.eye : spine.compose(axes({8.5f,0,headHeight}));
        const float yaw = std::atan2(reference.x.y,reference.x.x);
        const float pitch = std::asin(limit(reference.x.z,-1,1));
        const Frame aim = axes(reference.p,yaw,limit(pitch,flat ? -.38f : -.69f,.67f));
        const float err = .58f*std::sin(a*2.5f)*comfort;
        const V bob(-sway*1.44f,err*.5f,-1.16f*std::abs(sway)+.53f*err);
        const V home = flat ? V(43.4f+width*.17f,11.3f,-21.2f) : card ?
                            V(42.2f,16.f,-14.9f) : V(42.6f,17.6f,glass ? -17.1f : -15.1f);
        const V close = flat ? V(42,6.8f,-19.9f) : card ? V(31.6f,2.f,-4.5f) :
                        camera ? V(26,5,-7.28f) : V(36.8f,8.4f,glass ? -10.7f : -6.5f);
        V point = mix(home, close, lift) + bob;
        point = mix(point, {48,4.1f,-19.7f},rig.serve);
        if (camera) point = mix(point, {17.2f,2.6f,-6.45f},rig.photo);
        if (object == EDTItem::Radio) point = mix(point, {16.4f,12.3f,-10.5f},rig.call);
        if (glass) point = mix(point, {15.7f,4.55f,-17.1f},rig.sip);
        if (expose) point = {30,19,-32};
        V target = aim.point(point);
        if (s.firstPerson)
        {
            // Looking at one's shoes should reveal the body without sending a
            // glass or plate backwards through the chest.
            target.x = std::max(target.x, flat ? 38.f : 22.f);
            if (expose) target.z = std::min(target.z,reference.p.z-26.f);
        }
        if (!s.firstPerson)
        {
            const V normal = spine.point({31.72f + width*.37f, 13.9f, flat ? 20.f : 30.f}) + bob;
            const float raised = std::max({lift,rig.sip,rig.photo,rig.call,rig.serve});
            target = mix(normal,target,raised);
        }
        const float tilt = card ? limit(pitch-.23f,-1.27f,1.f) : camera ?
                        limit(pitch,-.88f,.88f) : glass ? rig.sip * .97f :
                        object == EDTItem::Key ? limit(1.25f+pitch,.44f,2.32f) : 0.f;
        itemPose = axes(target, yaw + (card ? .21f-.11f*lift : 0.f),tilt,glass ? .025f*sway : 0.f);
        // DTProps models the invitation and camera around their actual grips.
        // Aim the visible centre, then convert back to the authored origin.
        if (object == EDTItem::Invitation) itemPose.p = itemPose.point({0,5.1f,-3.f});
        if (camera) itemPose.p = itemPose.point({0,5.f,0});

        if (hold > .001f)
        {
            const float open = object == EDTItem::Book ? .0f : .14f;
            Frame holding = axes({}, card ? yaw+.21f-.11f*lift-open : yaw-(flat ? .17f : .02f),
                            flat ? .035f : card ? tilt+.015f : tilt*.34f,flat ? -Pi*.5f : 0.f);
            V gripInHand(7.51f,-(radius+1.54f),.22f);
            if (object == EDTItem::Drink) gripInHand = {8.03f,-2.65f,.45f};
            if (object == EDTItem::Bottle) gripInHand = {7.61f,-6.24f,.46f};
            if (object == EDTItem::Radio) gripInHand = {7.47f,-5.48f,.26f};
            V contact = itemPose.p;
            if (card || object == EDTItem::Key)
            {
                gripInHand = object == EDTItem::Book ? V(6.41f,-3.88f,.39f) : V(7.58f,-2.94f,.36f);
                if (object == EDTItem::Book) contact = itemPose.point({-1.5f,5.78f,-2.76f});
                else if (object == EDTItem::Invitation) contact = itemPose.point({-.22f,0,0});
            }
            else if (flat) gripInHand = {8.1f,linen ? -7.09f : -3.78f,.51f};
            else if (camera) gripInHand = {7.18f,-4.61f,.21f};
            holding.p = contact - holding.rotate(gripInHand);
            wrist = blendAxes(wrist,holding,hold);
            itemPose.p = itemPose.p + wrist.point(gripInHand) - contact;
        }
        else
        {
            Frame extending = axes(reference.point({45.4f,10.2f,-15.1f}),yaw-.1f,pitch-.18f,.58f);
            wrist = blendAxes(wrist,extending,std::max(rig.work,rig.serve));
        }
    }
    else
    {
        const V left = s.firstPerson ? input.eye.point({32.45f,-8.65f,-10.83f}) : spine.point({35,-7,48});
        wrist = blendAxes(wrist,axes(left+V(-6,-9,-11),.42f,.01f,.97f),rig.work*.57f);
        if (!expose && (rig.lastItem == EDTItem::Camera || rig.lastItem == EDTItem::Book))
        {
            const bool book = rig.lastItem == EDTItem::Book;
            const float help = rig.carrying * std::max({rig.inspecting,rig.photo,book ? rig.work : 0.f});
            // The opposite hand supports the lower edge of a book or camera.
            Frame support = rig.grip.compose(axes({},.18f,0,Pi*.5f));
            support.p = rig.grip.point(book ? V(.68f,-4.83f,-9.5f) : V(0,-8.4f,-4.1f))
                      - support.rotate({8.42f,2.73f,-.55f});
            wrist = blendAxes(wrist,support,help);
        }
    }

    const float raised = smooth(-47.f,-13.f,wrist.p.z-shoulder.z);
    const V pole(-1.f + .48f*raised,side*(.39f + .15f*raised),
                 -.53f - .89f*raised - localShift*.05f);
    const V actual = reach(rig.bones[arm],rig.bones[arm+1],shoulder,wrist.p,pole,UpperLength,ForeLength,true);
    if (right)
    {
        itemPose.p = itemPose.p + (actual - wrist.p);
        rig.grip = hold > .001f ? itemPose : axes(actual+wrist.rotate({7,-3,0}));
    }
    wrist.p = actual;
    rig.bones[hand] = wrist;
    // Parallel transport around the short arc from the palm to the forearm.
    // Twisting the forearm keeps both ends of the wrist connected.
    const V axis = -rig.bones[arm+1].z;
    const V cross = wrist.x.cross(axis);
    const V rotated = wrist.y + cross.cross(wrist.y)
                      + cross.cross(cross.cross(wrist.y))*(1.f/std::max(.001f,1.f+wrist.x.dot(axis)));
    const V up = axis.cross(rotated).unit(rig.bones[arm+1].x);
    rig.bones[right ? RightCarpus : LeftCarpus] = {actual,axis,up.cross(axis),up};
    fingertips(rig,side,object,hold,std::max({wave, rig.talk*.71f,rig.work,rig.dance*.44f}));
}

void Rig::advance(const Input& in)
{
    const float dt = limit(in.dt,0,.5f);
    const bool seated = in.gesture == EDTGesture::Sit;
    const bool holding = in.held != EDTItem::None;
    const float speed = V(in.velocity.x,in.velocity.y,0).length();
    const float moving = (in.airborne || seated) ? 0.f : smooth(2,75,speed);
    clock = std::fmod(clock+dt, 1024.f);
    const auto ease = [this,dt](float& value, float goal, float rate)
    {
        value = initialized ? mix(value,goal,1.f-std::exp(-dt*rate)) : goal;
        if (std::abs(value-goal) < .001f) value = goal;
    };
    ease(lean,limit(in.lean,-1,1),14);
    ease(move,moving,13);
    ease(run,smooth(242,455,speed)*moving,11);
    ease(crouch,in.crouching && !seated ? 1.f : 0.f,style.firstPerson ? 20.f : 12.f);
    ease(sitting,seated ? 1.f : 0.f,12);
    ease(inspecting,in.focus && holding ? 1.f : 0.f,13);
    ease(carrying,holding ? 1.f : 0.f,16);
    if (holding || carrying < .001f) lastItem = in.held;
    ease(talk,in.gesture == EDTGesture::Talk || in.gesture == EDTGesture::Escort ? 1.f : 0.f,9);
    ease(dance,in.gesture == EDTGesture::Dance ? 1.f : 0.f,7);
    ease(wave,in.gesture == EDTGesture::Wave ? 1.f : 0.f,9);
    ease(sip,in.gesture == EDTGesture::Drink ? 1.f : 0.f,8);
    ease(call,in.gesture == EDTGesture::Radio ? 1.f : 0.f,12);
    ease(photo,in.gesture == EDTGesture::Photo ? 1.f : 0.f,12);
    ease(serve,in.gesture == EDTGesture::Serve ? 1.f : 0.f,10);
    ease(work,in.gesture == EDTGesture::Use || in.gesture == EDTGesture::Check ? 1.f : 0.f,13);
    ease(jumps,in.airborne ? 1.f : 0.f,13);
    const V stepDirection = V(in.velocity.x,in.velocity.y,0).unit(Forward);
    drift = initialized ? mix(drift,stepDirection,1.f-std::exp(-dt*15)) : stepDirection;
    initialized = true;

    // The blink interval and speech rhythm are seeded per person. There is no
    // input from microphones, network roles, voice services or player state.
    const float cycle = 3.28f + .43f * style.phase;
    const float timeInBlink = std::fmod(clock+style.phase,cycle);
    blink = smooth(0,.074f,timeInBlink)*smooth(.212f,.115f,timeInBlink);
    const float syllable = .45f+.36f*std::sin(clock*17.3f+style.phase)+.18f*std::cos(clock*25.84f);
    speech = limit(syllable*std::max(talk,call));
    const float comfort = style.firstPerson ? in.motion : 1.f;
    const float rhythm = 2*Pi*1.77f*clock + style.phase;
    // Match the step spacing used by the movement camera and footfalls.
    const float cadence = limit(speed*(speed > 320.f ? .0264f : .03927f),3.f,15.f);
    stride = std::fmod(stride + cadence*dt*move,2*Pi);
    const float waveLeg = std::cos(stride);
    const float distance = limit(speed/cadence*1.18f,0,39.f)*move;
    const float stretch = distance*waveLeg;
    const float beat = std::sin(rhythm);
    const float sway = move*std::sin(stride);
    const float a = clock + style.phase;
    const float height = 91.29f - stretch*stretch*.00639f - 1.6f*run + .17f*std::sin(a*1.93f);
    const float low = limit(crouch+sitting);
    const float x = -crouch*12.9f - sitting*3.6f + comfort*dance*2.3f*beat;
    const float weightShift = .79f*std::sin(.94f*a)*(1-move)*(1-low);
    const float y = 5.03f*lean + comfort*(sway*2.14f + dance*4.64f*beat + weightShift);
    const float z = mix(height,51.25f,low) - dance*3.2f*(1+std::cos(2*rhythm));
    const float heading = (.085f*move*waveLeg - .22f*dance*beat)*comfort;
    bones[Pelvis] = axes({x,y,z},heading,.014f*sway,.021f*sway);
    const float tilt = .044f*move + .11f*run + .29f*crouch + .045f*sitting;
    const float breath = .012f*std::sin(a*1.9f);
    const float bodyTwist = -.69f*heading + .36f*beat*dance + .049f*talk*std::sin(a*2.6f);
    Frame spine = axes({x,y,z},bodyTwist,-tilt+breath,-.028f*sway-.123f*dance*beat-.33f*lean);
    if (style.firstPerson)
    {
        // Keep the inside of the cloth behind the near plane when looking down.
        spine.p.x -= 4.14f + 4.f*crouch;
    }
    bones[Spine] = spine;
    const float gaze = .133f*std::sin(a*.89f) + .063f*std::cos(a*1.71f);
    const float nod = .051f*std::sin(a*1.55f) + .079f*talk*std::sin(a*5.5f);
    headPose = axes(spine.point({0,0,62.f}),gaze+.43f*bodyTwist,nod-.15f*inspecting+.12f*sip,-.04f*sway-.094f*lean);
    headPose.p = headPose.point({style.feminine ? 8.17f : 9.34f,0,13.1f});

    // Solve the primary grip before the supporting hand.
    for (float sign : {1.f,-1.f})
    {
        const int leg = sign < 0 ? LeftThigh : RightThigh;
        const V hip = bones[Pelvis].point({0,hipWidth(style)*sign,0});
        const float lift = limit(-sign*std::sin(stride));
        // A lateral step opens and closes the stance. Reflecting a forward
        // stride across the body would force the ankles through one another.
        const float spread = .329f*(std::abs(drift.y)*distance + drift.y*stretch);
        V ankle(1.01f+sign*(2.4f+drift.x*stretch),sign*(hipWidth(style)+1.67f+spread),FootHeight);
        ankle.z += move*lift*lift*(11.2f+11*run);
        ankle.x += crouch*sign*11.7f + (dance*5.f + jumps*8.45f)*sign;
        ankle.y += sign*(4.1f*crouch + 4.8f*dance);
        ankle.z += jumps * (sign<0 ? 11.f : 21.f) + dance*5.f*std::max(0.f,sign*beat);
        ankle = mix(ankle,{38.f+sign*5.82f,sign*12.3f,FootHeight},sitting);
        ankle = reach(bones[leg],bones[leg+1],hip,ankle,{1,sign*(.15f+.21f*low),.05f},
                      ThighLength,ShinLength,false);
        bones[leg+2] = axes(ankle,sign*.089f,-.28f*move*lift-.35f*jumps);
        armPose(*this,in,sign,waveLeg*sign,rhythm);
    }
    if (style.dress)
    {
        // Wrap the front and rear panels around whichever leg leads the
        // stride. Both panels follow the thighs into a chair or a crouch.
        const V left = bones[LeftThigh].z, right = bones[RightThigh].z;
        const float aLeft = std::atan2(-left.x,left.z);
        const float aRight = std::atan2(-right.x,right.z);
        const float flare = .011f+.028f*dance+.019f*run;
        bones[HemFront] = axes(bones[Pelvis].p,heading,std::max(aLeft,aRight)+flare);
        bones[HemBack] = axes(bones[Pelvis].p,heading,std::min(aLeft,aRight)-flare);
        hemSpread = std::max(.0f,.5f*std::abs(left.y-right.y)-.075f);
    }
}

void Rig::drape(const Vertex& v, V& p, V& n) const
{
    const Frame& rear = bones[HemBack];
    const Frame& front = bones[HemFront];
    const Frame& waist = bones[Pelvis];
    const float seated = limit(sitting + crouch);
    const V local(v.p.x*(1.f-.22f*seated),
                  v.p.y*(1.f-.08f*seated)+hemSpread*v.delta.y,
                  v.p.z*(1.f-.15f*seated));
    const V skirt = mix(rear.point(local),front.point(local),v.weight);
    const V normal = mix(rear.rotate(v.n),front.rotate(v.n),v.weight);
    p = mix(waist.point(v.p),skirt,v.delta.x);
    n = mix(waist.rotate(v.n),normal,v.delta.x).unit(v.n);
}
