#pragma once
namespace affliction {
constexpr int frames=118;
constexpr float seconds=frames*.04f;
float angle(float time){ return fmodf(time,seconds)*(2*PI/seconds); }
float cycle(float a){ return fmodf(a/(2*PI),1.f); }

// Closed shapes share the die art's dark keyline, midtone and lit edge.
void paint(Ink fill,Ink edge=0,float weight=0){
    const auto &path=dl->_Path;
    dl->AddConcavePolyFilled(path.Data,path.Size,fill);
    if(weight>0) dl->AddPolyline(path.Data,path.Size,edge,ImDrawFlags_Closed,max(.8f,weight));
    dl->PathClear();
}
void drop(float x,float y,float r,bool ice){
    if(r<.6f) return;
    auto p=[=](float u,float v){return P{x+r*u,y+r*v};};
    dl->PathLineTo(p(-.18f,-2.15f));
    dl->PathBezierCubicCurveTo(p(.12f,-1.72f),p(1,-.87f),p(1,0),6);
    dl->PathBezierCubicCurveTo(p(1,1.24f),p(-1,1.33f),p(-1,0),9);
    dl->PathBezierCubicCurveTo(p(-1,-.72f),p(-.24f,-1.32f),p(-.18f,-2.09f),6);
    paint(rgb(ice?0x1376bd:0x920326),rgb(ice?0x191934:0x460721),r*.34f);
    circle(x-r*.12f,y-r*.19f,r*.69f,rgb(ice?0x56dafa:0xfb1731));
    circle(x-r*.35f,y-r*.43f,r*.25f,rgb(0xfff6ee));
}
void star(float x,float y,float r,float rotation,bool sparkle){
    if(r<.85f) return;
    int n=sparkle?4:5;
    for(int j=0;j<2*n;++j){
        float a=rotation+j*PI/n, l=j%2?r*(sparkle?.36f:.55f):r;
        float height=sparkle?1.23f:1;
        auto tip=[&](float offset){
            return P{x+l*cosf(a+offset),y+l*sinf(a+offset)*height};
        };
        if(j%2) dl->PathLineTo(tip(0));
        else {
            dl->PathLineTo(tip(-.072f));
            dl->PathLineTo(tip(.072f));
        }
    }
    paint(rgb(0xffab13),rgb(0x80340b),r*.23f);
    for(int j=0;j<2*n;++j){
        float a=rotation+j*PI/n, l=j%2?r*(sparkle?.3f:.44f):r*.78f;
        dl->PathLineTo({x+l*cosf(a),y+l*sinf(a)*(sparkle?1.23f:1)-.08f*r});
    }
    paint(rgb(0xffed60));
    circle(x-.1f*r,y-.27f*r,.21f*r,cream);
}

// A curved tongue with a rolling shoulder, a curling tip and a hot inner core.
void flame(float x,float y,float w,float h,float bend){
    auto p=[=](float u,float v){return P{x+w*(u+bend*v*v),y-h*v};};
    dl->PathLineTo(p(-.96f,.08f));
    dl->PathBezierCubicCurveTo(p(-1.38f,.49f),p(.12f,.52f),p(-.22f,.94f),7);
    dl->PathBezierCubicCurveTo(p(-.36f,1.17f),p(.75f,.81f),p(.49f,.49f),7);
    dl->PathBezierCubicCurveTo(p(.35f,.27f),p(.99f,.59f),p(.94f,.26f),6);
    dl->PathBezierCubicCurveTo(p(1.28f,-.27f),p(-.57f,-.34f),p(-.94f,.06f),8);
    paint(rgb(0xdb2611),rgb(0x67102a),w*.15f);
    dl->PathLineTo(p(-.72f,.03f));
    dl->PathBezierCubicCurveTo(p(-1,.36f),p(.26f,.48f),p(.06f,.8f),7);
    dl->PathBezierCubicCurveTo(p(.76f,.52f),p(-.06f,.19f),p(.74f,.35f),7);
    dl->PathBezierCubicCurveTo(p(.99f,-.14f),p(-.28f,-.28f),p(-.72f,.02f),7);
    paint(rgb(0xff8611));
    dl->PathLineTo(p(-.5f,0));
    dl->PathBezierCubicCurveTo(p(-.57f,.27f),p(.06f,.28f),p(.05f,.51f),6);
    dl->PathBezierCubicCurveTo(p(.5f,.27f),p(.81f,-.19f),p(-.48f,-.01f),7);
    paint(rgb(0xffec58));
    circle(x,y,.24f*w,rgb(0xfff9bc));
}

// Vary depth, thickness and curl around a rounded-square orbit. The leading
// end disappears behind the die while the trailing ribbon spills over its rim.
void shadows(float x,float y,float size,float a,bool behind){
    constexpr int n=32;
    for(int side:{-1,1}){
        P outer[n+1],inner[n+1],light[n+1];
        for(int k=0;k<=n;k++){
            float t=float(k)/n, u=a+t*(behind?1.5f:2.46f)+(behind?2.32f:0);
            float c=cosf(u),s=sinf(u);
            float curve=sqrtf(sqrtf(c*c*c*c+s*s*s*s));
            float wave=sinf(13*t-a*3)+.38f*sinf(21*t+a*2);
            float radius=(behind?.38f:.367f)+.041f*wave;
            float width=(.054f+.012f*cosf(15*t+a*4))*sinf(t*PI);
            auto point=[&](float d){
                float r=size*side*(radius+d*width)/curve;
                return P{x+c*r,y+s*r};
            };
            outer[k]=point(1);
            inner[k]=point(-1);
            light[k]=point(.46f);
        }
        dl->PathLineTo(outer[0]);
        for(int j=1;j<=n;j++) dl->PathLineTo(outer[j]);
        for(int j=n-1;j>0;j--) dl->PathLineTo(inner[j]);
        paint(rgb(behind?0x392e55:0x50416e),rgb(0x160f2d),size*.022f);
        dl->AddPolyline(light+6,n-11,rgb(behind?0x665283:0x9a88b7),0,size*.022f);
        if(!behind) dl->AddPolyline(light+10,6,rgb(0xccc1da),0,size*.012f);
    }
}
} // namespace affliction

// Stay behind the rolling faces. Slotted dice keep their fire at the sides.
void flameRing(float x,float y,float s,float time,bool slotted=false){
    float a=affliction::angle(time);
    for(int j=0;j<10;j++)
        circle(x,y,s*(.79f-.024f*j),rgb(0xff5016,5+j*2));
    for(int j=0;j<5;j++){
        float f=a*5+j*2.6f;
        float px=x+s*(slotted?(j%2?-.49f:.49f):.245f*(j-2));
        float py=y+s*(slotted?.3f-.16f*j:-.44f+.045f*abs(j-2));
        float h=(slotted?.33f:.54f-.068f*abs(j-2))+.065f*sinf(f)+.03f*sinf(2*f);
        affliction::flame(px,py,s*(slotted?.16f:.2f),s*h,.62f*sinf(3*a+j*1.7f));
    }
    for(int j=0;j<4;j++){
        float t=affliction::cycle(5*a+j*1.67f);
        float px=x+s*(j%2?1:-1)*((slotted?.67f:.44f)+.1f*sinf(5*t+j));
        float py=y-s*((slotted?-.2f:.63f)+.52f*t);
        float r=s*.041f*sinf(PI*t);
        if(r<.65f) continue;
        circle(px,py,r*1.33f,rgb(0x76142a));
        circle(px,py,r,rgb(0xff7d14));
        circle(px,py-r*.16f,r*.59f,rgb(0xfff16f));
    }
}
void statusMotion(int kind,float x,float y,float size,float a){
    float r=size*.42f;
    if(kind==0){
        float u=a*3;
        P path[15];
        for(int j=0;j<15;j++){
            float t=u-.08f*(14-j);
            path[j]={x+r*cosf(t),y-r*(.85f+.28f*sinf(t))};
        }
        dl->AddPolyline(path,15,rgb(0x71320c),0,r*.135f);
        dl->AddPolyline(path,15,gold,0,r*.072f);
        affliction::star(path[14].x,path[14].y,r*.296f,u,false);
    }else if(kind==1){
        // Blue-edged wind whorls skim the ice in opposite directions.
        for(int k=0;k<2;k++){
            float t=affliction::cycle(3*a+k*PI), f=sinf(PI*t);
            if(f<.09f) continue;
            float dir=k?1:-1;
            float cx=x+dir*r*(2*t-1), cy=y+dir*r*(.96f+.105f*sinf(2*PI*t));
            P path[23];
            for(int j=0;j<23;j++){
                float u=j/22.f, angle=PI*(.5f-2.05f*u);
                float w=r*f*(.245f-.2f*u);
                path[j]={cx+dir*(cosf(angle)*w-.75f*r*f*powf(1-u,9)),cy+dir*sinf(angle)*w};
            }
            dl->AddPolyline(path,23,rgb(0x133863),0,.139f*r*f);
            dl->AddPolyline(path,23,rgb(0x71cfff),0,.089f*r*f);
            dl->AddPolyline(path,23,rgb(0xf2ffff),0,.043f*r*f);
        }
    }else if(kind==4){
        affliction::shadows(x,y,size,a,false);
        float t=affliction::cycle(a*2);
        affliction::drop(x+.84f*r,y+r*(-.18f+.94f*t*t),.184f*r*sinf(PI*t),true);
    }else if(kind==5){
        for(int k=0;k<4;k++){
            float u=k*PI/2+a;
            float l=.154f+.116f*sinf(4*a+2*k);
            affliction::star(x+r*cosf(u),y+r*sinf(u),r*l,.17f*sinf(3*a+k),true);
        }
    }else if(kind==2 || kind==3 || kind==6){
        for(int k=0;k<3;k++){
            float t=affliction::cycle(a*(kind==6?2:4)+k*2.1f);
            float dir=k==1?-1:1;
            float px=x+r*dir*(.81f+.078f*sinf(6*t+k));
            float py=y+r*(kind==2?.84f-t*1.96f:-.61f+t*1.59f);
            float w=r*(k==2?.119f:.162f)*sinf(PI*t);
            if(w<.58f) continue;
            if(kind==2){
                circle(px,py,w*1.14f,rgb(0x3c0955));
                circle(px,py,w*.89f,rgb(0x8909b3));
                circle(px-w*.1f,py-w*.17f,w*.66f,rgb(0xdb3cfc));
                circle(px-w*.31f,py-w*.37f,w*.26f,cream);
            }else if(kind==3){
                affliction::drop(px,py,w,false);
            }else{
                // Beveled flakes break off and tumble down the sides.
                px+=dir*r*t*.37f;
                float c=cosf(t*4),s=sinf(t*4);
                auto p=[&](float u,float v){return P{px+w*(c*u-s*v),py+w*(s*u+c*v)};};
                for(P v:{p(-1,-.3f),p(.13f,-1),p(.86f,-.5f),p(.55f,.79f),p(-.72f,.71f)})
                    dl->PathLineTo(v);
                affliction::paint(rgb(0x686671),ink,w*.32f);
                dl->AddTriangleFilled(p(-.8f,-.21f),p(.13f,-.79f),p(.62f,-.4f),rgb(0xd4d4db));
            }
        }
    }
}
void combatDie(int i,float x,float y,float s,int v,Q q){
    bool empowered=game.goldenDie(i);
    bool cold=valid(game.frozen,i) && game.frozen[i];
    float time=now+i*1.37f;
    if(game.burning(i)) flameRing(x,y,s,time,game.assigned(i));
    bool loan=game.borrowed(i);
    if(empowered){
        for(int j=0;j<14;++j)
            circle(x,y,s*(.94f-.027f*j+.045f*sinf(time*4)),rgb(0xffc627,6+j*2));
    }
    bool rage=i==game.rageIndex;
    float pulse=.5f+.5f*sinf(time*5);
    if(rage){
        for(int j=0;j<10;++j)
            circle(x,y,s*(.68f+.13f*pulse-.018f*j),rgb(0xff1724,9+int(14*pulse)));
        s*=1+.052f*pulse;
    }
    die(x,y,s,v,q,false,loan?classHue(game.loans[i-game.nativeDice].animal,game.loans[i-game.nativeDice].form):rage?DieHue::Rage:cold?DieHue::Ice:empowered?DieHue::Radiant:actorHue());
    if(rage){
        float cx=x+.43f*s,cy=y-.46f*s,r=s*(.15f+.036f*pulse);
        for(int pass=0;pass<3;++pass) for(int a:{-1,1}) for(int b:{-1,1}){
            Ink color=pass==0?ink:pass==1?cream:rgb(0xde0d21);
            dl->AddBezierQuadratic({cx+a*r*.23f,cy+b*r},{cx+a*r*.23f,cy+b*r*.23f},
                                   {cx+a*r,cy+b*r*.23f},color,r*(pass==0?.73f:pass==1?.53f:.31f),8);
        }
    }
    if(cold){
        // Six branching crystal arms at the corner leave the pips readable.
        for(int j=0;j<6;++j){
            float a=j*PI/3+.15f,c=cosf(a),b=sinf(a);
            auto point=[&](float u,float w){return P{x+s*(.44f+c*u-b*w),y+s*(-.41f+b*u+c*w)};};
            for(int pass=0;pass<2;++pass){
                Ink col=pass?rgb(0xf5ffff):rgb(0x358bb8);
                float stroke=max(1.f,s*(pass?.033f:.071f));
                dl->AddLine(point(0,0),point(.22f,0),col,stroke);
                for(int side:{-1,1}) dl->AddLine(point(.11f,0),point(.165f,.065f*side),col,stroke);
            }
        }
    }
    if(empowered || loan) for(int j=0;j<4;++j){
        float p=fmodf(time*.78f+j*.25f,1.f), pulse=sinf(PI*p);
        float a=x+s*((j%2?.64f:-.64f)+.12f*sinf(time*3+j)), b=y+s*(.38f-1.37f*p);
        float r=s*(.033f+.032f*pulse);
        if(loan || (i<game.nativeDice && i>=game.nativeDice-game.giftedRoll)){
            for(int pass=0;pass<2;++pass){
                Ink col=rgb(pass?0xff7395:0x922b55,int(255*pulse));
                float w=r*(pass?1.f:1.27f);
                for(int side:{-1,1}) circle(a+side*w*.73f,b,w,col);
                dl->AddTriangleFilled({a-w*1.6f,b+w*.48f},{a+w*1.6f,b+w*.48f},{a,b+w*2.13f},col);
            }
        }else{
            affliction::star(a,b,r*1.4f*pulse,.17f*sinf(3*time+j),true);
        }
    }
}
void d20(float x, float y, float radius, Q q, Ink tint) {
    int top = ico.top(q) - 1;
    // Transform shared vertices once. Draw every visible edge once with round
    // junctions instead of mitering individual triangles at grazing angles.
    array<P,12> screen;
    bool edge[12][12]{}, joint[12]{};
    auto pos = [&](V v) {
        V p=Vector3RotateByQuaternion(v,q);
        return P{x+p.x*radius/.66f,y+p.y*radius/.66f};
    };
    transform(ico.vertices.begin(),ico.vertices.end(),screen.begin(),pos);
    auto flags=dl->Flags;
    dl->Flags &= ~ImDrawListFlags_AntiAliasedFill;
    for (int j=0;j<20;++j) {
        V n=Vector3RotateByQuaternion(ico.normals[j],q);
        if (n.z<=0) continue;
        auto tri=ico.triangles[j];
        P a=screen[tri[0]], b=screen[tri[1]], c=screen[tri[2]];
        if((b.x-a.x)*(c.y-a.y)<(b.y-a.y)*(c.x-a.x)) swap(b,c);
        dl->AddTriangleFilled(a,b,c,tint);
        if(j!=top) dl->AddTriangleFilled(a,b,c,rgb(0x1c1038,int(170-90*n.z+45*n.y)));
        for(int k=0;k<3;++k) {
            int l=tri[k], r=tri[(k+1)%3];
            edge[min(l,r)][max(l,r)]=true;
            joint[l]=true;
        }
    }
    dl->Flags=flags;
    for(int pass=0;pass<2;++pass) {
        float width=max(1.f,radius*(pass ? .011f : .038f));
        Ink color=pass ? rgb(0xf1cba7) : ink;
        for(int i=0;i<12;++i) if(joint[i]) {
            for(int j=i+1;j<12;++j)
                if(edge[i][j]) dl->AddLine(screen[i],screen[j],color,width);
            dl->AddCircleFilled(screen[i],width*.5f,color,10);
        }
    }
    for(int j=0;j<20;++j) {
        auto n=Vector3RotateByQuaternion(ico.normals[j],q);
        if (n.z > .4f) {
            auto m = pos(ico.normals[j] * .52f);
            text(str(j + 1), m.x, m.y, radius * (j == top ? .39f : .176f),
                 j == top ? cream : rgb(0xffebde, 165), 120, true);
        }
    }
}
