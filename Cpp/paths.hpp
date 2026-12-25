#pragma once
void corridor(float progress, bool departing, bool stopped);
bool oddsOpen=false;
int forgeHero=-1,forgeKey=-1;
array<int,5> pathOdds(int count){
    static J previous;
    static map<int,array<int,5>> cache;
    const auto &data=routeData(game.floor);
    if(previous!=data){previous=data;cache.clear();}
    if(cache.count(count))return cache.at(count);
    RouteRules rules(data);
    array<int,5> hits{};
    int total=1;
    for(int i=0;i<count;i++)total*=6;
    VI roll(count);
    for(int n=0;n<total;n++){
        int m=n;
        for(auto &v:roll){v=1+m%6;m/=6;}
        PathBonuses b(roll,rules);
        array<bool,3> found{};
        for(int face:roll)found[rules.kind(face)]=true;
        for(int j=0;j<3;++j)hits[j]+=found[j];
        hits[3]+=b.merchant;hits[4]+=b.forge;
    }
    for(auto &v:hits)v=int(round(100.*v/total));
    return cache[count]=hits;
}
const VS routes={"Minor encounter","Major encounter","Mystery event","Bogren merchant","Runeforge","Campsite"};
const array<Ink,6> routeInk={rgb(0x64caff),rgb(0xff8574),rgb(0xcda0ff),gold,rgb(0xe7aaff),mint};
void oddsPanel(int n){
    box({-margin,-padY,1440+2*margin,900+2*padY},rgb(0x080419,193),0,0);
    R r=center(720,470,810,570);
    box(r,rgb(0x241e35),gold,23,4);
    text("Path odds   /   "+str(n)+"D6",720,233,36,gold);
    text("Chance of seeing each route at least once",720,273,21,cream);
    auto odds=pathOdds(n);
    RouteRules spec(routeData(game.floor));
    int camp=floorRule(game.floor,"CampPath");
    string rest=camp && camp<=bossLeg(game.floor)?"Path "+str(camp):"";
    if(beforeBossCamp(game.floor))rest+=rest.empty()?"Before boss":" and before boss";
    VS rule={spec.faceLabel(0),spec.faceLabel(1),spec.faceLabel(2),spec.merchant.label(),spec.forge.label(),rest.empty()?"Disabled":rest};
    for(int j=0;j<6;j++){
        float y=331+56*j;
        box(center(720,y,750,49),rgb(j%2?0x332c46:0x19172a),0,9);
        text(routes[j],470,y,23,routeInk[j],227);
        text(rule[j],786,y,21,cream,380);
        text(j==5?"Fixed":str(odds[j])+"%",1040,y,24,routeInk[j]);
    }
    text("Triples count. Bonus routes leave the original choices available.",720,673,20,gold,750);
    text("Click outside to close",720,716,18,cream);
    if(button(center(1080,227,46,42),"X") || (press && !over(r)))oddsOpen=false;
    press=false;
}
void paths(){
    corridor(1,false,true);
    box({-margin,-padY,1440+2*margin,900+2*padY},rgb(0x080419,154),0,0);
    int count=int(game.paths.size());
    text("Choose your path",720,177,53,cream,780,true);
    R summary=center(164,145,249,191);
    auto chances=pathOdds(count);
    box(summary,rgb(0x201b31,236),over(summary)?gold:rgb(0x81718f),14,3);
    text("Path odds   /   "+str(count)+"D6",149,77,21,cream);
    text("+",261,75,26,gold);
    for(int k=0;k<5;k++){
        text(routes[k],130,108+26*k,18,routeInk[k],160);
        text(str(chances[k])+"%",243,108+26*k,18,cream);
    }
    if(!oddsOpen && click(summary))oddsOpen=true;
    float t=clamp(rollAge()/pathTumble,0.f,1.f);
    int frame=int(t*144);
    float spacing=min(356.f+margin*.4f,1350.f/count);
    VI order(count);iota(order.begin(),order.end(),0);
    stable_sort(order.begin(),order.end(),[&](int a,int b){return motion[a].centers[frame].z<motion[b].centers[frame].z;});
    auto choice=[&](int id,int kind,float x,float y,float w,bool hot){
        box(center(x,y,w,74),hot?rgb(0x463550):rgb(0x211b33),hot?cream:routeInk[kind],16,3);
        float left=x-w/2+41;
        if(kind==3)bogrin(left,y,53);
        else if(kind==2)text("?",left,y,41,routeInk[kind]);
        else if(kind==4){
            for(int s:{-1,1}){line(left,y-22,left+s*16,y,routeInk[kind],4);line(left+s*16,y,left,y+22,routeInk[kind],4);}
            line(left,y-9,left,y+9,cream,5);
        }else if(kind==5){
            float spin=clamp((rollAge()-pathTumble)*2,0.f,1.f);
            die(left,y,48,1,QuaternionFromEuler(6.283f*(1-spin),0,-.13f),false,DieHue::Green);
            if(spin>=1)image("fire",center(left,y-2,31,37));
        }
        else icon(kind==0?11:10,left,y,49);
        text(routes[kind],x+26,y,24,cream,w-82);
        for(int j=0;j<4;j++)if(game.votes[j]==id){
            if(lobby->couch)text("P"+str(4-j),x+38*(j-1.5f),y+46,19,gold,37,true);
            else portrait(game.u[j].kit.animal,x+38*(j-1.5f),y+46,38);
        }
    };
    auto select=[&](R r,int id){
        if(!oddsOpen)padUI::focus(r);
        bool hot=!oddsOpen && t>=1 && over(r);
        if(hot && click(r))send({(lobby->couch?lobby->seat()==3:lobby->owner())?PickPath:Vote,id,lobby->seat()});
        return hot;
    };
    RouteRules spec(routeData(game.floor));
    PathBonuses bonus(game.paths,spec);
    for(int i:order){
        int face=game.paths[i],kind=spec.kind(face);
        bool forgeDie=bonus.forgeMask & (1<<face),shopDie=bonus.merchantMask & (1<<face);
        float x=720+(i-(count-1)*.5f)*spacing;
        auto &roll=motion[i];
        float s=clamp((t-.78f)/.22f,0.f,1.f);s*=s*(3-2*s);
        float unit=min(125.f,630.f/max(1.7f,.96f*count));
        float px=720+roll.centers[frame].x*unit,py=412+roll.centers[frame].y*unit;
        px+=(x-px)*s;py+=(389-py)*s;
        float size=unit*(1-s)+min(166.f,spacing*.55f)*s,lift=roll.lift[frame]*(1-s);
        bool hot=select(center(x,436,spacing*.93f,348),i);
        dl->AddEllipseFilled({px,py+size*.69f},{size*.65f,17},rgb(0,110));
        if(t==1 && (forgeDie || shopDie)){
            for(int j=1;j<=9;j++)circle(x,389,size*(.63f+.026f*j+.024f*sinf(now*5)),rgb(forgeDie?0xb066ff:0xffbd34,13));
        }
        if(t==1 && forgeDie){
            float a=19+3*sinf(now*4+i);
            for(int sign:{-1,1}){
                line(x,247-a,x+sign*13,247,routeInk[4],4);
                line(x+sign*13,247,x,247+a,routeInk[4],4);
            }
            circle(x,247,5,cream);
        }
        die(px,py-54*lift-(hot?13:0),size*(hot?1.06f:1),face,roll.frames[frame],false,
            t<1?DieHue::Ivory:kind==0?DieHue::Blue:kind==1?DieHue::Red:DieHue::Pink);
        if(t==1)choice(i,kind,x,569,spacing*.9f,hot);
    }
    VI extras;
    for(int id:{merchantRoute,forgeRoute,campRoute})if(game.pathChoice(id))extras.push_back(id);
    if(t==1 && !extras.empty()){
        text("Bonus routes",720,681,25,gold);
        int j=0;
        for(int id:extras){
            float x=720+(j++-(extras.size()-1)*.5f)*352;
            bool hot=select(center(x,757,330,76),id);
            choice(id,id==merchantRoute?3:id==forgeRoute?4:5,x,757,330,hot);
        }
    }
    if(oddsOpen)oddsPanel(count);
}
void runeforge(){
    backdrop();
    int seat=lobby->seat();
    bool done=game.forged[seat];
    text("Runeforge",720,134,52,gold,670,true);
    text(done?"Your choice is sealed":"Upgrade one innate technique for the rest of this run",720,183,23,cream);
    if(forgeHero<0 || !lobby->mine(forgeHero)){
        forgeHero=-1;forgeKey=-1;
        for(int i:game.party)if(lobby->mine(i)){forgeHero=i;break;}
    }
    for(int j=0;j<4;j++){
        int id=game.party[j];float x=300+j*280;
        if(button(center(x,250,260,65),game.u[id].name(),id==forgeHero,lobby->mine(id)&&!done,20)){
            forgeHero=id;forgeKey=-1;
        }
    }
    if(forgeHero>=0){
        auto keys=game.innates(forgeHero);
        int j=0;
        for(int key:keys){
            bool used=game.runes[forgeHero].count(key);
            if(button(center(310,349+j++*66,334,52),txt(technique(key))+(used?"   +":""),forgeKey==key,!used&&!done,21))forgeKey=key;
        }
        if(forgeKey>=0){
            auto &base=technique(forgeKey);
            auto upgrade=runeVersion(base);
            for(int i=0;i<2;i++){
                J &t=i?upgrade:base;float x=708+395*i;
                box(center(x,509,370,372),rgb(0x231c32),i?gold:rgb(0x857797),20,4);
                text(i?"UPGRADED":"CURRENT",x,362,21,i?gold:cream);
                text(txt(t),x,416,30,cream,340);
                techniqueText(t,x,467,341,false,{},21);
                need(t,x,555,46);
                text(VS{"Unlimited","Once per round","Twice per round"}[t.value("Uses",1)],x,613,22,gold);
                text("Front rank bonus   +"+str(t.value("Front",0)),x,654,18,cream);
            }
        }else text(done?"Waiting for the party":"Choose a technique to compare",898,504,29,gold);
    }
    if(lobby->multiplayer()){
        int n=0;
        for(int j=3;j>=0;--j)if(lobby->occupied(j)){
            text("P"+str(n+1)+(game.forged[j]?"   Ready":"   Choosing"),460+n*174,731,18,game.forged[j]?mint:gold);
            n++;
        }
    }
    if(!done){
        if(button(center(310,799,238,58),"Pass"))send({Engrave,-1,seat});
        if(button(center(953,799,346,60),"Apply upgrade",true,forgeKey>=0))send({Engrave,forgeKey,seat,forgeHero});
    }else if(button(center(720,799,354,60),lobby->forgeReady()?"Continue":"Waiting for party",true,lobby->owner()&&lobby->forgeReady()))send({Next});
}
