#pragma once
#include "screens.hpp"
int hoveredUnit = -1, previewUnit = -1;
bool inspectOpen=false, inspectHint=false;
int peerDrag=-1;
P peerPoint{};
float boardFlip = 0;
int lastBurn=0;
float burnAt=-10;
int burnPreview=0;
void creature(int n,float x,float y,float size,float angle=0,Ink tint=0xffffffff,float stretch=1){
    if(auto it=sheets::enemies.find(n);it!=sheets::enemies.end()){sprite(it->second.first,it->second.second,center(x,y,size,size*stretch),angle,tint);return;}
    if(n>=30 && n<=35){cryptSprite(n-30,x,y,size,angle,tint,stretch);return;}
    sprite("beasts"+str(1+n/10),n%10,center(x,y,size,size*stretch),angle,tint,n==24);
}
void actorArt(const Unit &h,float x,float y,float size,float angle=0,Ink tint=0xffffffff,float stretch=1,
              HeroPose pose=HeroPose::Neutral){
    if(h.form>=0) creature(petDef(h.form)["Atlas"],x,y,size,angle,tint,stretch);
    else if(h.kind<0) portrait(h.kit.animal,x,y,size,angle,stretch,tint,false,pose);
    else if(monster(h.kind).contains("Atlas")) creature(monster(h.kind)["Atlas"],x,y,size,angle,tint,stretch);
    else icon(4+h.kind,x,y,size,angle,true,tint,stretch);
}
#include "initiative_ui.hpp"
void armorBadge(float x,float y,int value){
    float width=value>99?17:15;
    // Domed steel rim, recessed enamel and a reflected edge.
    auto plate=[&](float w,float h,Ink fill){
        dl->PathLineTo({x,y-h});
        dl->PathBezierCubicCurveTo({x+w*.42f,y-h*.78f},{x+w*.88f,y-h*.87f},{x+w,y-h*.69f});
        dl->PathBezierCubicCurveTo({x+w,y+h*.4f},{x+w*.91f,y+h*.6f},{x,y+h});
        dl->PathBezierCubicCurveTo({x-w*.91f,y+h*.6f},{x-w,y+h*.4f},{x-w,y-h*.69f});
        dl->PathBezierCubicCurveTo({x-w*.88f,y-h*.87f},{x-w*.42f,y-h*.78f},{x,y-h});
        dl->PathFillConvex(fill);
    };
    plate(width+1.8f,20,ink);
    plate(width,18,rgb(0x6387b7));
    dl->PushClipRect({x-21,y-21},{x+21,y+3},true);
    plate(width,18,rgb(0xe4f8ff));
    dl->PopClipRect();
    plate(width-2.6f,14.7f,rgb(0x14284b));
    plate(width-4,13,rgb(0x25569b));
    dl->AddTriangleFilled({x,y-12},{x+width-4,y-8},{x,y+12},rgb(0x3979c3));
    for(float sign:{-1.f,1.f})circle(x+sign*(width-1.6f),y-6,1.1f,rgb(0xffcb59));
    counter(str(value),x,y-1,18,value>99?24:19);
}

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
    bool oldInactive=exchange(inactiveSprite,i==6);
    sprite("status",i,center(x,cy,iconSize,height),pulse*(i==0?.12f:.045f),i==6?rgb(0xe4e5e9):0xffffffff);
    inactiveSprite=oldInactive;
    statusMotion(i,x,cy,iconSize,a);
    text(str(value),x,y+side*.022f,side*.51f,ink,side*.6f);
}
#include "battle_stage.hpp"
bool localTurn() { return !game.awaitingRoll && game.phase == Battle && lobby->mine(game.actor); }
struct DragDie {
    P pos{}, vel{};
    float size = 60;
};
vector<DragDie> bodies(16);
map<int, P> homes;
set<int> compactHomes;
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
int inspectPage=0;
int inspectedHero(){
    return boardFlip>=.5f && previewUnit>=0 && previewUnit<4 ? previewUnit : -1;
}
void techniqueRow(int k, float x, float y, bool item,bool tight=false) {
    int seat=inspectedHero();
    auto &t = game.activeTech(k,seat);
    auto &h = seat>=0?game.u[seat]:game.hero();
    auto parts = split(txt(t, "Rule"), '&');
    float slotX=tight?x-83:x,cy=tight?y+21:y+75;
    float side=tight && parts.size()>1?32:43;
    auto spot=[&](int j){
        float offset=j-(parts.size()-1)*.5f;
        return P{slotX+(tight?0:offset*57),cy+(tight?offset*(side+2):0)};
    };
    R area = tight?center(x,cy,224,74):center(x, y + 41, 231, 111);
    padUI::focus(area);
    bool hot = over(area) && !bagOpen && !guide, spent = seat<0 && game.spent(k);
    int held = drag >= 0 ? drag : chosen;
    int best = -1;
    float dist = 1000;
    VI values;
    auto found = seat>=0?game.slots.end():game.slots.find(k);
    for (int j = 0; j < parts.size(); j++) {
        int idx = found == game.slots.end() ? -1 : found->second[j];
        values.push_back(idx >= 0 ? game.dice[idx] : 0);
        auto p=spot(j);
        if(idx>=0){
            homes[idx]=p;
            if(tight && parts.size()>1)compactHomes.insert(idx);
        }
        float gap=tight?abs(p.y-mouse.y):abs(p.x-mouse.x);
        if(seat<0 && game.slotOK(held,k,j) && gap<dist){best=j;dist=gap;}
    }
    if (hot && best >= 0){
        values[best] = game.dice[held];
        burnPreview=(game.burning(held)?burnDamage():0)+(found==game.slots.end()?0:game.burnCost(found->second));
    }
    if ((hot || game.target == k) && !spent)
        box(area, game.target == k || best >= 0 ? rgb(0xffe68a) : rgb(0xffdfad), rgb(0xd59e60));
    bool marked = studio || (!spent && t.value("Uses", 1) != 1);
    int shape=formIcon(t);
    float tx=tight?x+(studio?12:25):x;
    if(shape>=0 && !tight) icon(shape,x-91,y,32);
    text(txt(t),tx,y,tight?20:21,spent?rgb(0xa58965):brown,tight?(marked?116:159):marked||shape>=0?140:217);
    useMarker(t,x+93,y,seat>=0?0:game.casts(k));
    techniqueText(t,tight?tx:x-(studio?18:0),y+21,tight?(studio?126:159):studio?172:222,true,values,tight?14:17,seat<0?game.front(k):indexOf(game.living(game.party),seat)<2?t.value("Front",0):0);
    if(game.target==k) aimSource={x+(friendly(t)?-97.f:97.f),y+20};
    if(studio || !spent)need(t,slotX,cy,side,tight);
    if (!studio && h.locks.count(k)) {
        auto &row = h.locks[k];
        int heldCount = count_if(row.begin(), row.end(), [](int v){ return v > 0; });
        auto cue = chains.find(k);
        float age = cue == chains.end() ? 1.f : now - cue->second.start;
        bool binding = seat<0 && age < .62f && found == game.slots.end();
        if (binding || spent) {
            int count = parts.size();
            for (int j = 0; j < count; ++j) {
                int index = int(row.size()) - count + j;
                if (valid(row, index) && row[index])
                    {
                        auto p=spot(j);int start=dl->VtxBuffer.Size;
                        boundDie(p.x,p.y,row[index],age);
                        if(tight && count>1)for(int v=start;v<dl->VtxBuffer.Size;++v){
                            auto &q=dl->VtxBuffer[v].pos;
                            q={p.x+(q.x-p.x)*.56f,p.y+(q.y-p.y)*.56f};
                        }
                    }
            }
        }
        if(tight){text(str(heldCount),x+99,cy+23,15,brown);if(spent)return;}else{
        if(!guide && !bagOpen && drag<0 && over(center(x+84,cy,46,37))) keywordTip({"Lock"});
        pad(x + 74, cy);
        text(str(heldCount), x + 94, cy, 18, brown);
        if (spent) return;
        }
    }
    if (spent && !studio) {
        text("Used", slotX, cy, 19, rgb(0x967955));
        return;
    }

    if(tight)editTech(t,center(x+9,y,135,20),center(tx,y+21,125,18));
    else editTech(t, center(x, y, 144, 22), center(x - 19, y + 21, 177, 20));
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
#include "enemy_icons.hpp"
void cardFrame(int col, float x, int art, string titleText) {
    R r = center(x, 728, 242, 296);
    auto color = array<Ink, 4>{rgb(0x3285cb), rgb(0x9253cc), rgb(0xd84d35), rgb(0x45a257)}[col];
    box(r,ink,0,17);
    box({r.x+4,r.y+4,r.w-8,r.h-8},rgb(0xbd8655),0,13);
    box({r.x+7,r.y+7,r.w-14,r.h-14},rgb(0xfff0c9),0,10);
    dl->AddRectFilled({r.x+4,r.y+4},{r.x+r.w-4,635},color,13,ImDrawFlags_RoundCornersTop);
    line(r.x+4,635,r.x+r.w-4,635,ink,2);
    enemyIcons::draw(art,x-92,609);
    text(titleText, x, 608, 22, cream, 140, true);
}
void card(int col, int key) {
    float x = 496.5f + 261 * col;
    R r = center(x, 728, 242, 296);
    if (key < 0) {
        if(game.u[inspectedHero()<0?game.actor:inspectedHero()].form>=0) return;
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
    if(!item && triple(obj)){
        for(int i=0;i<3;i++){
            if(i)line(x-101,636+i*77,x+101,636+i*77,rgb(0xcd955c));
            techniqueRow(i==2?thirdBase+id:key+i,x,653+i*77,false,true);
        }
        return;
    }
    if (!item) {
        line(x - 101, 752, x + 101, 752, rgb(0xcd955c));
        techniqueRow(key, x, 652, false);
        techniqueRow(key + 1, x, 769, false);
        return;
    }
    gearButton(obj,x-83,658);
    footprint(obj,x+105,645);
    if (!obj["Skill"].is_null()) {
        string passive=skillPassive(obj);
        techniqueRow(key,x,passive.empty()?710:698,true);
        if(!passive.empty())text(passive,x,840,17,brown,211);
        return;
    }
    bool food = !obj["Use"].empty(), bank = obj["Bank"];
    auto &h = inspectedHero()<0?game.hero():game.u[inspectedHero()];
    text(bank   ? "Banked • " + str(h.bag[h.item(id)].stored) + " gold"
         : food ? "Consumable"
                : "Passive",
         x, 697, 23, rgb(0x813827), 213);
    gearText(desc(obj), x, 754, 18, brown, 212,4);
    prop(center(x, 754, 217, 76), obj, "desc");
    if ((bank || food) && inspectedHero()>=0) return;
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
        if(trait=="Front Pierce") tag=game.frontmost(inspectedHero()<0?game.actor:inspectedHero())?"Front rank active":"Move to front rank";
        if(trait=="Rage") tag=state.rage?"Rage active":"Waiting for hit";
        if(trait=="Prism") tag=state.prism?"Charged":"No charge";
        if(trait=="Chalice") tag="Drops  "+str(state.drops);
        if(trait=="Opening Pierce") tag=state.fired?"Spent":"Ready";
        if(trait=="Cinder") tag=state.sealed?"Spent":"Ready";
        if(trait=="Vault") tag=game.traits.vaulted?"Ready":"Advance to charge";
        if(trait=="Flask Saver" && h.pendingFlasks) tag=str(h.pendingFlasks)+" waiting for space";
        if(obj.value("EmptyFlask",false)) tag=str(h.bag[h.item(id)].stored)+" in stack";
        text(tag,x,834,17,rgb(0x80573b),212);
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
        if (drag == i) dest = mouse;
        else if(peerDrag==i) dest=peerPoint;
        {
            for (float left = dt; left > 0; left -= .007f) {
                float step = min(.007f, left);
                d.vel.x += ((dest.x - d.pos.x) * 1320 - 53 * d.vel.x) * step;
                d.vel.y += ((dest.y - d.pos.y) * 1320 - 53 * d.vel.y) * step;
                d.pos.x += d.vel.x * step;
                d.pos.y += d.vel.y * step;
            }
        }
        float s = slot ? (compactHomes.count(i)?29:44) : (drag == i || peerDrag==i) ? 84 : rollingTray::normalSize(n);
        d.size += (s - d.size) * (1 - expf(-26 * dt));
        s = d.size;
        R rect = center(d.pos.x, d.pos.y, s, s);
        if(drag!=i)padUI::focus(rect);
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
void drawBoard(int preview) {
    box({-margin,475,1440+2*margin,425+padY}, rgb(0x55312d), 0, 0);
    for (int i = 0; i < 18; i++) {
        float y = 567 + 19*i;
        float span = min(95.f, 900-y);
        line(0, y, 1440*span/95, y+span, rgb(0x331c29, 65), 3);
    }
    box({-margin,475,1440+2*margin,87}, rgb(0x282437), rgb(0x998078), 0, 3);
    bool inspecting = preview >= 0;
    auto &h = inspecting ? game.u[preview] : game.hero();
    bool enemy = preview>=4 || (!inspecting && game.phase == Enemy);
    constexpr float enemySlotY=796;
    int activeCard = inspecting ? -1 : game.enemyCard;
    int diceCount = preview>=4 ? monster(h.kind).value("Dice", 2) : int(game.dice.size());
    homes.clear();compactHomes.clear();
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
            constexpr float nameY=608, effectY=707;
            if (active) box(center(x,728,252,306),gold,0,20);
            cardFrame(k,x,enemyIcons::select(t),txt(t));

            useMarker(t,x+93,nameY,inspecting ? 0 : game.casts(k));
            VI values;
            if (!inspecting && game.slots.count(k)) {
                const auto &row = game.slots.at(k);
                for (int j=0; j<row.size(); ++j) {
                    values.push_back(game.dice[row[j]]);
                    homes[row[j]] = {x+(j-(row.size()-1)*.5f)*57,enemySlotY};
                }
            }
            techniqueText(t,
                    x-(studio ? 18 : 0),effectY,studio ? 172 : 222,
                    true,values,25,game.enemyFront(inspecting ? preview : game.actor,t),true);
            need(t,x,enemySlotY,50);
            editTech(t,center(x,nameY,144,22),center(x-19,effectY,177,28));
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
                            boundDie(homes.at(game.slots.at(key).at(j)).x,enemySlotY,cue.values[j],now-cue.start);
        return;
    }
    if(inspecting){
        text(h.name(),720,516,36,gold,760,true);
        actorArt(h,188,709,187);
        text("Click to return",188,831,22,cream);
        auto cards=game.cards(preview);
        for(int i=0;i<4;++i){
            int idx=i<2?i:inspectPage*2+i;
            card(i,valid(cards,idx)?cards[idx]:-1);
        }
        if(cards.size()>4){
            for(int d:{-1,1}) button(center(1149+d*105,522,60,38),d<0?"<":">",false,true,23);
            text(str(inspectPage+1)+" / "+str((cards.size()-1)/2),1149,522,20,cream);
        }
        return;
    }

    circle(606,517,36,gold);
    circle(606,517,33,brown);
    actorArt(h,606,517,64);
    text(h.form>=0?txt(petDef(h.form))+" Form":h.name(),774,505,26,cream,250);
    text(game.awaitingRoll ? "Round "+str(game.round) : "Round "+str(game.round)+"  \u2022  "+str(diceCount)+(diceCount==1?" die":" dice"),774,535,18,peach);
    prop(center(774,505,250,30),cls(h.kit.animal),"Name");
    string hint = game.awaitingRoll ? (opening::age()<opening::reveal ? "Rolling initiative" : h.name()+" goes next") : !localTurn()       ? h.name() + "’s turn"
                  : itemAim>=0 ? game.itemSide(itemAim)==1 ? "Choose an ally" : "Choose an enemy"
                  : game.first >= 0  ? "Choose second ally"
                  : game.target >= 0 ? friendly(game.activeTech(game.target)) ? "Choose an ally" : "Choose an enemy"
                  : h.status[0]      ? "Stunned • End turn to recover"
                                     : "";
    int held=drag>=0?drag:chosen;
    burnPreview=game.burning(held)?burnDamage():0;
    if(game.target>=0 && game.slots.count(game.target))
        burnPreview=game.burnCost(game.slots.at(game.target));
    if(padUI::active && localTurn() && !studio && !guide && !bagOpen && !expanded){
        bool sony=padUI::dev[padUI::active].ps();
        if(hint.empty() && !burnPreview){
            padUI::glyph(93,518,0,sony);
            text(held>=0?"Slot die":"Select / drag",177,518,19,cream,127);
            padUI::glyph(275,518,1,sony);
            text("Back",326,518,19,cream);
            padUI::glyph(389,518,3,sony);
            text("Pack",437,518,19,cream);
        }
        if(game.target<0 && itemAim<0 && held<0)text(sony?"Hold R2":"Hold RT",1325,559,16,gold);
    }
    if (button({1247, 490, 157, 54}, "End Turn  »", true, localTurn()))
        send({End});
    if (!expanded && button({61, 808, 254, 48}, "Reroll    •    " + str(game.rerolls), false,
                            localTurn() && game.rerolls && game.target < 0 && rollAge() > 1))
        send({Reroll});
    VI cards = game.cards(game.actor);
    int pages = max(1, (int(cards.size()) - 1) / 2);
    page = clamp(page, 0, pages - 1);
    if (game.target >= 0) {
        int pos = indexOf(cards, cardKey(game.target));
        if (pos >= 2)
            page = (pos - 2) / 2;
    }
    if(pages>1 && !guide && !bagOpen && game.target<0 && !studio)page=(page+padUI::pageStep+pages)%pages;
    if (pages > 1) {
        for(int d:{-1,1})
            if(button(center(1149+d*105,570,60,27),d<0?"<":">",false,game.target<0,21))
                page=(page+d+pages)%pages;
        text(str(page+1)+" / "+str(pages),1149,570,16,gold);
    }
    for (int i = 0; i < 4; i++) {
        int idx = i < 2 ? i : page * 2 + i;
        card(i, valid(cards, idx) ? cards[idx] : -1);
    }
    tray();
    if(burnPreview && !game.awaitingRoll && !expanded){
        bool lethal=burnPreview>=h.hp;
        box(center(283,516,450,72),rgb(lethal?0x801128:0x531728),rgb(0xff994d),15,2);
        text("BURN   -"+str(burnPreview)+" HP on cast"+(lethal?"   /   LETHAL":""),283,502,25,rgb(0xffcc74),430);
        text(game.target>=0?hint+"  /  Click a die to undo":"Ignores Armor and Ward",283,531,18,cream,430);
    }else if(!hint.empty()) text(hint,283,518,22,gold,440);
}

void desk() {
    bool available = !game.awaitingRoll && (game.phase == Battle || game.phase == Enemy) && itemAim<0 && !studio && !bagOpen && !guide &&
                     !rollingTray::active() && drag < 0 && chosen < 0;
    bool inspectable=available && game.target<0 && game.first<0;
    if(!inspectable || previewUnit<0 || previewUnit==game.actor || !game.u[previewUnit].hp){
        inspectOpen=false;previewUnit=-1;boardFlip=0;
    }
    inspectHint=inspectable && hoveredUnit>=0;
    if(inspectOpen && boardFlip==1 && inspectedHero()>=0 && (press || padUI::pageStep)){
        int pages=(int(game.cards(previewUnit).size())-1)/2;
        if(pages>1) for(int d:{-1,1})
            if(padUI::pageStep==d || click(center(1149+d*105,522,60,38))) inspectPage=(inspectPage+d+pages)%pages;
    }
    if(press && inspectHint){
        inspectOpen=previewUnit!=hoveredUnit || !inspectOpen;
        previewUnit=hoveredUnit;inspectPage=0;
        press=false;
    }else if(inspectOpen && (press || rightPress)){
        inspectOpen=false;
        if(mouse.y>=475)press=false;
    }
    bool inspect=inspectOpen;
    bool wasBack=boardFlip>=.5f;
    boardFlip = clamp(boardFlip + (inspect ? dt : -dt) / .342f, 0.f, 1.f);
    if (!inspect && press && mouse.y >= 475) boardFlip = 0;
    if(wasBack!=(boardFlip>=.5f)) sound(fx::pageTurn);
    if (boardFlip <= 0) {
        aimSource={};
        previewUnit = -1;
        if(itemAim>=0) press=false;
        drawBoard(-1);
        if(game.target>=0 && aimSource.x>0 && localTurn() && !guide && !bagOpen && !studio &&
           mouse.x>=0 && mouse.x<1440 && mouse.y>=0 && mouse.y<900)
            targetingArrow(aimSource,mouse,friendly(game.activeTech(game.target)));
        return;
    }
    // Rotate the complete sheet about its horizontal centre. Swap sides edge-on.
    float angle = PI * rollingTray::ease(boardFlip);
    float depth = sinf(angle), height = abs(cosf(angle));
    box({-margin,475,1440+2*margin,425+padY},rgb(0x191426),0,0);
    int first = dl->VtxBuffer.Size;
    bool down = press, up = release;
    press = release = false;
    bool reverse = boardFlip >= .5f;
    drawBoard(reverse ? previewUnit : -1);
    if (!reverse && game.phase==Battle)
        miniPack();
    press = down;
    release = up;
    if (boardFlip >= 1) return;
    box({-margin,475,1440+2*margin,425+padY},rgb(0x21152b,int(110*depth)),0,0);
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
    float lift=sqrtf(max(0.f,depth));
    float fold = 148*lift;
    float right = 720 + (720+margin)/(1 + depth*(.09f-211.f/2600));
    float edge = 687.5f + (reverse ? 1 : -1)*211*height/(1 + depth*(.09f-211.f/2600));
    float direction = reverse ? -1.f : 1.f;
    edge += direction*(sinf(PI*right/1440.f)*depth*17+1);
    float inset=fold*.79f;
    float sideX=720+(720+margin)/(1+depth*(.09f+(-211.f+inset)/2600));
    P a{right-fold,edge}, b{sideX,edge+direction*inset*height};
    P tip{right-fold*.86f,edge+direction*fold*.96f};
    dl->AddTriangleFilled(a,b,{tip.x-9*lift,tip.y+direction*13*lift},rgb(0x160c23,int(150*lift)));
    dl->AddTriangleFilled(a,b,tip,rgb(0xf5c177,int(255*lift)));
    dl->AddTriangleFilled(a,{right-fold*.32f,edge+direction*fold*.54f},tip,rgb(0xffe6ad,int(255*lift)));
    dl->AddTriangle(a,b,tip,rgb(0x523047,int(240*lift)),3);
    line(a.x,a.y,b.x,b.y,rgb(0xfff1c9,int(255*lift)),3);
}
