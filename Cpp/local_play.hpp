#pragma once
namespace padUI {
void glyph(float x,float y,int key,bool sony){
    constexpr Ink colors[]={rgb(0x82e798),rgb(0xff8b82),rgb(0x85c9ff),rgb(0xffde69)};
    constexpr Ink shapes[]={rgb(0x90cfff),rgb(0xff8896),rgb(0xfface4),rgb(0x76efd1)};
    Ink c=sony?shapes[key]:colors[key];
    circle(x,y,14,ink);circle(x,y,12,rgb(0x343043));
    if(!sony){text(string(1,"ABXY"[key]),x,y,19,c);return;}
    if(key==0){line(x-5,y-5,x+5,y+5,c,2.5);line(x+5,y-5,x-5,y+5,c,2.5);}
    if(key==1)dl->AddCircle({x,y},6,c,24,2);
    if(key==2)box(center(x,y,12,12),0,c,1,2);
    if(key==3)dl->AddTriangle({x,y-7},{x+7,y+5},{x-7,y+5},c,2);
}
void hints(float x,float y,bool typing=false){
    if(!active)return;
    const char *normal[]={"Select / hold","Back","Rotate","Pack"};
    const char *entry[]={"Type","Erase","Space","Shift"};
    for(int i=0;i<4;i++){
        glyph(x+i*137,y,i,dev[active].ps());
        text(typing?entry[i]:normal[i],x+i*137+71,y,18,cream,104);
    }
}
void helpPanel(){
    box(center(720,384,692,245),rgb(0x211d31),rgb(0x574962),15);
    hints(477,291);
    text(dev[active].ps()?"Left stick   Move    •    Hold L2   Precision    •    D-pad   Snap":"Left stick   Move    •    Hold LT   Precision    •    D-pad   Snap",720,332,19);
    text("Right stick   Scroll or press for right-click    •    Bumpers   Gear pages",720,366,18);
    text("Tap to pick up or hold to drag. Hold RT / R2 to end your turn.",720,400,18,mint);
    text(dev[active].ps()?"Options   Menu    •    Create / Share   Studio    •    L3   Fullscreen":
        "Menu   Pause    •    View   Studio    •    LS click   Fullscreen",720,436,19,gold);
    auto &pref=dev[active].glyph;
    if(button(center(720,476,320,35),string("Glyphs   •   ")+(pref==0?"Auto":pref==1?"Xbox":"PlayStation"),false,true,18))
        pref=(pref+1)%3;
}
void typePanel(){
    if(!keyboard || !active)return;
    float y=mouse.y>450?182:710;
    box(center(720,y,690,350),rgb(0x211c31,252),gold,20);
    text("D-pad   Choose    •    Bumpers   Move caret    •    Menu / Options   Enter",720,y-145,18,gold);
    for(int j=0;j<50;j++){
        float px=464+j%10*57,py=y-96+j/10*48;
        box(center(px,py,49,41),j==keyIndex?gold:rgb(0x48405a),0,8);
        char c=letters[j];
        text(string(1,upper?toupper(c):c),px,py,23,j==keyIndex?ink:cream);
    }
    hints(477,y+142,true);
}
void toggle(int device){
    if(player(device)>=0)erase(joined,device);
    else if(joined.size()<4 && dev[device].online)joined.push_back(device);
    else toast("Four seats filled");
}
void setup(){
    popup("Local multiplayer",830,688);
    if(!guide){
        for(int d=1;d<=4;d++)if(dev[d].online && dev[d].hit(Accept) && player(d)<0){
            toggle(d);
            if(active==d)press=false;
        }
    }
    text("Press the button beside your device to join in player order.",720,213,21);
    text("Use the player badges above heroes to change assignments.",720,242,18,mint);
    for(int d=0;d<=4;d++){
        auto &v=dev[d];
        int p=player(d);
        float y=307+70*d;
        R row=center(720,y,732,58);
        bool available=v.online || p>=0;
        box(row,p>=0?rgb(0x304447):rgb(0x231f34),p>=0?mint:rgb(0x5b506b),13);
        text(p<0?"—":"P"+str(p+1),397,y,23,gold);
        string title=d==0?"Mouse + keyboard":!v.online?"Controller "+str(d)+(p>=0?" disconnected":""):string(v.ps()?"PlayStation":"Xbox")+"   "+str(d);
        text(title,612,y,22,available?cream:rgb(0xa29aaf),290);
        if(d && v.online)glyph(821,y,0,v.ps());
        if(!d)text("Space",821,y,18,gold);
        if(button(center(975,y,161,40),p>=0?"Leave":"Join",p<0,available,19) ||
           (!testing && !guide && d==0 && IsKeyPressed(KEY_SPACE))){
            toggle(d);press=false;
        }
    }
    bool ready=joined.size()>=2 && all_of(joined.begin(),joined.end(),[](int i){return dev[i].online;});
    text("Two to four players   •   P1 chooses the path after votes",720,661,19,gold);
    if(button(center(492,725,212,53),"Back")){joined.clear();view=Home;return;}
    if(button(center(814,725,368,53),"Choose heroes  »",true,ready) || (ready && menu && !guide)){
        lobby->localGame(int(joined.size()));
        active=joined.front();menu=false;
        for(int i=0;i<joined.size();i++)if(joined[i])dev[joined[i]].pos={1229.f-341*i,144};
    }
}
}
