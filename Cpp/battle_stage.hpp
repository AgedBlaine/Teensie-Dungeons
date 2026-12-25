#pragma once
void timeline(){
    box({501, 26, 438, 53}, rgb(0x0c0d1e, 216), rgb(0x3b374c), 26);
    float gap=360.f/bossLeg(game.floor);
    for(int i=0;i<=bossLeg(game.floor);++i){
        float x=540+i*gap;
        if(i)for(float dx=24;dx<gap-18;dx+=8)circle(x-dx,53,2,rgb(0xa29793));
        bool on = game.leg == i;
        circle(x, 53, on ? 24 : 19, on ? gold : rgb(0x71657e));
        circle(x, 53, on ? 21 : 17, on ? rgb(0xad5a27) : i < game.leg ? rgb(0x418061) : rgb(0x302b42));
        if (i == bossLeg(game.floor) || on)
            icon(i == bossLeg(game.floor) ? 10 : 11, x, 53, on ? 46 : 35);
        else
            text(i < game.leg ? "•" : "?", x, 52, 24);
    }
}
void settingsCog(){
    R cog=center((1370+margin),53,52,49);
    box(cog,over(cog)?rgb(0x62516a):rgb(0x30283e),rgb(0x85758b),12);
    for(int j=0;j<8;++j) {
        float a=j*PI/4;
        line((1370+margin)+10*cosf(a),53+10*sinf(a),(1370+margin)+17*cosf(a),53+17*sinf(a),cream,6);
    }
    circle((1370+margin),53,13,cream); circle((1370+margin),53,6,ink);
    if(click(cog)) guide=true;
}
#include "combat_fx.hpp"
void stage() {
    hoveredUnit = -1;
    image(floorScene(), {-margin,-padY,1440+2*margin,476+padY});
    dl->AddRectFilledMultiColor({0, 0}, {1440, 115}, rgb(0x070517, 155), rgb(0x070517, 155), 0, 0);
    auto &level=floorDef(game.floor);
    auto &preset=dataSet.at("Presentation").at("Weather").at(txt(level,"Weather"));
    auto weather=txt(preset,"Type");
    int count=preset.at("Count"),color=preset.value("Color",0xffffff);
    float speed=preset.value("Speed",.32f);
    if(weather=="Snow"){
        for(int i=0;i<count;++i){
            float t=fmodf(now*(speed+.018f*(i%4))+i*.391f,1.f);
            float x=-margin+(1440+2*margin)*fmodf(i*.618f,1.f)+15*sinf(i+5*t);
            circle(x,420*t,1+.5f*(i%3),rgb(color,int(160*sinf(t*PI))));
        }
        for(float side:preset.at("Braziers"))for(int i=0;i<12;++i){
            float t=fmodf(i*.713f+now*.56f,1.f);
            float x=-margin+side*(1440+2*margin)+19*sinf(i*47+4*t);
            circle(x,-padY+.32f*(476+padY)-112*t,1+i%3,rgb(0xbdffff,int(220*sinf(t*PI))));
        }
    }else if(weather=="Rain"){
        for(int i=0;i<count;++i){
            float t=fmodf(now*speed+i*.391f,1.f);
            float x=(i*373)%1420,y=65+322*t*t;
            if(t<.97f)line(x,y,x,y+11*t,rgb(color,132),1.6f);
            else dl->AddEllipse({x,378},{6+320*(t-.97f),3},rgb(0xa6e8ff,int(3700*(1-t))));
        }
    }else if(weather!="None") for (int i = 0; i < count; i++) {
        float p = fmodf(i * .733f + now * speed, 1.f);
        circle((i % 2 == 0 ? 256 : 1172) + sinf(i * 37 + p * 4) * 61, 320 - i % 4 * 55 - 115 * p, 1 + i % 3,
               rgb(color, int(188 * sinf(p * PI))));
    }
    float left=25-margin;
    auto heading=[&](string label,float y,float size,Ink color){
        auto &labels=dataSet["Labels"];
        auto display=labels.contains(label)?labels.at(label).get<string>():label;
        float width=min(340.f,title->CalcTextSizeA(size,10000,0,display.c_str()).x);
        text(label,left+width/2,y,size,color,340,true);
    };
    heading("FLOOR "+str(game.floor),34,17,gold);
    heading(txt(level),61,28,cream);
    prop({left,46,300,31},level,"Name");
    bool showing=game.awaitingRoll && game.newRound && opening::age()<opening::reveal;
    if(previewUnit>=4 && !has(game.foes,previewUnit)){boardFlip=0;previewUnit=-1;}
    int inspected = showing && opening::age()<opening::entry(0)?-1:turnCarousel();
    string tip = "";
    float tx = 0;
    for (int id = 0; id < 8; id++) {
        if(id>=4 && !has(game.foes,id)) continue;
        bool foe = id >= 4;
        auto &h = game.u[id];
        int rank = indexOf(foe ? game.foes : game.party, id);
        float x = combatX(foe,rank);
        bool active = id == game.actor && opening::progress()>=1;
        bool targeting=game.phase==Battle && (game.target>=0||itemAim>=0);
        bool validAim=targeting && (itemAim>=0?game.validItemTarget(itemAim,id):game.validTarget(id));
        bool can=validAim && lobby->mine(game.actor);
        R area = center(x, 279, 158, 251);
        if(!targeting && id!=game.actor)padUI::focus(area);
        if (can && click(area)){
            if(itemAim>=0){send({Use,itemAim,game.actor,id});itemAim=-1;}
            else send({Cast,id});
        }
        if (over(area) || inspected == id) {
            if (id!=game.actor && h.hp) hoveredUnit = id;
            tx = x;
            tip = h.name() + "\nInitiative " + str(h.init);
        }
        if(h.hp && (targeting ? can && (over(area)||inspected==id) : hoveredUnit==id) && !bagOpen && !guide){
            Ink border=targeting?(foe?rgb(0xff534e):rgb(0x58ee90)):gold;
            R frame=center(x,269,foe && game.spawnedCount<4?194:161,224);
            box(frame,(border & 0xffffffu) | (23u<<24),rgb(0x2d1b18,215),20,8);
            box(frame,0,border,20,4);
        }
        dl->AddEllipseFilled({x, 362}, {80, 16}, rgb(0x060312, 175));
        if (active || can || inspected == id) {
            Ink glow = can ? foe ? peach : mint : gold;
            dl->AddEllipse({x, 362}, {84 + 3 * sinf(5 * now), 17}, glow, 0, 48, 3);
        }
        float lunge=combatFx::acting(id)?sinf((now-hitAt)*PI/animation().value("AttackSeconds",.42f)):0;
        auto cue=combatFx::impactCue(id);
        float hit=combatFx::recoil(cue);
        bool boss=foe && h.kind==level.at("Boss");
        float size = (foe ? game.spawnedCount==4?158:boss?level.value("BossSize",179):179 : 167) * (!h.hp ? .65f : can && over(area) ? 1.09f : 1.f);
        float stretch = 1 + .025f * sinf(now * 3 + id * 2.3f) + .09f * lunge;
        float ax = x + (foe ? -1 : 1) * lunge * animation().value("Lunge",63.f) + hit * (foe?1:-1)*animation().value("Recoil",26.f), ay = 369 - size * .5f * stretch - 35 * lunge - 15*fabsf(hit);
        if(boss && level.value("Hover",false))ay-=12+6*sinf(now*2.6f);
        float angle = .015f * sinf(now * 3 + id) + hit * .23f + (foe ? -1 : 1) * .15f * lunge;
        Ink tint = !h.hp ? rgb(0x9783a1, 130) : fabsf(hit)>.45f ? rgb(0xff947a) : 0xffffffff;
        inactiveSprite=targeting && !validAim;
        int view=boardFlip>=.5f?previewUnit:game.phase==Enemy?game.actor:-1;
        if(view>=4 && !targeting){
            auto &list=monster(game.u[view].kind)["Techniques"];
            for(int k=0;k<list.size();++k) if(over(center(496.5f+261*k,728,242,296))){
                auto &t=list[k];
                bool self=all_of(t["Effects"].begin(),t["Effects"].end(),[](auto &e){return e["Target"]=="Self";});
                inactiveSprite=self?id!=view:friendly(t)?!foe:foe||!inRange(t,indexOf(game.living(game.party),id));
            }
        }
        if(inactiveSprite) tint=rgb(0xc4c4cf,184);
        actorArt(h,ax,ay,size,angle,h.hidden()?rgb(0xbdb0fc,55):tint,stretch,
                 combatFx::pose(id,cue));
        inactiveSprite=false;
        int badges=0;
        for(int j=0;j<conditions.size();++j)if(h.hp && h.level(j) && statusCatalog.entries[j].display=="Badge"){
            float bx=x-55+badges++*40;
            icon(statusCatalog.entries[j].icon,bx,336,41);
            text(str(h.level(j)),bx+14,350,18,cream,30,true);
            if(!guide && !bagOpen && over(center(bx,336,46,46)))keywordTip({conditions[j]},h.level(j));
        }
        if (h.cover && h.hp) {
            if(petDef(h.pet).value("Decoy",false)){
                float dy=4*sinf(now*3);
                actorArt(h,x+51,323+dy,87,0,rgb(0xb998ff,195));
                circle(x+26,302+dy,3,rgb(0xf8ddff));
                circle(x+78,317-dy,2,rgb(0xd0bcff));
            }
            else if(petDef(h.pet).contains("Art")) icon(petDef(h.pet)["Art"],x+51,328,80);
            else if(petDef(h.pet).contains("Atlas")) creature(petDef(h.pet)["Atlas"],x+51,328,87);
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
            armorBadge(armorX,400,h.armor);
            R steel=center(armorX,399,30,32);
            if(tips && over(steel)) keywordTip({"Armor"},h.armor);
            field(steel,str(h.armor),[id](string v){game.u[id].armor=clamp(stoi(v),0,999);});
        }
        if(showWard){
            R rune=center(x+facing*64,400,34,38);
            wardBadge(rune.cx(),rune.cy(),h.ward);
            if(tips && over(rune)) keywordTip({"Ward"},h.ward);
            field(rune,str(h.ward),[id](string v){int n=clamp(stoi(v),0,999);game.u[id].clearWard();game.u[id].grantWard(id,n);});
        }
        field(center(hpX,400,both?78:94,26), str(h.hp), [id](string v) {
            auto &h = game.u[id];
            h.hp = clamp(stoi(v), 1, h.maximum);
        });
        auto visible=[&](int i){return h.level(i)>0 && statusCatalog.entries[i].display=="Counter";};
        int count=0,j=0;
        for(int i=0;i<conditions.size();++i)count+=visible(i);
        float side = min(46.f, 156.f / max(count, 1));
        for (int i = 0; i < conditions.size(); i++)
            if (visible(i) && h.hp) {
                float pos = x + (j++ - (count - 1) * .5f) * side;
                R r = center(pos, 445, side, side);
                statusDie(i,h.level(i),pos,445,side,now+id*.31f+i*.47f);
                if (over(r)) {
                    if(!guide && !bagOpen && drag<0) keywordTip({conditions[i]},h.level(i));
                }
            }
        if(game.burnActor==id && now>=burnAt && now-burnAt<1.1f){
            float top=334-60*(now-burnAt);
            box(center(x,top,113,33),rgb(0x571528),rgb(0xff9637),10);
            text(game.burnLabel+"  -"+str(game.burnPaid)+" HP",x,top,20,cream,104);
        }
    }
    combatFx::draw();
    if(showing){
        float t=clamp(opening::age()/opening::rolling,0.f,1.f);
        int index=0;
        for(int id:turnOrder(game)){
            if(opening::entrance(index++)>0)continue;
            auto &h=game.u[id];auto &roll=opening::rolls[id];int f=int(t*144);
            float x=combatX(id>=4,indexOf(id>=4?game.foes:game.party,id));
            die(x,154-42*roll.lift[f],58,roll.face,roll.frames[f],false,id>=4?DieHue::Ivory:classHue(h.kit.animal,h.form));
            if(t>=1 && h.init>roll.face)text("+"+str(h.init-roll.face),x+43,151,23,gold,39,true);
        }
    } else if(!game.awaitingRoll || opening::age()>=opening::reveal) opening::arrow();
    if (!tip.empty()) {
        tx = tx < 720 ? 1197.f : 243.f;
        box(center(tx, 114, 305, 54), ink, rgb(0x876977));
        text(tip.substr(0,tip.find('\n')),tx,103,20,gold,286);
        text(tip.substr(tip.find('\n')+1),tx,125,17,cream,286);
    }
}
