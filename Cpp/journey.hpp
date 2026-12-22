#pragma once
// A second vaulted passage in the side wall. The moving wall reveals the junction.
void sidePassage(float x, float base) {
    auto arch = [&](float radius, Ink tint) {
        circle(x, base-203, radius, tint);
        box({x-radius,base-203,2*radius,203},tint,0,0);
    };
    arch(143,ink);
    arch(110,rgb(0x071529));
    // Reuse the painted vault at a smaller scale, clipped to the curved opening.
    auto vault = [&](float left,float right,float top,float bottom) {
        R bounds{x+left,base+top,right-left,bottom-top};
        image("hall",bounds,{.5f+left/1280,.77f+top/410},
              {.5f+right/1280,.77f+bottom/410},0,rgb(0x97d4e8));
    };
    vault(-106,106,-203,0);
    for(int j=0;j<53;++j) {
        float width=sqrtf(106*106-4*j*j);
        vault(-width,width,-205-2*j,-203-2*j);
    }
    dl->AddRectFilledMultiColor({x-105,base-201},{x+105,base},
        rgb(0x0a102b,0),rgb(0x0a102b,0),rgb(0x070920),rgb(0x070920));
    for (int i=0;i<9;++i) {
        float t=i/8.f, w=32+72*t, y=base-145+143*t*t;
        box({x-w,y,2*w,4+24*t},rgb(0x162238),ink,2,1);
        line(x-w,y,x+w,y,rgb(0x5fb4bb,205-i*16),2+t*2);
    }
    for (int i=0;i<13;++i) {
        auto point = [&](float a,float r){return P{x+cosf(a)*r,base-203+sinf(a)*r};};
        float a=PI+i*PI/13+.009f,b=a+PI/13-.018f;
        float r=i==6 ? 154 : 141;
        dl->AddQuadFilled(point(a,r),point(b,r),point(b,106),point(a,106),
                          i==6 ? rgb(0xa7774c) : i%2 ? rgb(0x39405a) : rgb(0x454f69));
        dl->AddLine(point(a,107),point(b,107),rgb(0x81d2ca),3);
        dl->AddLine(point(a,r-2),point(b,r-2),rgb(0x696583),3);
    }
    for(int sign : {-1,1}) {
        float column=x+sign*124;
        for(int i=0;i<5;++i) {
            float y=base-202+i*41;
            box(center(column,y+20,39,40),i%2 ? rgb(0x333950):rgb(0x454c65),ink,4);
            line(column-sign*17,y+3,column-sign*17,y+36,rgb(0x69a3ac),3);
        }
        for(int j=0;j<8;++j) {
            float xx=column+sign*(j*8-22), yy=base-219+9*sinf(j*2.1f);
            line(xx,yy,xx-4,yy+12+(j%4)*7,rgb(0x24332e),4);
            dl->AddEllipseFilled({xx-2,yy+11},{5,10},j%2 ? rgb(0x395331) : rgb(0x526832),.6f*sign);
        }
        box(center(column,base-201,53,20),rgb(0x5e5663),ink,4);
        box(center(column,base,52,23),rgb(0x35354c),ink,4);
    }
    for(int i=0;i<7;++i) {
        float y=base+14+i*14;
        box(center(x-12*i,y,180+19*i,10),rgb(0x3b7886,125-14*i),0,4);
    }
    for(int i=0;i<20;++i) {
        float t=fmodf(now*.3f+i*.347f,1.f);
        circle(x+68*sinf(i*13.2f+t),base-40-t*193,1+i%3,rgb(0xb0ffda,int(175*sinf(t*PI))));
    }
}
void corridor(float progress, bool departing, bool stopped) {
    float t=clamp(progress,0.f,1.f);
    float travel=t*t*(3-2*t);
    float offset=departing ? -travel*670 : (1-travel)*470;
    image("hall",{-780+offset,0,2810,900});
    sidePassage(1070+offset,640);
    for(int rank=3;rank>=0;--rank) {
        int id=game.party[rank];
        auto &hero=game.u[id];
        float gait=(t*7+rank*.29f)*PI;
        float stride=stopped ? 0 : clamp(min(t,1-t)*9,0.f,1.f);
        float x=749-rank*184+(departing ? travel*1000 : (travel-1)*840);
        float foot=699+6*(rank%2);
        float hop=abs(sinf(gait))*stride;
        float stretch=1+stride*.046f*(2*hop-1)+.013f*sinf(now*3+id);
        float size=hero.hp ? 194 : 140;
        dl->AddEllipseFilled({x,foot},{size*(.43f-.06f*hop),16},rgb(0x070619,175));
        portrait(hero.kit.animal,x,foot-size*.5f*stretch-17*hop,size,
                 stride*(.08f*sinf(gait)+.045f),stretch,hero.hp ? 0xffffffff : rgb(0xafaabb,150));
        for(int j=0;j<3;++j)
            circle(x-48-j*12,foot-6-j*hop*7,3+j*2,rgb(0xeec982,int(84*hop)));
    }
}

namespace journey {
enum Step { Idle, Entry, Approach, Departure };
Step step = Idle;
double started = 0;
bool doorPlayed = false, musicPlayed = false;
double clockNow() { return testing ? now : GetTime(); }
bool draw(Phase previous) {
    if (view != Play) { step=Idle; return false; }
    if (step == Idle) {
        if (game.phase == Path && previous != Path)
            step = previous == Draft ? Entry : Approach;
        else if (previous == Path && game.phase != Path)
            step = Departure;
        else return false;
        started=clockNow();
        doorPlayed=musicPlayed=false;
        resetInput();
        cancel();
        studio=false;
        if (step == Entry) sound(fx::torch);
    }
    float age=float(clockNow()-started);
    if (step == Entry) {
        if (age >= .65f && !doorPlayed) { sound(fx::door); doorPlayed=true; }
        if (age >= 1.55f && !musicPlayed) { sound(fx::overture); musicPlayed=true; }
        if (age < 3) {
            // Draw the final build without accepting changes to the party.
            view=Build;
            mouse={-200,-200};
            press=release=false;
            choose();
            view=Play;
            box({0,0,1440,900},rgb(0,int(255*rollingTray::ease(age/3))),0,0);
            return true;
        }
        age-=3;
    }
    if (age >= 2) { step=Idle; return false; }
    corridor(age/2,step==Departure,false);
    float fade = (step==Entry || (previous==Camp && step==Approach)) ? 1-rollingTray::ease(age/.74f) : 0;
    if(step==Departure) fade=rollingTray::ease((age-1.79f)/.21f);
    if(fade>0) box({0,0,1440,900},rgb(0,int(255*fade)),0,0);
    return true;
}
}
