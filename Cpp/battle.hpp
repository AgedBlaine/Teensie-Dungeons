#pragma once
#include "screens.hpp"
int hoveredFoe = -1, previewFoe = -1, lastTargetHover = -1;
float boardFlip = 0;
int lastBurn=0;
float burnAt=-10;
int burnPreview=0;
void creature(int n,float x,float y,float size,float angle=0,Ink tint=0xffffffff,float stretch=1){
    float left=(n%5)*.2f, right=left+.2f,top=(n%10/5)*.5f;
    if(n==18) right=.784f;
    if(n==19) left=.784f;
    if(n==24) swap(left,right);
    image("beasts"+str(1+n/10),center(x,y,size,size*stretch),{left,top},{right,top+.5f},angle,tint);
}
void actorArt(const Unit &h,float x,float y,float size,float angle=0,Ink tint=0xffffffff,float stretch=1){
    if(h.form>=0) creature(petDef(h.form)["Atlas"],x,y,size,angle,tint,stretch);
    else if(h.kind<0) portrait(h.kit.animal,x,y,size,angle,stretch,tint);
    else if(monster(h.kind).contains("Atlas")) creature(monster(h.kind)["Atlas"],x,y,size,angle,tint,stretch);
    else icon(4+h.kind,x,y,size,angle,true,tint,stretch);
}
VI turnOrder(const Game &combat) {
    VI order{combat.actor};
    for (int id : combat.queue)
        if (combat.u[id].hp && id != combat.actor)
            order.push_back(id);
    return order;
}

namespace opening {
float started=0, reveal=0;
constexpr float hold=.21f, travel=.78f, land=.23f;
float entry(int index){
    float at=.07f;
    for(int i=0;i<index;++i) at+=.35f*powf(.79f,float(i));
    return at;
}
void start(){
    started=now;
    reveal=game.newRound ? entry(int(game.queue.size()))+.30f : 0;
    previewFoe=hoveredFoe=lastTargetHover=-1;
    boardFlip=0;
}
float age(){return now-started;}
bool ready(){return age()>=reveal+hold+travel+land;}
float progress(){return game.awaitingRoll ? clamp((age()-reveal-hold)/travel,0.f,1.f) : 1.f;}
float entrance(int index){
    return game.awaitingRoll && game.newRound ? clamp((age()-entry(index))/.22f,0.f,1.f) : 1.f;
}
void arrow(){
    float t=progress(),s=t*t*(3-2*t);
    bool foe=game.actor>=4;
    int rank=indexOf(foe?game.foes:game.party,game.actor);
    float dest=foe?897+201*rank:608-164*rank;
    float x=720+(dest-720)*s;
    float y=450-(game.hero().kind==3?297:284)*s-76*sinf(PI*s);
    float arrival=age()-reveal-hold-travel;
    if(arrival>=0) y+=7*sinf(24*arrival)*expf(-10*arrival)+3*sinf(5*arrival);
    float size=15+7*(1-s);
    auto pointer=[&](float r, float offset, Ink c){
        dl->AddTriangleFilled({x-r,y-r*.52f+offset},{x+r,y-r*.52f+offset},{x,y+r*.69f+offset},c);
    };
    pointer(size+5,1,ink);
    pointer(size+2,0,rgb(0xc47118));
    pointer(size,-1,gold);
    line(x-size*.72f,y-size*.38f-1,x+size*.72f,y-size*.38f-1,cream,2);
}
}
// Align the visible glyph bounds, including the slash, to physical pixels.
void counter(string value,float x,float y,float size,float limit){
    auto font=numerals[clamp(int(roundf((size*scale-16)/8)),0,3)];
    float width=font->CalcTextSizeA(size,1000,0,value.c_str()).x;
    size=min(size,size*limit/width);
    int first=dl->VtxBuffer.Size;
    dl->AddText(font,size,{x-width*.5f,y-size*.5f},0xffffffff,value.c_str());
    if(first==dl->VtxBuffer.Size) return;
    P lo=dl->VtxBuffer[first].pos,hi=lo;
    for(int j=first;j<dl->VtxBuffer.Size;++j){
        auto p=dl->VtxBuffer[j].pos;
        lo.x=min(lo.x,p.x);hi.x=max(hi.x,p.x);
        lo.y=min(lo.y,p.y);hi.y=max(hi.y,p.y);
    }
    float left=(roundf(dx+scale*(x-(hi.x-lo.x)/2))-dx)/scale;
    float top=(roundf(dy+scale*(y-(hi.y-lo.y)/2))-dy)/scale;
    for(int j=first;j<dl->VtxBuffer.Size;++j){
        auto &p=dl->VtxBuffer[j].pos;
        p.x+=left-lo.x;p.y+=top-lo.y;
    }
}

int turnCarousel() {
    static VI previous;
    static int round = -1;
    static float changed = -1;
    static array<float,7> from{};
    auto position = [](int i,int n){ return 720.f+(i-(n-1)*.5f)*65; };
    auto order = turnOrder(game);
    if (order != previous || round != game.round) {
        for (int i=0;i<order.size();++i) {
            int old = indexOf(previous,order[i]);
            from[order[i]] = old < 0 || round != game.round
                ? position(i,order.size()) + 26 : position(old,previous.size());
        }
        previous = order;
        round = game.round;
        changed = now;
    }
    float t = clamp((now-changed)/.24f,0.f,1.f);
    float ease = 1-powf(1-t,3);
    float y = 118;
    int hovered = -1;
    float width = order.size()*65.f+14;
    box(center(720,y+3,width,60),rgb(0x070516,170),0,30);
    box(center(720,y,width,60),rgb(0x171326,236),rgb(0x65516a),30,2);
    for (int i=0;i<order.size();++i) {
        float pop=opening::entrance(i);
        if(pop<=0) continue;
        int firstVertex=dl->VtxBuffer.Size;
        int id=order[i];
        auto &unit=game.u[id];
        float x=from[id]+(position(i,order.size())-from[id])*ease;
        bool hot=!bagOpen && !guide && over(center(x,y,58,58));
        if (hot) hovered=id;
        float radius=i==0 ? 28+3*sinf(t*PI) : hot ? 25 : 22;
        Ink rim=i==0 ? gold : id<4 ? rgb(0x78caff) : rgb(0xff8072);
        if (i==0) circle(x,y,radius+3,rgb(0xffb234,90));
        circle(x,y,radius+1,ink);
        circle(x,y,radius,hot ? cream : rim);
        circle(x,y,radius-2.5f,id<4 ? rgb(0x24415a) : rgb(0x612d3c));
        actorArt(unit,x,y-1,radius*1.75f);
        float badgeX=x+radius*.72f;
        circle(badgeX,y+17,11,ink);
        circle(badgeX,y+17,9,rim);
        text(str(unit.init),badgeX,y+17,15,ink);
        if(pop<1){
            float z=1+2.4f*powf(pop-1,3)+1.4f*powf(pop-1,2);
            for(int j=firstVertex;j<dl->VtxBuffer.Size;++j){
                auto &p=dl->VtxBuffer[j].pos;
                p={x+(p.x-x)*z,y+(p.y-y)*z-12*(1-pop)};
            }
        }
        if (i+1<order.size() && pop>.7f) {
            line(x+31,y-4,x+35,y,cream,2);
            line(x+35,y,x+31,y+4,cream,2);
        }
    }
    return hovered;
}
// A luminous rune on the opposite end of the bar from the steel shield.
void wardBadge(float x,float y,int amount){
    float w=amount>99?17.f:15.f;
    float pulse=.5f+.5f*sinf(3*now);
    circle(x,y,21+2*pulse,rgb(0xc489ff,int(50+40*pulse)));
    for(int layer=0;layer<3;layer++){
        float a=w+2-layer*2.3f,b=20-layer*2.4f;
        P rune[]={{x,y-b},{x+a,y-b*.5f},{x+a,y+b*.5f},{x,y+b},{x-a,y+b*.5f},{x-a,y-b*.5f}};
        dl->AddConvexPolyFilled(rune,6,layer==0?ink:layer==1?rgb(0xe3b5ff):rgb(0x642994));
    }
    auto glint=[&](float px,float py,float s){
        P star[]={{px,py-s},{px+s*.27f,py-s*.26f},{px+s*.85f,py},{px+s*.27f,py+s*.26f},
                  {px,py+s},{px-s*.27f,py+s*.26f},{px-s*.85f,py},{px-s*.27f,py-s*.26f}};
        for(int j=0;j<8;j++) dl->AddTriangleFilled({px,py},star[j],star[(j+1)%8],cream);
    };
    glint(x+11,y-12,5+2*pulse);
    glint(x-11,y+11,4);
    counter(str(amount),x,y,18,amount>99?24:20);
}
// The combat HUD and animated preview use the same atlas and motion.
void statusDie(int i,int value,float x,float y,float side,float time){
    float a=affliction::angle(time);
    float pulse=sinf(3*a);
    float iconSize=side*(.92f+.035f*pulse), height=iconSize;
    float cy=y+side*.035f*pulse;
    if(i==6){
        // A labored inhale, small catch and long exhale. Keep the base planted.
        float t=a/(2*PI);
        auto ease=[t](float start,float end){
            float u=clamp((t-start)/(end-start),0.f,1.f);
            return u*u*(3-2*u);
        };
        float breath=.83f*ease(0,.31f)-.08f*ease(.31f,.38f)+.25f*ease(.38f,.48f)-ease(.5f,.96f);
        height=side*(.86f+.14f*breath);
        iconSize=side*(.95f-.06f*breath);
        cy=y+side*.4f-height*.422f;
        pulse=.3f*sinf(a);
    }
    if(i==4) affliction::shadows(x,cy,iconSize,a,true);
    if(i==7) flameRing(x,cy+side*.035f,side*.625f,time);
    image(i==6?"status-inactive":"status",center(x,cy,iconSize,height),
          {i%4*.25f,i<4?0.f:.477f},{i%4*.25f+.25f,i<4?.47f:1.f},
          pulse*(i==0?.12f:.045f),i==6?rgb(0xe4e5e9):0xffffffff);
    statusMotion(i,x,cy,iconSize,a);
    text(str(value),x,y+side*.022f,side*.51f,ink,side*.6f);
}
void stage() {
    hoveredFoe = -1;
    image("hall", {0, 0, 1440, 476});
    dl->AddRectFilledMultiColor({0, 0}, {1440, 115}, rgb(0x070517, 155), rgb(0x070517, 155), 0, 0);
    for (int i = 0; i < 28; i++) {
        float p = fmodf(i * .733f + now * .32f, 1.f);
        circle((i % 2 == 0 ? 256 : 1172) + sinf(i * 37 + p * 4) * 61, 320 - i % 4 * 55 - 115 * p, 1 + i % 3,
               rgb(0xffab44, int(188 * sinf(p * PI))));
    }
    icon(11, 53, 51, 61);
    text("FLOOR " + str(game.floor), 125, 36, 17, gold, 140, true);
    text(txt(dungeon()), 180, 62, 28, cream, 260, true);
    prop(center(180, 62, 260, 31), dungeon(), "Name");
    box({501, 26, 438, 53}, rgb(0x0c0d1e, 216), rgb(0x3b374c), 26);
    for (int i = 0; i < 5; i++) {
        float x = 540 + i * 90;
        if (i)
            for (int j = 0; j < 5; j++)
                circle(x - 65 + j * 10, 53, 2, rgb(0xa29793));
        bool on = game.leg == i;
        circle(x, 53, on ? 24 : 19, on ? gold : rgb(0x71657e));
        circle(x, 53, on ? 21 : 17, on ? rgb(0xad5a27) : i < game.leg ? rgb(0x418061) : rgb(0x302b42));
        if (i == 4 || on)
            icon(i == 4 ? 10 : 11, x, 53, on ? 46 : 35);
        else
            text(i < game.leg ? "•" : "?", x, 52, 24);
    }
    R cog=center(1370,53,52,49);
    box(cog,over(cog)?rgb(0x62516a):rgb(0x30283e),rgb(0x85758b),12);
    for(int j=0;j<8;++j) {
        float a=j*PI/4;
        line(1370+10*cosf(a),53+10*sinf(a),1370+17*cosf(a),53+17*sinf(a),cream,6);
    }
    circle(1370,53,13,cream); circle(1370,53,6,ink);
    if(click(cog)) guide=true;
    int inspected = turnCarousel();
    string tip = "";
    float tx = 0;
    for (int id = 0; id < 4 + game.foes.size(); id++) {
        bool foe = id >= 4;
        auto &h = game.u[id];
        int rank = indexOf(foe ? game.foes : game.party, id);
        float x = foe ? 897 + 201 * rank : 608 - 164 * rank;
        bool active = id == game.actor && opening::progress()>=1;
        bool targeting=game.phase==Battle && (game.target>=0||itemAim>=0);
        bool validAim=targeting && (itemAim>=0?game.validItemTarget(itemAim,id):game.validTarget(id));
        bool can=validAim && lobby->mine(game.actor);
        R area = center(x, 279, 158, 251);
        if (can && click(area)){
            if(itemAim>=0){send({Use,itemAim,game.actor,id});itemAim=-1;}
            else send({Cast,id});
        }
        if (over(area) || inspected == id) {
            if (foe && h.hp) hoveredFoe = id;
            tx = x;
            tip = h.name() + "\nInitiative " + str(h.init);
        }
        if(h.hp && (targeting ? can && (over(area)||inspected==id) : foe && hoveredFoe==id) && !bagOpen && !guide){
            Ink border=targeting?(foe?rgb(0xff534e):rgb(0x58ee90)):gold;
            R frame=center(x,269,foe?194:161,224);
            box(frame,(border & 0xffffffu) | (23u<<24),rgb(0x2d1b18,215),20,8);
            box(frame,0,border,20,4);
        }
        dl->AddEllipseFilled({x, 362}, {80, 16}, rgb(0x060312, 175));
        if (active || can || inspected == id) {
            Ink glow = can ? foe ? peach : mint : gold;
            dl->AddEllipse({x, 362}, {84 + 3 * sinf(5 * now), 17}, glow, 0, 48, 3);
        }
        float age = now - hitAt, lunge = age < .42f && game.source == id ? sinf(age * 7.48f) : 0;
        float hit = age < .48f && game.hit == id ? sinf(age * 43) * (1 - age / .48f) : 0;
        float size = (foe ? h.kind == 3 ? 204 : 179 : 167) * (!h.hp ? .65f : can && over(area) ? 1.09f : 1.f);
        float stretch = 1 + .025f * sinf(now * 3 + id * 2.3f) + .09f * lunge;
        float ax = x + (foe ? -1 : 1) * lunge * 63 + hit * 20, ay = 369 - size * .5f * stretch - 35 * lunge;
        float angle = .015f * sinf(now * 3 + id) + hit * .23f + (foe ? -1 : 1) * .15f * lunge;
        Ink tint = !h.hp ? rgb(0x9783a1, 130) : hit && age < .14f ? peach : 0xffffffff;
        inactiveSprite=targeting && !validAim;
        int view=game.phase==Enemy?game.actor:boardFlip>=.5f?previewFoe:-1;
        if(view>=4 && !targeting){
            auto &list=monster(game.u[view].kind)["Techniques"];
            for(int k=0;k<list.size();++k) if(over(center(496.5f+261*k,728,242,296))){
                auto &t=list[k];
                bool self=all_of(t["Effects"].begin(),t["Effects"].end(),[](auto &e){return e["Target"]=="Self";});
                inactiveSprite=self?id!=view:friendly(t)?!foe:foe||!inRange(t,indexOf(game.living(game.party),id));
            }
        }
        if(inactiveSprite) tint=rgb(0xc4c4cf,184);
        actorArt(h,ax,ay,size,angle,h.hidden?rgb(0xbdb0fc,55):tint,stretch);
        inactiveSprite=false;
        if (h.cover && h.hp) {
            if(petDef(h.pet).contains("Atlas")) creature(petDef(h.pet)["Atlas"],x+51,328,87);
            else portrait(petDef(h.pet)["Sprite"], x + 51, 328, 87);
            box(center(x + 51, 365, 81, 25), rgb(0x113f49), mint);
            text("HP " + str(h.cover), x + 51, 365, 16, mint);
        }
        box({x - 71, 385, 145, 31}, rgb(0x332338), ink, 11, 3);
        if (h.hp) {
            float w = 139.f * h.hp / h.maximum;
            box({x - 68, 388, w, 25}, foe ? rgb(0xdb3745) : rgb(0x33ad50), 0, 8);
            box({x - 68, 388, w, 12}, foe ? rgb(0xff7161) : rgb(0x78dc68), 0, 6);
        }
        // Ward faces the opposing party. Armor follows immediately behind it.
        bool showWard=h.ward>0,showSteel=h.armor>0;
        float facing=foe?-1.f:1.f;
        float armorX=x+facing*(showWard?31.f:64.f);
        bool both=showWard && showSteel;
        float hpX=x-facing*(both?25.f:showWard||showSteel?6.f:0.f);
        float badge=h.maximum>99 ? (both?78:90) : 72;
        box(center(hpX,400.5f,badge,19),rgb(0x171626,225),0,6);
        counter(str(h.hp)+" / "+str(h.maximum),hpX,400.5f,20,badge-6);
        bool tips=!guide && !bagOpen && drag<0 && !targeting && !studio;
        if(showSteel){
            for(int j=0;j<2;++j){
                float s=(j?10:13)+(h.armor>99?3:0);
                P shield[]={{armorX-s,400-.9f*s},{armorX,400-1.22f*s},
                            {armorX+s,400-.9f*s},{armorX+s,400+.4f*s},
                            {armorX,400+1.4f*s},{armorX-s,400+.4f*s}};
                dl->AddConvexPolyFilled(shield,6,j?rgb(0x1c3456):rgb(0xaed9ff));
            }
            counter(str(h.armor),armorX,399,18,h.armor>99?24:19);
            R steel=center(armorX,399,30,32);
            if(tips && over(steel)) keywordTip({"Armor"},h.armor);
            field(steel,str(h.armor),[id](string v){game.u[id].armor=clamp(stoi(v),0,999);});
        }
        if(showWard){
            R rune=center(x+facing*64,400,34,38);
            wardBadge(rune.cx(),rune.cy(),h.ward);
            if(tips && over(rune)) keywordTip({"Ward"},h.ward);
            field(rune,str(h.ward),[id](string v){game.u[id].ward=clamp(stoi(v),0,999);});
        }
        field(center(hpX,400,both?78:94,26), str(h.hp), [id](string v) {
            auto &h = game.u[id];
            h.hp = clamp(stoi(v), 1, h.maximum);
        });
        int count = 8 - std::count(h.status.begin(), h.status.end(), 0), j = 0;
        float side = min(46.f, 156.f / max(count, 1));
        for (int i = 0; i < 8; i++)
            if (h.status[i] && h.hp) {
                float pos = x + (j++ - (count - 1) * .5f) * side;
                R r = center(pos, 445, side, side);
                statusDie(i,h.status[i],pos,445,side,now+id*.31f+i*.47f);
                if (over(r)) {
                    if(!guide && !bagOpen && drag<0) keywordTip({conditions[i]},h.status[i]);
                }
            }
        if(game.burnActor==id && now>=burnAt && now-burnAt<1.1f){
            float top=334-60*(now-burnAt);
            box(center(x,top,113,33),rgb(0x571528),rgb(0xff9637),10);
            text("Burn  -"+str(game.burnPaid)+" HP",x,top,20,cream,104);
        }
        if (age < .8f && game.hit == id && game.delta)
            text((game.delta > 0 ? "+" : "") + str(game.delta), x, 240 - age * 90, 44,
                 game.delta > 0 ? mint : peach, 135, true);
    }
    opening::arrow();
    if (!tip.empty()) {
        tx = tx < 720 ? 1197.f : 243.f;
        box(center(tx, 114, 305, 54), ink, rgb(0x876977));
        text(tip.substr(0,tip.find('\n')),tx,103,20,gold,286);
        text(tip.substr(tip.find('\n')+1),tx,125,17,cream,286);
    }
}
bool localTurn() { return !game.awaitingRoll && game.phase == Battle && lobby->mine(game.actor); }
struct DragDie {
    P pos{}, vel{};
    float size = 60;
};
vector<DragDie> bodies(16);
map<int, P> homes;
#include "rolling_tray.hpp"
struct ChainCue { float start; VI values; };
map<int, ChainCue> chains;

void boundDie(float x, float y, int value, float age) {
    // Four anchored half-chains spool inward, then pull the clasp taut.
    float p = clamp(age / .24f, 0.f, 1.f);
    float snap = max(0.f, age - .24f);
    float bounce = sinf(48 * snap) * expf(-16 * snap);
    float radius = 29 + 2 * bounce;
    box(center(x, y, 52, 52), rgb(0x865539), brown, 9, 2);
    die(x, y, 44 - 4 * bounce, value, {}, true,actorHue());
    for (int a : {-1, 1}) for (int b : {-1, 1}) {
        float ax = x + a * radius * .84f, ay = y + b * radius * .84f;
        circle(ax, ay, 5, ink);
        circle(ax, ay, 3, rgb(0xd79246));
        for (int j = 0; j < 5; ++j) {
            float d = clamp(p * 5 - j, 0.f, 1.f);
            if (!d) break;
            float u = (j + d * .5f) / 5;
            float bow = 5 * sinf(PI * u) * (1 - p);
            float cx = ax + (x - ax)*u + a*bow, cy = ay + (y - ay)*u - b*bow;
            float dx = a*2.55f*d, dy = b*2.55f*d;
            auto link = [&](float offset, float width, Ink color) {
                line(cx-dx, cy-dy+offset, cx+dx, cy+dy+offset, color, width);
            };
            link(1, 8, ink);
            link(0, 5.5f, j%2 ? rgb(0x8191aa) : rgb(0xb9cce4));
            if (!(j%2)) link(0, 2, rgb(0x394055));
            link(-1.7f, 1, cream);
        }
    }
    if (p == 1) {
        float cy = y - 4 * bounce;
        pad(x, cy);
        if (snap < .16f) {
            float t = snap / .16f;
            for (int j = 0; j < 8; ++j) {
                float a = j * PI / 4, dx = cosf(a), dy = sinf(a);
                float r = 12 + 17*t;
                line(x+r*dx, cy+r*dy, x+(r+8)*dx, cy+(r+8)*dy, rgb(0xffce43, int(255*(1-t))), 3);
            }
        }
    }
}
// Record the actual row during layout so shared, form and gear cards work on any page.
P aimSource{};
void targetingArrow(P start,P end,bool ally){
    float dx=end.x-start.x,dy=end.y-start.y,len=hypotf(dx,dy);
    if(len<12) return;
    Ink fill=ally?rgb(0x58ee90):rgb(0xff534e);
    Ink shine=ally?rgb(0xc1ffcb):rgb(0xffb393);
    float bend=min(155.f,len*.28f)*clamp(dx/185.f,-1.f,1.f);
    P control{(start.x+end.x)*.5f+dy/len*bend,(start.y+end.y)*.5f-dx/len*bend};
    // Walk the curve by distance to keep dot spacing and speed constant.
    float next=fmodf(now*154.f,21.f),walk=0;
    P prev=start;
    for(int j=1;j<=64;++j){
        float t=j/64.f,u=1-t;
        P pt{u*u*start.x+2*u*t*control.x+t*t*end.x,u*u*start.y+2*u*t*control.y+t*t*end.y};
        float step=hypotf(pt.x-prev.x,pt.y-prev.y);
        while(next<walk+step){
            float f=(next-walk)/step;
            float x=prev.x+f*(pt.x-prev.x),y=prev.y+f*(pt.y-prev.y);
            if(hypotf(x-end.x,y-end.y)>26){
                circle(x,y+1,7,ink);
                circle(x,y,5,fill);
                circle(x-1,y-1.5f,1.8f,shine);
            }
            next+=21;
        }
        prev=pt;walk+=step;
    }
    float angle=atan2f(end.y-control.y,end.x-control.x);
    float c=cosf(angle),s=sinf(angle),scale=min(1.f,len/39);
    auto point=[&](float back,float side){
        return P{end.x-scale*(c*back+s*side),end.y-scale*(s*back-c*side)};
    };
    for(int sign:{-1,1}){
        P tip=point(0,0),wing=point(33,16*sign),base=point(24,0);
        dl->AddTriangleFilled(tip,wing,base,fill);
        dl->AddLine(tip,wing,ink,4);
        dl->AddLine(wing,base,ink,4);
    }
    dl->AddLine(point(10,-2),point(24,-9),shine,3);
}
void techniqueRow(int k, float x, float y, bool item) {
    auto &t = technique(k);
    auto &h = game.hero();
    auto parts = split(txt(t, "Rule"), '&');
    R area = item ? center(x, 799, 224, 136) : center(x, y + 41, 231, 111);
    bool hot = over(area) && !bagOpen && !guide, spent = game.spent(k);
    int held = drag >= 0 ? drag : chosen;
    int best = -1;
    float dist = 1000;
    VI values;
    auto found = game.slots.find(k);
    for (int j = 0; j < parts.size(); j++) {
        int idx = found == game.slots.end() ? -1 : found->second[j];
        values.push_back(idx >= 0 ? game.dice[idx] : 0);
        float cx = x + (j - (parts.size() - 1) * .5f) * 57;
        if (idx >= 0)
            homes[idx] = {cx, y + (item ? 84.f : 75.f)};
        if (game.slotOK(held, k, j) && abs(cx - mouse.x) < dist) {
            best = j;
            dist = abs(cx - mouse.x);
        }
    }
    if (hot && best >= 0){
        values[best] = game.dice[held];
        burnPreview=(game.burning(held)?2:0)+(found==game.slots.end()?0:game.burnCost(found->second));
    }
    if ((hot || game.target == k) && !spent)
        box(area, game.target == k || best >= 0 ? rgb(0xffe68a) : rgb(0xffdfad), rgb(0xd59e60));
    bool marked = studio || (!spent && t.value("Uses", 1) != 1);
    int shape=formIcon(t);
    if(shape>=0) icon(shape,x-91,y,32);
    text(txt(t), x, y, 21, spent ? rgb(0xa58965) : brown, marked || shape>=0 ? 140 : 217);
    useMarker(t, x + 93, y, game.casts(k));
    techniqueText(t, x - (studio ? 18 : 0), y + 21, studio ? 172 : 222,
            true, values, 17,game.front(k));
    float cy = y + (item ? 84 : 75);
    if(game.target==k) aimSource={x+(friendly(t)?-97.f:97.f),y+20};
    if (studio || !spent) need(t, x, cy, item?48:43);
    if (!studio && h.locks.count(k)) {
        auto &row = h.locks[k];
        int heldCount = count_if(row.begin(), row.end(), [](int v){ return v > 0; });
        auto cue = chains.find(k);
        float age = cue == chains.end() ? 1.f : now - cue->second.start;
        bool binding = age < .62f && found == game.slots.end();
        if (binding || spent) {
            int count = parts.size();
            for (int j = 0; j < count; ++j) {
                int index = int(row.size()) - count + j;
                if (valid(row, index) && row[index])
                    boundDie(x + (j - (count - 1)*.5f)*57, cy, row[index], age);
            }
        }
        if(!guide && !bagOpen && drag<0 && over(center(x+84,cy,46,37))) keywordTip({"Lock"});
        pad(x + 74, cy);
        text(str(heldCount), x + 94, cy, 18, brown);
        if (spent) return;
    }
    if (spent && !studio) {
        text("Used", x, cy, 19, rgb(0x967955));
        return;
    }

    editTech(t, center(x, y, 144, 22), center(x - 19, y + 21, 177, 20));
    if (localTurn() && hot && !studio && ((release && drag >= 0) || (press && chosen >= 0)) &&
        game.target < 0) {
        if (best >= 0)
            send({Slot, held, k, best});
        else
            toast("Check the die requirement");
        press = false;
        drag = chosen = -1;
    }
}
void cardFrame(int col, float x, int art, string titleText) {
    R r = center(x, 728, 242, 296);
    auto color = array<Ink, 4>{rgb(0x3285cb), rgb(0x9253cc), rgb(0xd84d35), rgb(0x45a257)}[col];
    box(r, rgb(0xfff0c9), ink, 17, 5);
    box({r.x + 5, 585, 232, 286}, 0, rgb(0xbd8655), 13, 3);
    box(center(x, 609, 233, 51), color, rgb(0x241e38, 120), 12, 3);
    icon(art, x - 92, 609, 43);
    text(titleText, x, 608, 22, cream, 140, true);
}
void card(int col, int key) {
    float x = 496.5f + 261 * col;
    R r = center(x, 728, 242, 296);
    if (key < 0) {
        if(game.hero().form>=0) return;
        box(r, rgb(0x402630), rgb(0x75443b), 17);
        icon(8, x, 704, 87, 0, false, rgb(0xffffff, 95));
        text("Empty", x, 782, 23, peach);
        return;
    }
    if(key>=formBase && key<itemBase){
        cardFrame(col,x,shapeArt((key-formBase)/2),txt(petDef((key-formBase)/2)));
        line(x-101,752,x+101,752,rgb(0xcd955c));
        techniqueRow(key,x,652,false);techniqueRow(key+1,x,769,false);return;
    }
    bool item = key >= itemBase;
    int id = item ? key - itemBase : key / 2;
    auto &obj = item ? gear(id) : skill(id);
    int art = obj[item ? "art" : "Art"];
    cardFrame(col, x, art, txt(obj, item ? "name" : "Name"));
    prop(center(x, 608, 140, 34), obj, item ? "name" : "Name");
    if (!item) {
        line(x - 101, 752, x + 101, 752, rgb(0xcd955c));
        techniqueRow(key, x, 652, false);
        techniqueRow(key + 1, x, 769, false);
        return;
    }
    box(center(x, 681, 224, 92), col == 2 ? rgb(0xffbe84) : rgb(0xb5ed92), 0, 1);
    gearButton(obj, x - 83, 664);
    bool armor = !obj["Skill"].is_null() && !bonuses(obj).empty();
    icon(art, x, armor ? 670 : 681, armor ? 66 : 89);
    footprint(obj, x + 102, 645);
    if (armor)
        text(bonuses(obj), x, 713, 15, brown, 212);
    if (!obj["Skill"].is_null()) {
        techniqueRow(key, x, 756, true);
        return;
    }
    bool food = !obj["Use"].empty(), bank = obj["Bank"];
    auto &h = game.hero();
    text(bank   ? "Banked • " + str(h.bag[h.item(id)].stored) + " gold"
         : food ? "Consumable"
                : "Passive",
         x, 759, 23, rgb(0x813827), 213);
    gearText(desc(obj), x, food||bank?792:799, 17, brown, 218,food||bank?2:3);
    prop(center(x, 792, 217, 25), obj, "desc");
    if (bank || food) {
        if (button(center(x, 835, 178, 40), bank ? "Break bank" : "Use item", true,
                   localTurn() && game.target < 0, 18))
        {
            if(bank) send({BreakBank,id,game.actor});
            else startItem(id);
        }
    } else {
        auto &state=h.relics;
        string tag="Always active";
        string trait=obj.value("Trait","");
        if(trait=="Rage") tag=state.rage?"Rage active":"Waiting for hit";
        if(trait=="Prism") tag=state.prism?"Charged":"No charge";
        if(trait=="Chalice") tag="Drops  "+str(state.drops);
        if(trait=="Opening Pierce") tag=state.fired?"Spent":"Ready";
        if(trait=="Cinder") tag=state.sealed?"Spent":"Ready";
        if(trait=="Vault") tag=game.traits.vaulted?"Ready":"Advance to charge";
        if(trait=="Flask Saver" && h.pendingFlasks) tag=str(h.pendingFlasks)+" waiting for space";
        if(obj.value("EmptyFlask",false)) tag=str(h.bag[h.item(id)].stored)+" in stack";
        text(tag,x,851,17,rgb(0x80573b),212);
    }
}
void tray() {
    bodies.resize(game.dice.size());
    int n = game.dice.size();
    for (int i = 0; i < n; i++) {
        int v = game.dice[i];
        if (!v || (game.assigned(i) && !homes.count(i)))
            continue;
        auto &d = bodies[i];
        if (rollingTray::active() && game.loose(i))
            continue;
        P dest = rollingTray::rest(i, n);
        bool slot = homes.count(i);
        if (slot)
            dest = homes[i];
        if (drag == i)
            dest = mouse;
        {
            for (float left = dt; left > 0; left -= .007f) {
                float step = min(.007f, left);
                d.vel.x += ((dest.x - d.pos.x) * 1320 - 53 * d.vel.x) * step;
                d.vel.y += ((dest.y - d.pos.y) * 1320 - 53 * d.vel.y) * step;
                d.pos.x += d.vel.x * step;
                d.pos.y += d.vel.y * step;
            }
        }
        float s = slot ? 44 : drag == i ? 84 : rollingTray::normalSize(n);
        d.size += (s - d.size) * (1 - expf(-26 * dt));
        s = d.size;
        R rect = center(d.pos.x, d.pos.y, s, s);
        if (!studio && localTurn() && over(rect) && press) {
            press = false;
            if (slot)
                send({Undo, i});
            else if (game.target < 0) {
                origin = mouse;
                drag = i;
                sound("Pick up die");
            }
        }
        if(over(rect) && !bagOpen && !guide && drag<0 && game.target<0 && !studio){
            VS keys;
            if(game.burning(i))keys.push_back("Burn");
            if(i==game.rageIndex)keys.push_back("Rage die");
            if(game.borrowed(i))keys.push_back("Borrowed die");
            keywordTip(keys);
        }
        if (studio && !slot)
            option(rect, {"1", "2", "3", "4", "5", "6"}, [i](int a) { game.dice.at(i) = a + 1; });
        if (drag == i || chosen == i)
            box(center(d.pos.x, d.pos.y, s + 9, s + 9), rgb(0xffd959, 150), gold);
        Q q = QuaternionMultiply(QuaternionFromEuler(slot ? 0 : .18f + clamp(d.vel.y * .00022f, -.4f, .4f),
                                                     slot ? 0 : -.16f - clamp(d.vel.x * .00022f, -.4f, .4f),
                                                     slot    ? 0
                                                     : i % 2 ? .11f
                                                             : -.1f),
                                 faceRotation(v));
        combatDie(i,d.pos.x,d.pos.y,s,v,q);
        if(game.burning(i) && !slot && !game.assigned(i)){
            float y=d.pos.y+s*.53f;
            box(center(d.pos.x,y,49,20),rgb(0x631325),rgb(0xff9148),8,1.5f);
            text("-2 HP",d.pos.x,y,16,cream,44);
        }
    }
    if (release && drag >= 0) {
        chosen = (abs(mouse.x - origin.x) + abs(mouse.y - origin.y) < 6 && chosen != drag) ? drag : -1;
        drag = -1;
    }
}
int enemyArt(int kind, int slot, const J &tech) {
    static constexpr int art[4][4] = {{12,1,0,3},{18,0,18,0},{14,19,14,19},{3,12,1,0}};
    return friendly(tech) ? 2 : kind<4 ? art[kind][slot] : hasEffect(tech,"Burn")?14:hasEffect(tech,"Poison")?19:hasEffect(tech,"Damage")?0:11;
}
void drawBoard(int preview) {
    box({0, 475, 1440, 425}, rgb(0x55312d), 0, 0);
    for (int i = 0; i < 18; i++) {
        float y = 567 + 19*i;
        float span = min(95.f, 900-y);
        line(0, y, 1440*span/95, y+span, rgb(0x331c29, 65), 3);
    }
    box({0, 475, 1440, 87}, rgb(0x282437), rgb(0x998078), 0, 3);
    bool inspecting = preview >= 4;
    auto &h = inspecting ? game.u[preview] : game.hero();
    bool enemy = inspecting || game.phase == Enemy;
    int activeCard = inspecting ? -1 : game.enemyCard;
    int diceCount = inspecting ? monster(h.kind).value("Dice", 2) : int(game.dice.size());
    homes.clear();
    bool expanded = rollingTray::active();
    box({25, 580, 326, 296}, expanded ? rgb(0x34202a) : rgb(0x203b46), ink, 18, 5);
    if (enemy) {
        auto &list = monster(h.kind)["Techniques"];
        text("ENEMY TECHNIQUES", 720, 522, 53, rgb(0x680c21), 850, true);
        text("ENEMY TECHNIQUES", 720, 516, 53, rgb(0xff4943), 850, true);
        if (inspecting) {
            actorArt(h,188,685,158);
            text(h.name(), 188, 780, 23, cream, 292);
            float size = min(36.f, 254.f / max(1,diceCount));
            for (int j=0; j<diceCount; ++j)
                die(188+(j-(diceCount-1)*.5f)*size*1.13f, 829, size, 6);
        }
        for (int k=0; k<list.size(); ++k) {
            auto &t = list[k];
            float x = 496.5f + 261*k;
            bool active = activeCard == k;
            int art = enemyArt(h.kind,k,t);
            if (active) box(center(x,728,252,306),gold,0,20);
            cardFrame(k,x,friendly(t) ? 2 : 11, friendly(t) ? "Support" : "Attack");
            box(center(x,681,224,92), active ? gold : rgb(0xffbe84),0,1);
            icon(art,x,681,89);
            text(txt(t), x,756,21,brown, t.value("Uses",1)==1 && !studio ? 217 : 144);
            useMarker(t,x+93,756,inspecting ? 0 : game.casts(k));
            VI values;
            if (!inspecting && game.slots.count(k)) {
                const auto &row = game.slots.at(k);
                for (int j=0; j<row.size(); ++j) {
                    values.push_back(game.dice[row[j]]);
                    homes[row[j]] = {x+(j-(row.size()-1)*.5f)*57,840};
                }
            }
            techniqueText(t,
                    x-(studio ? 18 : 0),780,studio ? 172 : 222,
                    true,values,17,game.enemyFront(inspecting ? preview : game.actor,t),true);
            need(t,x,840,50);
            editTech(t,center(x,756,144,22),center(x-19,780,177,22));
            if (k < activeCard && !studio && values.empty())
                box(center(x,728,242,296),rgb(0x201528,100),0,17);
        }
        if (inspecting) return;
        tray();
        if (!studio)
            for (auto &[key, cue] : chains)
                if (valid(list, key) && game.slots.count(key))
                    for (int j = 0; j < cue.values.size(); ++j)
                        if (cue.values[j])
                            boundDie(homes.at(game.slots.at(key).at(j)).x,840,cue.values[j],now-cue.start);
        return;
    }
    circle(66, 517, 36, gold);
    circle(66, 517, 33, brown);
    actorArt(h,66,517,64);
    text(h.form>=0?txt(petDef(h.form))+" Form":h.name(), 237, 506, 26, cream, 261);
    text(game.awaitingRoll ? "Round "+str(game.round) : "Round " + str(game.round) + "  •  " + str(diceCount) + " dice", 230, 536, 18, peach);
    prop(center(237, 506, 260, 30), cls(h.kit.animal), "Name");
    string hint = game.awaitingRoll ? (opening::age()<opening::reveal ? "Rolling initiative" : h.name()+" goes next") : !localTurn()       ? h.name() + "’s turn"
                  : itemAim>=0 ? game.itemSide(itemAim)==1 ? "Choose an ally" : "Choose an enemy"
                  : game.first >= 0  ? "Choose second ally"
                  : game.target >= 0 ? friendly(technique(game.target)) ? "Choose an ally" : "Choose an enemy"
                  : h.status[0]      ? "Stunned • End turn to recover"
                                     : "Drag dice onto skill cards";
    int held=drag>=0?drag:chosen;
    burnPreview=game.burning(held)?2:0;
    if(game.target>=0 && game.slots.count(game.target))
        burnPreview=game.burnCost(game.slots.at(game.target));
    if (button({1247, 490, 157, 54}, "End Turn  »", true, localTurn()))
        send({End});
    if (!expanded && button({61, 808, 254, 48}, "Reroll    •    " + str(game.rerolls), false,
                            localTurn() && game.rerolls && game.target < 0 && rollAge() > 1))
        send({Reroll});
    VI cards = game.cards(game.actor);
    int pages = max(1, (int(cards.size()) - 1) / 2);
    page = clamp(page, 0, pages - 1);
    if (game.target >= 0) {
        int pos = indexOf(cards, game.target < itemBase ? game.target / 2 * 2 : game.target);
        if (pos >= 2)
            page = (pos - 2) / 2;
    }
    if (pages > 1) {
        R p = {1197, 87, 215, 39};
        if (button(p, "Gear & shared  " + str(page + 1) + "/" + str(pages) + "  »", false, game.target < 0,
                   17) ||
            mark(p))
            page = (page + 1) % pages;
    }
    for (int i = 0; i < 4; i++) {
        int idx = i < 2 ? i : page * 2 + i;
        card(i, valid(cards, idx) ? cards[idx] : -1);
    }
    tray();
    if(burnPreview && !game.awaitingRoll && !expanded){
        bool lethal=burnPreview>=h.hp;
        box(center(677,516,465,72),rgb(lethal?0x801128:0x531728),rgb(0xff994d),15,2);
        text("BURN   -"+str(burnPreview)+" HP on cast"+(lethal?"   /   LETHAL":""),677,502,25,rgb(0xffcc74),435);
        text(game.target>=0?hint+"  /  Click a die to undo":"Ignores Armor and Ward",677,531,18,cream,435);
    }else text("•    "+hint+"    •",677,518,22,gold);
}

void desk() {
    bool available = !game.awaitingRoll && game.phase == Battle && itemAim<0 && !studio && !bagOpen && !guide &&
                     !rollingTray::active() && drag < 0 && chosen < 0;
    if (hoveredFoe != lastTargetHover) lastTargetHover = -1;
    if (game.target >= 0) lastTargetHover = hoveredFoe;
    if (!available || game.target >= 0 || game.first >= 0 ||
        (previewFoe >= 4 && !game.u[previewFoe].hp)) {
        previewFoe = -1;
        boardFlip = 0;
    }
    if(hoveredFoe<0 && available && previewFoe>=4 && boardFlip>=.5f && over({360,566,1080,334})) hoveredFoe=previewFoe;
    bool inspect = available && game.target < 0 && game.first < 0 &&
                   hoveredFoe >= 4 && hoveredFoe != lastTargetHover;

    bool wasBack=boardFlip>=.5f;
    if(inspect) previewFoe=hoveredFoe;
    boardFlip = clamp(boardFlip + (inspect ? dt : -dt) / .285f, 0.f, 1.f);
    if (!inspect && press && mouse.y >= 475) boardFlip = 0;
    if(wasBack!=(boardFlip>=.5f)) sound(fx::pageTurn);
    if (boardFlip <= 0) {
        aimSource={};
        previewFoe = -1;
        if(itemAim>=0) press=false;
        drawBoard(-1);
        if(game.target>=0 && aimSource.x>0 && localTurn() && !guide && !bagOpen && !studio &&
           mouse.x>=0 && mouse.x<1440 && mouse.y>=0 && mouse.y<900)
            targetingArrow(aimSource,mouse,friendly(technique(game.target)));
        return;
    }
    // Rotate the complete sheet about its horizontal centre. Swap sides edge-on.
    float angle = PI * rollingTray::ease(boardFlip);
    float depth = sinf(angle), height = abs(cosf(angle));
    box({0,475,1440,425},rgb(0x191426),0,0);
    int first = dl->VtxBuffer.Size;
    bool down = press, up = release;
    press = release = false;
    bool reverse = boardFlip >= .5f;
    drawBoard(reverse ? previewFoe : -1);
    if (!reverse)
        miniPack();
    press = down;
    release = up;
    if (boardFlip >= 1) return;
    box({0,475,1440,425},rgb(0x21152b,int(110*depth)),0,0);
    for (int i=first; i<dl->VtxBuffer.Size; ++i) {
        auto &p=dl->VtxBuffer[i].pos;
        if (p.y < 450) continue;
        float y=p.y-687.5f;
        float perspective=1.f/(1.f+depth*(.09f+y*(boardFlip<.5f ? 1.f : -1.f)/2600.f));
        p.x=720+(p.x-720)*perspective;
        float curl = sinf(PI*p.x/1440.f)*depth;
        p.y=687.5f+y*height*perspective + curl*(reverse ? -17 : 17);
    }
    // The free corner folds over as the sheet turns.
    float fold = 86*depth;
    float right = 720 + 720/(1 + depth*(.09f-211.f/2600));
    float edge = 687.5f + (reverse ? 1 : -1)*211*height/(1 + depth*(.09f-211.f/2600));
    float direction = reverse ? -1.f : 1.f;
    edge += direction*(sinf(PI*right/1440.f)*depth*17+1);
    dl->AddTriangleFilled({right-fold,edge}, {right,edge+direction*fold*.75f},
                          {right-fold*.8f,edge+direction*fold*.92f},rgb(0xf5cf91,int(250*depth)));
}
