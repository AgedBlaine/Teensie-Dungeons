#pragma once
#define GLFW_INCLUDE_NONE
#include "vendor/raylib/src/external/glfw/include/GLFW/glfw3.h"

namespace padUI {
// Device zero is the combined mouse/keyboard. Player order is join order.
enum Key { Accept, Back, Rotate, Pack, Prev, NextPage, ViewKey, MenuKey, GuideKey,
           LeftStick, RightStick, Up, Right, Down, Left, KeyCount };
struct Device {
    int jid=-1;
    string guid;
    bool online=false, sony=false;
    int glyph=0;
    P pos{351,423};
    unsigned down=0, tap=0;
    bool released=false;
    float repeat=0, moved=0, scroll=0;
    bool trigger=false;
    bool ps()const{return glyph?glyph==2:sony;}
    bool hit(Key k)const{return tap&(1u<<k);}
    bool held(Key k)const{return down&(1u<<k);}
};
array<Device,5> dev;
VI joined;
int active=0,standIn=-1;
bool capture=false,steamInput=false,back=false,rotate=false,menu=false,pack=false,fullscreen=false,editor=false;
int pageStep=0;
float wheel=0;
bool keyboard=false,upper=false;
int keyIndex=0;
ImGuiKey pulse=ImGuiKey_None;
const string letters="1234567890qwertyuiopasdfghjkl-zxcvbnm,.?!'/:;()+=_";
int player(int device){return indexOf(joined,device);}
bool sonyName(string s){
    transform(s.begin(),s.end(),s.begin(),[](unsigned char c){return char(tolower(c));});
    if(s.find("xbox")!=string::npos || s.find("xinput")!=string::npos)return false;
    for(auto token:{"dualsense","dualshock","sony","playstation","wireless controller","ps4","ps5"})
        if(s.find(token)!=string::npos)return true;
    return false;
}
bool steamSony(int index){
    if(!steamInput)return false;
    auto handle=SteamInput()->GetControllerForGamepadIndex(index);
    if(!handle)return false;
    auto t=SteamInput()->GetInputTypeForHandle(handle);
    return t==k_ESteamInputType_PS3Controller || t==k_ESteamInputType_PS4Controller || t==k_ESteamInputType_PS5Controller;
}
void devices(){
    dev[0].online=true;
    for(int d=1;d<=4;++d){
        auto &v=dev[d];
        if(v.online && !glfwJoystickPresent(v.jid)){
            v.online=false;v.down=v.tap=0;v.jid=-1;
            if(lobby->couch && player(d)>=0)toast("P"+str(player(d)+1)+" disconnected • Tab to take over with keyboard");
        }
    }
    // Button and axis sampling stays at frame rate. Throttle only discovery.
    static float rescan=-1;
    if(now<rescan)return;
    rescan=now+.35f;
    int xbox=0;
    for(int j=0;j<=GLFW_JOYSTICK_LAST;j++){
        if(!glfwJoystickPresent(j))continue;
        auto rawId=glfwGetJoystickGUID(j),rawName=glfwGetJoystickName(j);
        if(!rawId || !rawName)continue;
        string guid=rawId,name=rawName;
        bool sony=guid.substr(8,4)=="4c05" || sonyName(name);
        // Older GLFW databases omit some DualSense Edge / wireless GUIDs.
        if(!glfwJoystickIsGamepad(j) && sony){
            string mapping=guid+",Sony Wireless Controller,a:b1,b:b2,x:b0,y:b3,leftshoulder:b4,rightshoulder:b5,back:b8,start:b9,leftstick:b10,rightstick:b11,dpup:h0.1,dpright:h0.2,dpdown:h0.4,dpleft:h0.8,leftx:a0,lefty:a1,rightx:a2,righty:a5,lefttrigger:a3,righttrigger:a4,platform:Windows,";
            glfwUpdateGamepadMappings(mapping.c_str());
        }
        if(!glfwJoystickIsGamepad(j))continue;
        int slot=-1;
        for(int d=1;d<=4;d++)if(dev[d].jid==j)slot=d;
        bool xboxType=guid.substr(0,8)=="78696e70" || name.find("Xbox")!=string::npos || name.find("XInput")!=string::npos;
        int user=xboxType?xbox++:-1;
        if(slot>0){
            if(steamInput && user>=0)
                dev[slot].sony=sony || steamSony(user);
            continue;
        }
        for(int pass=0;pass<3 && slot<0;pass++)for(int d=1;d<=4;d++)
            if(!dev[d].online && (pass==0?dev[d].guid==guid:pass==1?player(d)<0:true)){slot=d;break;}
        if(slot<0)continue;
        auto &v=dev[slot];
        v.jid=j;v.online=true;v.guid=guid;
        auto mapped=glfwGetGamepadName(j);
        v.sony=sony || (mapped && sonyName(mapped)) || (user>=0 && steamSony(user));
    }
}
void snap(P &pos,int x,int y){
    float best=1e9f;P dest=pos;
    for(P p:stops){
        float dx=p.x-pos.x,dy=p.y-pos.y,forward=dx*x+dy*y,side=fabsf(dx*y-dy*x);
        if(forward<5)continue;
        float score=forward+side*2.4f+side*side/max(30.f,forward);
        if(score<best){best=score;dest=p;}
    }
    pos=dest;
}
float axis(float v){return copysignf(powf(max(0.f,(fabsf(v)-.18f)/.82f),1.45f),v);}
bool update(Device &v,const GLFWgamepadstate &s,bool typing){
    unsigned bits=0;
    for(int k=0;k<KeyCount;k++)if(s.buttons[k])bits|=1u<<k;
    v.released=v.held(Accept) && !(bits&1);
    v.tap=bits&~v.down;v.down=bits;
    v.trigger=s.axes[5]>.6f;
    float x=axis(s.axes[0]),y=axis(s.axes[1]);
    float speed=(s.axes[4]>.35f?245.f:1060.f)*dt;
    v.pos.x=clamp(v.pos.x+speed*x,-margin+2,1438+margin);
    v.pos.y=clamp(v.pos.y+speed*y,-padY+2,898+padY);
    v.scroll=-axis(s.axes[3])*dt*15;
    int sx=v.held(Right)-v.held(Left), sy=v.held(Down)-v.held(Up);
    if(sx||sy){
        if((v.tap>>Up) || now>=v.repeat){
            if(typing) keyIndex=(keyIndex+sx+10*sy+50)%50;
            else snap(v.pos,sx,sy);
            v.repeat=now+((v.tap>>Up)?.32f:.13f);
        }
    }
    if(v.tap || x || y || sx || sy || v.scroll || v.trigger){v.moved=now;return true;}
    return false;
}
bool held(int i){return !keyboard && (i==0?dev[active].held(Accept):i==1 && dev[active].held(RightStick));}
bool disconnected(int seat){
    int i=3-seat;
    return valid(joined,i)&&!dev[joined[i]].online;
}
int seatFor(int d){
    if(!lobby->couch)return 3;
    int p=player(d);
    if(!d && view==Play && game.phase==Battle && game.actor>=0 && game.actor<4 && disconnected(lobby->controller(game.actor)))
        return lobby->controller(game.actor);
    if(!d && disconnected(standIn))return standIn;
    if(!d && p<0)return 3;
    return p<0?-1:3-p;
}
bool combatLock=false;
bool allowed(int d){
    int seat=seatFor(d);
    if(seat<0)return false;
    return !lobby->couch || !combatLock || seat==lobby->controller(game.actor);
}
// One board, many pointers. A held pointer owns its release. Never route
// another device's release to the action currently being dragged.
using Samples=array<GLFWgamepadstate,5>;
void dispatch(const Samples &samples,bool key,bool motion,bool kbHeld){
    auto &kb=dev[0];
    kb.tap=press?1:0;
    bool busy=dev[active].online && (capture || keyboard || dev[active].held(Accept));
    kb.down=kbHeld;
    if(key || motion)kb.moved=now;
    int next=active,priority=0;
    bool lost=!dev[active].online;
    if(lost || !allowed(active)){
        next=0;
        for(int d:joined)if(dev[d].online && allowed(d)){next=d;break;}
        busy=false;
    }
    for(int i=0;i<=4;i++){
        auto &v=dev[i];
        if(!v.online)continue;
        bool moved=i?update(v,samples[i],keyboard && active==i):motion;
        if(!allowed(i) || (busy && i!=active))continue;
        int rank=(i?v.tap!=0:key)?3:moved?1:0;
        // During setup and shared decisions, keep the focused panel steady
        // while other players point. A click or D-pad press takes focus.
        if(lobby->couch && rank==1 && i!=active && dev[active].moved+.25f>now)continue;
        if(rank>priority){next=i;priority=rank;}
    }
    if(lost){keyboard=false;release=false;back=capture;}
    if(next!=active && !dev[next].hit(Accept))dev[next].released=false;
    active=next;
    if(lobby->couch)lobby->activeSeat=seatFor(active);
    auto &v=dev[active];
    mouse=v.pos;
    if(!active){
        if(!allowed(0))press=release=rightPress=false;
        return;
    }
    press=v.hit(Accept);
    release=v.released;
    rightPress=v.hit(RightStick);
    if(keyboard){press=release=rightPress=false;return;}
    wheel=v.scroll;
    rotate=v.hit(Rotate);
    back|=v.hit(Back);
    pack=v.hit(Pack);
    menu=v.hit(MenuKey);
    pageStep=int(v.hit(NextPage))-int(v.hit(Prev));
    editor=v.hit(ViewKey);
    fullscreen=v.hit(LeftStick);
}
void poll(){
    back=rotate=pack=menu=fullscreen=editor=false;
    pageStep=0;wheel=0;
    if(testing)return;
    devices();
    auto &kb=dev[0];
    bool motion=kb.pos.x!=mouse.x || kb.pos.y!=mouse.y;
    kb.pos=mouse;
    if(!lobby->couch || !disconnected(standIn))standIn=-1;
    bool cycle=lobby->couch && IsKeyPressed(KEY_TAB);
    if(cycle){
        do{--standIn;if(standIn<-1)standIn=3;}while(standIn>=0 && !disconnected(standIn));
        toast("Keyboard now controls P"+str(4-seatFor(0)));
    }
    bool key=press || rightPress || cycle || IsKeyPressed(KEY_R) || IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_SPACE) || GetMouseWheelMove()!=0;
    Samples samples{};
    if(IsWindowFocused())for(int i=1;i<=4;i++)if(dev[i].online)
        glfwGetGamepadState(dev[i].jid,&samples[i]);
    dispatch(samples,key,motion,IsMouseButtonDown(0));
    if(!active)rotate=IsKeyPressed(KEY_R);
}
void typeKeys(ImGuiIO &io){
    if(pulse!=ImGuiKey_None){io.AddKeyEvent(pulse,false);pulse=ImGuiKey_None;}
    if(testing || !active || !studio || !io.WantTextInput){keyboard=false;return;}
    auto &v=dev[active];
    if(!keyboard){keyboard=true;return;}
    if(v.hit(Accept)){
        char c=letters[keyIndex];
        io.AddInputCharacter(upper?toupper(c):c);
    }
    if(v.hit(Rotate))io.AddInputCharacter(' ');
    if(v.hit(Pack))upper=!upper;
    if(v.hit(Prev))pulse=ImGuiKey_LeftArrow;
    if(v.hit(NextPage))pulse=ImGuiKey_RightArrow;
    if(v.hit(RightStick))pulse=ImGuiKey_Delete;
    if(v.hit(Back))pulse=ImGuiKey_Backspace;
    if(v.hit(MenuKey))pulse=ImGuiKey_Enter;
    if(v.hit(ViewKey))pulse=ImGuiKey_Escape;
    if(pulse!=ImGuiKey_None){
        io.AddKeyEvent(pulse,true);
        if(pulse==ImGuiKey_Enter || pulse==ImGuiKey_Escape)keyboard=false;
    }
}
}
