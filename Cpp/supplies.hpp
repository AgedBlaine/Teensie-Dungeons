#pragma once
namespace supplies {
float entered=0, restAt=-1, pressedAt=0;
int source=-1, amount=0, selected=-1, selectedSeat=-1;
Piece held{-1};
int pops=0,initial=0;
bool carrying=false;
void clearHand(){ source=-1; carrying=false; amount=0; }
void start(){
    clearHand();
    entered=now; pops=0;initial=int(game.chest.bag.size()); restAt=-1; selected=selectedSeat=-1;
}
Unit &owner(int i){return i==4 ? game.chest : game.u[i];}
R grid(int i){
    if(i==4) return center(926,226,240,240);
    return center(195+i*350,609,262,262);
}
R tile(int seat, Piece p){
    auto g=grid(seat);
    float s=g.w/owner(seat).size();
    if(p.worn()) return center(g.x+g.w-7,438,38,38);
    return {g.x+p.x*s+2,g.y+p.y*s+2,p.w()*s-4,p.h()*s-4};
}
void drawPiece(Piece p,R r,bool highlight){
    box(r,highlight ? rgb(0x65527a):rgb(0x41384e),highlight ? gold:rgb(0x94715b),9,2);
    inventoryArt(p,r,p.r*PI/2);
    if(coin(p.id)||gear(p.id).value("EmptyFlask",false)) text(str(p.stored),r.cx(),r.cy()+r.h*.21f,21,cream,r.w,true);
}
void campfire(){
    image("hall",{0,-73,1440,485});
    dl->AddRectFilledMultiColor({0,0},{1440,413},rgb(0x100d23,180),rgb(0x100d23,180),rgb(0x100d23,40),rgb(0x100d23,40));
    for(int i=0;i<12;++i) circle(720,282,265-i*18,rgb(0xff8121,10));
    for(int i=0;i<4;++i){
        float x=266+i*236+(i>=2?200:0),y=(i==0||i==3)?279:222;
        auto &h=game.u[i];
        dl->AddEllipseFilled({x,y+77},{80,15},rgb(0,135));
        portrait(h.kit.animal,x,y,164,.027f*sinf(now*2+i),1+.025f*sinf(now*3+i),0xffffffff,i>=2);
        if(source>=0 && release && over(center(x,y,178,182)) && !held.worn()){
            int id=coin(held.id)?h.newPile():held.id;
            auto p=id<0?optional<Piece>{}:h.fit(id);
            if(coin(held.id)) for(auto q:h.bag)
                if(coin(q.id)&&q.stored+amount<=10){p=q;break;}
            if(p) send({Give,held.id,source,i,p->x,p->y,p->r,amount});
            else toast("No room in that pack");
            clearHand();
        }
    }
    for(int i=0;i<12;++i) {
        float a=i*PI/6;
        circle(720+86*cosf(a),340+22*sinf(a),16,ink);
        circle(720+86*cosf(a),337+22*sinf(a),13,rgb(0x716071));
    }
    for(int sign:{-1,1}) {
        line(654,332-sign*18,786,332+sign*18,ink,27);
        line(654,332-sign*18,786,332+sign*18,rgb(0x97442a),19);
    }
    for(int i=-1;i<=1;++i){
        float h=(i==0?153:94)+9*sinf(now*9+i);
        image("fire",center(720+38*i,336-h/2,h*.83f,h),{0,0},{1,1},.1f*sinf(6*now+i)+i*.17f);
    }
    for(int j=0;j<22;++j) {
        float t=fmodf(now*.53f+j*.191f,1.f);
        circle(720+52*sinf(j*37+t*4),269-t*167,1+j%3,rgb(0xffbd50,int(225*(1-t))));
    }
    text("Campfire",720,50,43,gold,500,true);
    text("Rest to recover "+str(dungeon()["CampHeal"])+"% HP and unlock all dice",720,99,21,cream,650,true);
}
void treasure(float age) {
    if(!pops && age>=.13f){sound(fx::openChest);pops++;}
    while(pops && pops<=initial && age>=.86f+(pops-1)*.16f){sound(fx::lootPop);++pops;}
    float p=clamp((age-.13f)/.55f,0.f,1.f);
    p=1-powf(1-p,3);
    text("Victory spoils",720,44,42,gold,600,true);
    float x=526+5*sinf(age*54)*(1-p);
    dl->AddEllipseFilled({526,339},{176,24},rgb(0,124));
    float top=199-62*p;
    box(center(x,199,239,74),rgb(0x642934),brown,13,5);
    for(int d:{-1,1}) box(center(x+d*98,193,18,69),rgb(0xe6a445),brown,4,3);
    box(center(x,top,263,75),rgb(0x823a21),ink,19,6);
    box(center(x,top,242,56),rgb(0x582033),gold,13,5);
    for(int j=0;j<16;++j) circle(x,214,145-j*7,rgb(0xffae28,int(14*p)));
    for(int j=0;j<21;++j) {
        float t=fmodf(age*.81f+j*.23f,1.f);
        circle(x+123*sinf(j*11.f),234-t*149,2+j%4,rgb(0xffe283,int(p*240*(1-t))));
    }
    box(center(x,272,263,132),rgb(0xa44721),ink,13,6);
    for(int j=0;j<3;++j) box(center(x,238+j*37,246,31),rgb(0xc36a2f),brown,5);
    for(int d:{-1,1}) {
        box(center(x+d*96,274,26,128),rgb(0xe49837),brown,6,3);
        for(int z:{-1,1}) circle(x+d*96,275+z*40,5,brown);
    }
    box(center(x,218,268,24),gold,brown,6,3);
    box(center(x,241,54,58),gold,brown,9,4);
    pad(x,241);
    text("Take loot or leave gear behind in the chest",720,380,22,cream);
}
void shop() {
    bogrin(274,52,87);
    text("Bogrin’s trading post",720,47,38,gold,550);
    int price=game.shopCost(dungeon()["StewCost"]);
    if(button(center(1190,49,250,44),"Party stew  •  "+str(price),false,
              game.u[packSeat].funds()>=price && game.needsStew(),18)) send({Stew,-1,packSeat});
    prop(center(1190,49,250,44),dungeon(),"StewCost");
    for(int j=0;j<game.stock.size();++j) {
        int id=game.stock[j];
        float x=269+j%3*451, y=157+j/3*151;
        box(center(x,y,433,139),rgb(0x302940),rgb(0x9b7558),14,3);
        if(id<0){text("Sold",x,y,21,peach);continue;}
        auto &g=gear(id);
        icon(g["art"],x-155,y,76);
        footprint(g,x+205,y-59,13);
        text(txt(g,"name"),x+20,y-43,23,gold,227);
        prop(center(x+20,y-43,225,23),g,"name");
        auto &t=g["Skill"];
        if(t.is_null()){
            gearText(desc(g),x+26,y-8,17,cream,289);
            prop(center(x+26,y-9,280,21),g,"desc");
        } else {
            need(t,x-75,y,29);
            text(txt(t),x+49,y-22,17,cream,170);
            techniqueText(t,x+49,y-4,163,false,{},15);
            editTech(t,center(x+49,y-22,165,20),center(x+49,y-4,160,18));
            if(studio)useMarker(t,x+175,y-17);
        }
        int cost=game.shopCost(g["Price"]);
        auto buyer=game.u[packSeat];
        string reason=buyer.item(id)>=0?"Already packed":!buyer.money(-cost)?"Need gold":!buyer.fit(id)?"No room":"Buy";
        R b=center(x+36,y+41,222,36);
        if(button(b,reason+"  •  "+str(cost)+" gold",true,reason=="Buy",17)) send({Buy,id,packSeat});
        prop(b,g,"Price");
    }
}
void draw() {
    backdrop();
    float age=now-entered;
    bool camp=game.phase==Camp,loot=game.phase==Won;
    if(camp) campfire();
    else if(loot) treasure(age);
    else shop();
    if(source>=0 && (owner(source).item(held.id)<0 || studio)) clearHand();
    if(source>=0 && (rightPress || IsKeyPressed(KEY_ESCAPE))) clearHand();
    if(source>=0 && IsKeyPressed(KEY_R) && !coin(held.id)) held.r=(held.r+1)%4;
    int hover=-1, dest=-1;

    for(int i=0;i<(loot?5:4);++i) {
        auto &h=owner(i);
        auto g=grid(i);
        float cell=g.w/h.size();
        bool mine=i==4||lobby->mine(i);
        int first=dl->VtxBuffer.Size;
        if(i<4) {
            R panel=center(g.cx(),586,330,355);
            box(panel,rgb(0x272239),packSeat==i?gold:rgb(0x6b5975),16,3);
            portrait(h.kit.animal,g.x+9,444,54);
            text(h.name(),g.cx(),434,20,cream,195);
            text(str(h.hp)+" / "+str(h.maximum)+" HP"+(mine?"":"  •  Ally"),g.cx(),458,16,mint);
            if(over(panel)&&mine&&press&&source<0) {
                if(packSeat!=i) selected=-1;
                packSeat=i;
            }
            
        } else box(center(g.cx(),g.cy(),260,260),ink,gold,15,3);
        if(over(g)) dest=i;
        for(int n=0;n<h.size()*h.size();++n)
            box({g.x+cell*(n%h.size()),g.y+cell*(n/h.size()),cell-2,cell-2},rgb(0x161328),rgb(0x56475d),7);
        if(i==4) {
            float zoom=clamp((age-.34f)/.28f,0.f,1.f);
            for(int a=first;a<dl->VtxBuffer.Size;++a) {
                auto &v=dl->VtxBuffer[a].pos;
                v={g.cx()+(v.x-g.cx())*zoom,g.cy()+(v.y-g.cy())*zoom};
            }
        }
        for(int j=0;j<h.bag.size();++j) {
            auto p=h.bag[j];
            R r=tile(i,p);
            bool hot=over(r);
            if(i==4 && j<initial){
                float t=clamp((age-.56f-j*.16f)/.39f,0.f,1.f);
                if(t<=0) continue;
                if(t<1){
                    float z=t+.52f*sinf(PI*t);
                    r=center(526+(r.cx()-526)*t,203+(r.cy()-203)*t-114*sinf(PI*t),r.w*z,r.h*z);
                    hot=false;
                }
            }
            bool same=source==i&&held.id==p.id;
            if(hot) hover=p.id;
            if(!studio && hot && mine && press && (source<0 || (same&&coin(p.id)))) {
                selectedSeat=i;selected=p.id;
                if(!p.worn()) {
                    amount=same?min(p.stored,amount+1):1;
                    if(coin(p.id)) sound(fx::liftGold);
                    source=i; held=p; pressedAt=now;origin=mouse;carrying=false;
                }
                press=false;
            }
            if(same && coin(p.id)) p.stored-=amount;
            if(!same || !carrying || (coin(p.id)&&p.stored>0))
                drawPiece(p,r,hot||(selectedSeat==i&&selected==p.id));
        }
    }
    if(source>=0) {
        bool cash=coin(held.id);
        bool drag=abs(mouse.x-origin.x)+abs(mouse.y-origin.y)>6;
        if(!carrying && (now-pressedAt>.28f || drag)){
            carrying=true;
            if(cash) amount=held.stored;
        }
        if(cash && release && !drag) carrying=true;
        else if((release && (carrying||drag)) || (press && carrying)) {
            if(dest>=0 && held.w()<=owner(dest).size() && held.h()<=owner(dest).size() && (source!=4||dest==4||lobby->mine(dest))){
                R g=grid(dest);
                float s=g.w/owner(dest).size();
                int x=clamp(int(roundf((mouse.x-g.x)/s-held.w()*.5f)),0,owner(dest).size()-held.w());
                int y=clamp(int(roundf((mouse.y-g.y)/s-held.h()*.5f)),0,owner(dest).size()-held.h());
                send({Give,held.id,source,dest,x,y,held.r,amount});
            }
            clearHand(); press=false;
        } else if(release) clearHand();
        if(source>=0 && carrying){
            Piece p=held;if(cash)p.stored=amount;
            drawPiece(p,center(mouse.x,mouse.y,held.w()*52,held.h()*52),true);
        }
    }
    if(hover>=0){
        if(coin(hover)){
            text("Click to pick one more coin. Hold for the stack.",720,771,18,gold);
            text("Right-click to cancel.",720,794,18,cream);
        }else{
            auto &g=gear(hover);
            text(txt(g,"name"),720,771,20,gold);
            string detail=g["Skill"].is_null()?desc(g):txt(g["Skill"])+"   "+info(g["Skill"]);
            text(detail,720,794,18,cream,1090);
        }
    }else{
        text(game.phase==Shop?"Select a buyer's backpack.":"Drag between packs to give an item.",720,771,18,gold);
        text("Drag to move. Press R to rotate.",720,794,18,cream);
    }
    if(valid(game.party,selectedSeat) && lobby->mine(selectedSeat) && game.u[selectedSeat].item(selected)>=0 && !coin(selected)){
        auto &g=gear(selected);
        text(txt(g,"name"),160,846,21,gold,245);
        if(!camp&&!loot&&button(center(422,846,225,47),string(g.value("EmptyFlask",false)?"Sell one  •  ":"Sell  •  ")+str(g.value("Price",0)/2)+" gold"))
            send({Sell,selected,selectedSeat});
        if(camp&&!g["Use"].empty()&&button(center(422,846,225,47),"Use item",false,
           all_of(g["Use"].begin(),g["Use"].end(),[](const J &e){return e.at("Kind")=="Heal";})))
            send({CampUse,selected,selectedSeat,selectedSeat});
        if(g.value("Bank",false)&&button(center(697,846,210,47),"Break bank")) send({BreakBank,selected,selectedSeat});
    }
    if(camp){
        int seat=lobby->seat(), votes=0,total=0;
        for(int i=0;i<4;++i) if(lobby->id?lobby->members[i]!=0:i==seat){++total;votes+=game.resting[i];}
        if(button(center(1211,846,309,54),string(game.resting[seat]?"Ready":"Rest")+"  "+str(votes)+" / "+str(total),true))
            send({RestVote,-1,seat});
        if(lobby->allRested()) {
            if(restAt<0) restAt=now;
            float t=clamp((now-restAt)/.85f,0.f,1.f);
            box({0,0,1440,900},rgb(0,int(255*t)),0,0);
            if(t==1&&lobby->owner()) send({Next});
        } else restAt=-1;
    } else if(button(center(1211,846,309,54),lobby->owner()?(loot?"Continue":"Leave shop"):"Waiting for host",true,lobby->owner()&&(!loot||age>1.65f))) send({Next});
}
}