#pragma once
#include "network.hpp"
#include "art_registry.hpp"
#include "imgui.h"
#include "rlgl.h"
#include <memory>
#include <cmath>
#include <cstdint>
namespace ui = ImGui;
using P = ImVec2;
using Ink = ImU32;
constexpr Ink rgb(unsigned hex, int a = 255) { return IM_COL32(hex >> 16, (hex >> 8) & 255, hex & 255, a); }
constexpr Ink gold = rgb(0xffda72), cream = rgb(0xfff4dc), ink = rgb(0x140f1e), brown = rgb(0x452622),
              mint = rgb(0x99e9bf), peach = rgb(0xffbd99);
struct R {
    float x, y, w, h;
    float cx() const { return x + w / 2; }
    float cy() const { return y + h / 2; }
};
R center(float x, float y, float w, float h) { return {x - w / 2, y - h / 2, w, h}; }
float scale = 1, dx, dy, now, dt;
P mouse;
bool press, release, rightPress, studio = false, testing = false, mute = false, exitGame = false;
ImDrawList *dl;
ImFont *title,*studioFont,*editorBody;
array<ImFont*,4> numerals;
map<string, Texture2D> textures;
#include "audio.hpp"
bool over(R b) { return mouse.x >= b.x && mouse.x < b.x + b.w && mouse.y >= b.y && mouse.y < b.y + b.h; }
namespace padUI {
    vector<P> stops;
    void focus(R r){if(!testing)stops.push_back({r.cx(),r.cy()});}
}
bool click(R b, bool audible=true) {
    padUI::focus(b);
    if (press && !studio && over(b)) {
        press = false;
        if(audible) sound("Click");
        return true;
    }
    return false;
}
void box(R r, Ink c, Ink border = 0, float radius = 12, float thickness = 2) {
    dl->AddRectFilled({r.x, r.y}, {r.x + r.w, r.y + r.h}, c, radius);
    if (border)
        dl->AddRect({r.x, r.y}, {r.x + r.w, r.y + r.h}, border, radius, 0, thickness);
}
void line(float x, float y, float a, float b, Ink c, float t = 2) { dl->AddLine({x, y}, {a, b}, c, t); }
void circle(float x, float y, float r, Ink c) { dl->AddCircleFilled({x, y}, r, c, 32); }
struct Label {
    R bounds;
    string key, value;
};
vector<Label> labelsOnScreen;
void text(string s, float x, float y, float size = 21, Ink color = cream, float limit = 1000,
          bool shade = false) {
    if (s.empty())
        return;
    string key = s;
    auto &labels = dataSet["Labels"];
    if (labels.contains(s))
        s = labels[s].get<string>();
    auto m = title->CalcTextSizeA(size, 10000, 0, s.c_str());
    if (m.x > limit) {
        size *= limit / m.x;
        m = title->CalcTextSizeA(size, 10000, 0, s.c_str());
    }
    P p{roundf(x - m.x / 2), roundf(y - m.y / 2)};
    if (studio && s.size() > 1 &&
        s.find_first_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ") != string::npos)
        labelsOnScreen.push_back({center(x, y, m.x + 4, m.y), key, s});
    if (shade)
        for (int a : {-1, 1})
            for (int b : {-1, 1})
                dl->AddText(title, size, {p.x + a * 1.6f, p.y + b * 1.6f}, ink, s.c_str());
    dl->AddText(title, size, p, color, s.c_str());
}
bool button(R r, string label, bool primary = false, bool enabled = true, float size = 22, bool audible=true) {
    bool hot = over(r) && enabled && !studio;
    Ink fill = !enabled  ? rgb(0x393445)
               : primary ? hot ? rgb(0xffda67) : rgb(0xffb734)
               : hot ? rgb(0x64587d)
                         : rgb(0x49405e);
    box({r.x - 2, r.y - 2, r.w + 4, r.h + 7}, ink, 0, 14);
    box(r, fill, !enabled ? rgb(0x564d62) : primary ? gold : rgb(0x89799d), 11);
    text(label, r.cx(), r.cy(), size, !enabled ? rgb(0xaa9fae) : primary ? brown : cream, r.w - 16);
    return enabled && click(r,audible);
}
// Center each line independently. Fit the whole paragraph before shrinking text.
void gearText(string copy,float x,float y,float size,Ink color,float width,int rows=3){
    VS words=split(copy,' '), lines;
    for(;;size-=.5f){
        lines.clear();
        string line;
        for(auto &word:words){
            string candidate=line.empty()?word:line+" "+word;
            if(!line.empty() && title->CalcTextSizeA(size,10000,0,candidate.c_str()).x>width){
                lines.push_back(line);line=word;
            } else line=candidate;
        }
        if(!line.empty()) lines.push_back(line);
        if(lines.size()<=rows || size<=10) break;
    }
    for(int j=0;j<lines.size();++j)
        text(lines[j],x,y+(j-(int(lines.size())-1)*.5f)*(size+1),size,color,width);
}
bool inactiveSprite=false;
void image(string name, R r, P uv = {0, 0}, P end = {1, 1}, float angle = 0, Ink color = 0xffffffff) {
    auto t = textures.at(inactiveSprite ? name+"-inactive" : name);
    auto point = [&](float u, float v) {
        return P{r.cx() + r.w * u * cosf(angle) - r.h * v * sinf(angle),
                 r.cy() + r.w * u * sinf(angle) + r.h * v * cosf(angle)};
    };
    dl->AddImageQuad(t.id, point(-.5, -.5), point(.5, -.5), point(.5, .5), point(-.5, .5), uv, {end.x, uv.y},
                     end, {uv.x, end.y}, color);
}
void sprite(const string &sheet,int index,R bounds,float angle=0,Ink color=0xffffffff,bool reverse=false){
    image(sheet+"/"+str(index),bounds,reverse?P{1,0}:P{0,0},reverse?P{0,1}:P{1,1},angle,color);
}
#include "portraits.hpp"
void footprint(J &g, float right, float top, float cell = 15) {
    if (g.value("LargerPack", false))
        return;
    int w = g["w"], h = g["h"];
    if (w > h)
        swap(w, h);
    for (int i = 1; i <= w; i++)
        for (int j = 0; j < h; j++) {
            float x = right - cell * i, y = top + j * cell;
            box({x, y, cell - 1, cell - 1}, rgb(0xb7f296), rgb(0x163d37), 2, 1);
            for (int p = 1; p < cell; p += 4)
                for (float d : {0.f, cell - 1}) {
                    circle(x + p, y + d, 1, mint);
                    circle(x + d, y + p, 1, mint);
                }
        }
}
Q faceRotation(int n) {
    if (n == 6)
        return QuaternionFromAxisAngle({1, 0, 0}, PI);
    return QuaternionFromVector3ToVector3(cube.normals.at(n - 1), {0, 0, 1});
}
enum class DieHue { Ivory, Red, Green, Blue, Gold, Pink, Gray, Radiant, Ice, Rage };
DieHue classHue(int animal,int form=-1){
    using enum DieHue;
    // IDs stay stable when a class or form is renamed in Studio.
    if(form==5) return Red;
    if(form==6) return Gold;
    if(form==7) return Green;
    return valid(art::current.heroes,animal)?DieHue(art::current.heroes[animal].hue):Ivory;
}
DieHue actorHue(){
    if(game.actor<0 || game.actor>=4) return DieHue::Ivory;
    const auto &h=game.hero();
    return classHue(h.kit.animal,h.form);
}
void die(float x, float y, float size, int value, Q pose = {}, bool flat = false, DieHue hue=DieHue::Ivory) {
    static constexpr Ink tones[][3]={
        {cream,rgb(0xffdfaa),rgb(0xc98b59)},
        {rgb(0xffa49d),rgb(0xec7779),rgb(0xb84b5d)},
        {rgb(0xacf0bd),rgb(0x76cea0),rgb(0x438b7c)},
        {rgb(0xafdfff),rgb(0x80bcee),rgb(0x577ebc)},
        {rgb(0xffe597),rgb(0xefbe61),rgb(0xbb8042)},
        {rgb(0xffbcdf),rgb(0xec8fc5),rgb(0xb45d99)},
        {rgb(0xd1d2df),rgb(0xa6a8bf),rgb(0x71728e)},
        {rgb(0xffe644),rgb(0xffb71b),rgb(0xdf7614)},
        {rgb(0xe2fcff),rgb(0x83e9ff),rgb(0x48aedf)},
        {rgb(0xff353a),rgb(0xdd1026),rgb(0x970f2d)}
    };
    const auto &tone=tones[int(hue)];
    if (value < 1 || value > 6)
        return;
    if (pose.w == 0 && pose.x == 0 && pose.y == 0 && pose.z == 0)
        pose = QuaternionMultiply(flat ? QuaternionIdentity() : QuaternionFromEuler(.19f, -.16f, -.08f),
                                  faceRotation(value));
    auto rot = [&](V v) { return Vector3RotateByQuaternion(v, pose); };
    auto pt = [&](V v) { return P{x + v.x * size, y + v.y * size}; };
    static int mask[] = {16, 257, 273, 325, 341, 365};
    // A convex bevelled cube: six faces, twelve edge strips, eight corner caps.
    auto surface = [&](V n, initializer_list<V> vertices) {
        V light = rot(n);
        if (light.z <= 0) return;
        P points[4];
        int count=0;
        for (V v : vertices) points[count++]=pt(rot(v));
        if ((points[1].x-points[0].x)*(points[2].y-points[0].y) <
            (points[1].y-points[0].y)*(points[2].x-points[0].x))
            swap(points[0],points[2]);
        Ink col=tone[light.z>.83f ? 0 : light.z-.36f*light.y>.43f ? 1 : 2];
        dl->AddConvexPolyFilled(points,count,col);
    };
    auto flags=dl->Flags;
    dl->Flags &= ~ImDrawListFlags_AntiAliasedFill;
    for (auto n:cube.normals) {
        V a = n.x==0 ? V{1,0,0} : V{0,0,-1}, b=Vector3CrossProduct(n,a);
        V h=n*.5f, u=a*.42f, w=b*.42f;
        surface(n,{h-u-w,h+u-w,h+u+w,h-u+w});
    }
    for(int i=0;i<6;++i) for(int j=i+1;j<6;++j) {
        V a=cube.normals[i], b=cube.normals[j];
        if (Vector3DotProduct(a,b)!=0) continue;
        V u=a*.5f+b*.42f, v=b*.5f+a*.42f, d=Vector3CrossProduct(a,b)*.42f;
        surface(Vector3Normalize(a+b),{u-d,u+d,v+d,v-d});
    }
    for (V v:cube.vertices) {
        V c=v*.84f;
        surface(Vector3Normalize(v),{c+V{v.x*.16f,0,0},c+V{0,v.y*.16f,0},c+V{0,0,v.z*.16f}});
    }
    dl->Flags=flags;
    for (int j = 0; j < 6; j++) {
        V norm = cube.normals[j], n = rot(norm);
        if (n.z <= .001f)
            continue;
        V axis = norm.x == 0 ? V{1, 0, 0} : V{0, 0, -norm.x};
        V a = rot(axis), b = rot(Vector3CrossProduct(norm, axis));
        for (int k = 0; k < 9; k++)
            if (mask[j] & (1 << k)) {
                V mid = n * .5f + a * ((k % 3 - 1) * .251f) + b * ((k / 3 - 1) * .251f);
                P pip[14];
                for (int d = 0; d < 14; d++) {
                    float ang = d * 2 * PI / 14;
                    pip[d] = pt(mid + (a * cosf(ang) + b * sinf(ang)) * (j ? .097f : .14f));
                }
                dl->AddConvexPolyFilled(pip, 14, hue==DieHue::Rage ? cream : j ? rgb(0x301e2c) : hue==DieHue::Red ? rgb(0x82213a) : rgb(0xe43828));
            }
    }
}
void loanHeart(float x,float y,float s,int value,DieHue hue,bool cold){
    constexpr Ink colors[]={cream,rgb(0xff928d),mint,rgb(0x9acfff),rgb(0xffdf81),rgb(0xffa9d3),rgb(0xc5c6d5)};
    for(int layer=0;layer<3;layer++){
        float r=s*(.29f-layer*.022f);
        Ink tint=layer==0?ink:layer==1?(cold?rgb(0x78eaff):cream):colors[int(hue)];
        for(int side:{-1,1}) circle(x+side*r*.79f,y-r*.55f,r,tint);
        dl->AddTriangleFilled({x-r*1.54f,y+r*.09f},{x+r*1.54f,y+r*.09f},{x,y+1.76f*r},tint);
    }
    text(str(value),x,y-s*.02f,s*.57f,ink,s*.54f);
    circle(x-s*.26f,y-s*.24f,s*.047f,cream);
}
// Fit diagonal art to the item's long axis, then rotate the entire footprint.
void inventoryArt(Piece p,R r,float angle,float bounce=0){
    auto &g=gear(p.id);
    int art=g["art"];
    float w=p.r%2?r.h:r.w,h=p.r%2?r.w:r.h;
    float x=r.cx(),y=r.cy()-10*bounce;
    float factor=.91f+.12f*bounce;
    // Only long weapons need the diagonal-to-upright treatment. A larger
    // footprint on a square icon changes the space around it, never its shape.
    bool weapon=art==3||art==5||art==12||art==13||art==14||art==15||
                art==18||art==19||art==22||art==61||art==62||art==67;
    if(art>=72 && art<=92 && art!=85){
        // New sheets are upright. Preserve their long axis when a piece rotates.
        static constexpr float aspect[]={.57f,1.76f,.82f,1.42f,.58f,.88f,.78f,1.31f,1.08f,.83f,1.36f,1.03f,
                                        .63f,.61f,1.34f,1.04f,1.48f,.85f,.68f,1.03f,.76f};
        float ratio=aspect[art-72];
        float sx=w*max(1.f,1/ratio),sy=h*max(1.f,ratio);
        icon(art,x,y,min(sx,sy)*factor,angle);
    }else if(weapon && (w>h*1.4f || h>w*1.4f)){
        bool side=w>h;
        float tilt=art==13?-.37f:art==5?-.72f:-.75f;
        if(art==62 || art==67) tilt+=PI;
        float wide=min(w,h)*factor,high=max(w,h)*factor;
        float scaleY=art==13?.96f:.81f;
        float scaleX=art==67?1.53f:art==15 || art==61?2.28f:art==62?1.82f:art==3 || art==12?1.34f:1.14f;
        int start=dl->VtxBuffer.Size;
        icon(art,x,y,1,tilt);
        float a=angle+(side?PI/2:0);
        for(int i=start;i<dl->VtxBuffer.Size;i++){
            auto &pos=dl->VtxBuffer[i].pos;
            float u=(pos.x-x)*wide*scaleX,v=(pos.y-y)*high*scaleY;
            pos={x+u*cosf(a)-v*sinf(a),y+u*sinf(a)+v*cosf(a)};
        }
    }else icon(art,x,y,min(w,h)*factor,angle);
    if(coin(p.id) || (g["Use"].empty() && g["Skill"].is_null() && !g.value("Bank",false))) return;
    float stroke=clamp(min(w,h)*.07f,1.45f,3.4f);
    float rw=r.w-2*stroke,rh=r.h-2*stroke;
    if(rw<=0 || rh<=0)return;
    R rim=center(r.cx(),r.cy(),rw,rh);
    box(rim,0,rgb(0x103b31),stroke,stroke+1.4f);
    box(rim,0,rgb(0x36d974),stroke,stroke);
    float perimeter=2*(rw+rh);
    auto point=[&](float offset){
        float t=fmodf(now*.62f+1-offset,1.f)*perimeter;
        return P{rim.x+clamp(min(t,2*rw+rh-t),0.f,rw),
                 rim.y+clamp(min(t-rw,perimeter-t),0.f,rh)};
    };
    for(int i=0;i<32;++i){
        float t=i/32.f;
        P a=point((32-i)*.009f),b=point((31-i)*.009f);
        dl->AddLine(a,b,rgb(0x9aff84,int(55*t)),stroke*3);
        dl->AddLine(a,b,rgb(0xeaffad,int(255*t*t)),stroke*1.24f);
    }
    P light=point(0);
    for(int i=4;i>0;--i)circle(light.x,light.y,stroke*i,rgb(0xaaff71,48));
    circle(light.x,light.y,stroke*1.4f,rgb(0xffffde));
}
// Keep preview and combat on the same periodic animation clock.
#include "dice_art.hpp"
void pad(float x, float y) {
    circle(x, y - 4, 7, brown);
    circle(x, y - 4, 4, gold);
    box({x - 9, y - 3, 18, 13}, gold, brown, 3);
    circle(x, y + 2, 2, brown);
}
void slotDropdown(J &, int, R);
#include "keywords.hpp"
void need(J &t, float x, float y, float s, bool stack = false) {
    auto a = split(txt(t, "Rule"), '&');
    for (int j = 0; j < a.size(); j++) {
        float offset = (j - (a.size() - 1) * .5f) * (s + (stack ? 2 : 5));
        float cx = x + (stack ? 0 : offset);
        float ySlot = y + (stack ? offset : 0);
        box(center(cx, ySlot, s, s), rgb(0xedd5a4), rgb(0xab794f), 7);
        string label=a[j]=="Any"?"?":a[j]=="Double"?"Pair":a[j];
        text(label,cx,ySlot,s*(label.size()==1?.77f:.63f),brown,s*.88f);
        if (t.value("LockMask", 0) & (1 << j))
            pad(cx + s * .42f, ySlot - s * .4f);
        if (studio)
            slotDropdown(t, j, center(cx, ySlot, s, s));
    }
}

