#pragma once
VI turnOrder(const Game &combat) {
    VI order{combat.actor};
    for (int id : combat.queue)
        if (combat.u[id].hp && id != combat.actor)
            order.push_back(id);
    return order;
}

float combatX(bool foe,int rank){
    float extra=min(margin,200.f);
    if(!foe)return 608-rank*(164+extra*.31f);
    return game.spawnedCount==4 ? 812+rank*(168+extra*.31f):897+rank*(201+extra*.45f);
}
namespace opening {
array<Toss,8> rolls;
constexpr float rolling=1.1f, linger=1.f;
float started=0, reveal=0;
constexpr float hold=.21f, travel=.78f, land=.23f;
float entry(int index){
    float at=rolling+linger+.07f;
    for(int i=0;i<index;++i) at+=.35f*powf(.79f,float(i));
    return at;
}
void start(){
    started=now;
    if(game.newRound)for(int id:turnOrder(game)) if(game.initiativeRolls[id]) rolls[id]=*game.initiativeRolls[id];
    reveal=game.newRound ? entry(int(game.queue.size()))+.30f : 0;
    previewUnit=hoveredUnit=-1;inspectOpen=false;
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
    float dest=combatX(foe,rank);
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
    static array<float,8> from{};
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
