#pragma once
#include "network.hpp"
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
ImFont *title,*studioFont;
array<ImFont*,4> numerals;
map<string, Texture2D> textures;
#include "audio.hpp"
bool over(R b) { return mouse.x >= b.x && mouse.x < b.x + b.w && mouse.y >= b.y && mouse.y < b.y + b.h; }
bool click(R b, bool audible=true) {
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
void icon(int id, float x, float y, float w, float angle = 0, bool actor = false, Ink color = 0xffffffff,
          float stretch = 1) {
    if(!actor && id>=72 && id<=92){
        int n=id-72;
        float a=n%7/7.f,b=n/7/3.f;
        image("classgear",center(x,y,w,w*stretch),{a+.001f,b+.001f},{a+1.f/7-.001f,b+1.f/3-.001f},angle,color);
        return;
    }
    if(!actor && id>=29 && id<=71){
        int n=id-29;
        float a=(n%8)/8.f,b=(n/8)/6.f;
        image("abilities",center(x,y,w,w*stretch),{a+.001f,b+.001f},{a+.124f,b+1.f/6-.001f},angle,color);
        return;
    }
    if (id == 28 && !actor) {
        float s = w / 100;
        auto dot = [&](float a, float b, float r, Ink c) {
            circle(x + s * (a * cosf(angle) - b * sinf(angle)), y + s * (a * sinf(angle) + b * cosf(angle)),
                   s * r, c);
        };
        for (int a : {-17, 19})
            dot(a, 32, 11, ink);
        dot(38, 0, 8, rgb(0xff8e9a));
        dot(0, 5, 41, ink);
        dot(0, 5, 38, rgb(0xd44970));
        dot(-3, 1, 34, rgb(0xff97ac));
        dot(-22, -24, 12, rgb(0xffadbc));
        dot(3, -33, 14, ink);
        dot(3, -33, 11, gold);
        dot(3, -33, 7, rgb(0xd97e20));
        dot(-14, -6, 6, ink);
        dot(-15, -8, 2, cream);
        dot(-33, 9, 15, ink);
        dot(-33, 9, 12, rgb(0xffc0ca));
        dot(-37, 8, 3, brown);
        dot(-29, 8, 3, brown);
        dot(0, 6, 5, rgb(0xfc6686));
        return;
    }
    bool extra = !actor && id >= 12;
    if (extra)
        id -= 12;
    int rows = actor ? 2 : extra ? 4 : 3;
    float a = (id % 4) / 4.f, b = (id / 4) / float(rows);
    image(actor   ? "actors"
          : extra ? "gear"
                  : "icons",
          center(x, y, w, w * stretch), {a + .001f, b + .001f}, {a + (actor && id==6 ? .236f : .249f), b + 1.f / rows - .001f}, angle,
          color);
}
void portrait(int id, float x, float y, float size, float angle = 0, float stretch = 1,
              Ink color = 0xffffffff, bool reverse = false) {
    int sprite = cls(id).value("Sprite", -1);
    if (sprite >= 0)
        id = sprite;
    const map<int, string> special = {{2, "beetle"}, {4, "weasel"}, {13, "frog"}, {15, "bat"}};
    string key = id < 10 ? "party0" : "party1";
    P a{0, 0}, b{1, 1};
    if (special.count(id))
        key = special.at(id);
    else {
        int cuts[][6] = {{0, 411, 796, 1197, 1577, 1975},
                         {0, 394, 785, 1181, 1594, 1974},
                         {0, 397, 803, 1166, 1599, 1974}};
        auto c = cuts[id < 10 ? 0 : id < 15 ? 1 : 2];
        float w = textures[key].width;
        a = {(c[id % 5] + 1) / w, (id % 10 >= 5 ? .501f : .001f)};
        b = {(c[id % 5 + 1] - 1) / w, a.y + .498f};
    }
    if (reverse)
        swap(a.x, b.x);
    image(key, center(x, y, size, size * stretch), a, b, angle, color);
    if (id == 2) {
        float dx=size*.293f*(reverse ? -1 : 1), dy=-size*.17f*stretch;
        image("fire",center(x+dx*cosf(angle)-dy*sinf(angle),y+dx*sinf(angle)+dy*cosf(angle),
              size*.34f,size*.414f*stretch),a,b,angle,color);
    }
}
void bogrin(float x, float y, float size) {
    float r = size / 2;
    for (int sign : {-1, 1}) {
        dl->AddTriangleFilled({x + sign * r, y - .86f * r}, {x, y}, {x + sign * r * .5f, y + .2f * r}, ink);
    }
    circle(x, y + r * .41f, r * .55f, ink);
    circle(x, y + r * .52f, r * .39f, rgb(0x823741));
    circle(x, y + r * .58f, r * .17f, gold);
    circle(x, y - r * .14f, r * .7f, ink);
    circle(x, y - r * .14f, r * .61f, rgb(0x282438));
    for (int sign : {-1, 1}) {
        float a = x + sign * r * .29f;
        circle(a, y - r * .15f, r * .21f, ink);
        circle(a, y - r * .15f, r * .15f, rgb(0xff4934));
        circle(a - r * .04f, y - r * .2f, r * .047f, cream);
        circle(x + sign * r * .53f, y + r * .46f, r * .21f, ink);
    }
    dl->AddTriangleFilled({x - .2f * r, y + .05f * r}, {x + .2f * r, y + .05f * r}, {x, y + .3f * r}, gold);
}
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
    static constexpr DieHue colors[]={
        Red,Red,Blue,Green,Green,Red,Green,Blue,Blue,Gold,
        Pink,Gray,Red,Gray,Pink,Gray,Blue,Gold,Gray,Pink
    };
    return animal>=0 && animal<20 ? colors[animal] : Ivory;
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
    if(art>=72 && art<=92){
        // New sheets are upright. Preserve their long axis when a piece rotates.
        static constexpr float aspect[]={.57f,1.76f,.82f,1.42f,.58f,.88f,.78f,1.31f,1.08f,.83f,1.36f,1.03f,
                                        .63f,.61f,1.34f,1.04f,1.48f,.85f,.68f,1.03f,.76f};
        float ratio=aspect[art-72];
        float sx=w*max(1.f,1/ratio),sy=h*max(1.f,ratio);
        float limit=min(sx,sy)*1.45f;
        icon(art,x,y,min(sx,limit)*factor,angle,false,0xffffffff,min(sy,limit)/min(sx,limit));
    }else if(w>h*1.4f || h>w*1.4f){
        bool side=w>h;
        float tilt=art==1 || art==52?0:art==13?-.37f:art==5?-.72f:-.75f;
        if(art==62 || art==67) tilt+=PI;
        float wide=min(w,h)*factor,high=max(w,h)*factor;
        float scaleY=art==1 || art==52?1.06f:art==13?.96f:.81f;
        float scaleX=art==67?1.53f:art==15 || art==61?2.28f:art==62?1.82f:art==3 || art==12?1.34f:art==1?1.1f:1.14f;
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
    float dot=clamp(min(w,h)*.055f,1.2f,3.f),rw=r.w-2*dot,rh=r.h-2*dot;
    float perimeter=2*(rw+rh);
    int n=max(6,int(perimeter/(dot*3.7f)));
    for(int j=0;j<n;j++){
        float t=fmodf(j*perimeter/n+now*dot*9,perimeter);
        float px=r.x+dot+clamp(min(t,2*rw+rh-t),0.f,rw);
        float py=r.y+dot+clamp(min(t-rw,perimeter-t),0.f,rh);
        circle(px,py,dot*1.32f,rgb(0x10432d));
        circle(px,py,dot,rgb(0x75ff99));
    }
}
// Keep preview and combat on the same periodic animation clock.
namespace affliction {
constexpr int frames=118;
constexpr float seconds=frames*.04f;
float angle(float time){ return fmodf(time,seconds)*(2*PI/seconds); }
float cycle(float a){ return fmodf(a/(2*PI),1.f); }

// Closed shapes share the die art's dark keyline, midtone and lit edge.
void paint(Ink fill,Ink edge=0,float weight=0){
    const auto &path=dl->_Path;
    dl->AddConcavePolyFilled(path.Data,path.Size,fill);
    if(weight>0) dl->AddPolyline(path.Data,path.Size,edge,ImDrawFlags_Closed,max(.8f,weight));
    dl->PathClear();
}
void drop(float x,float y,float r,bool ice){
    if(r<.6f) return;
    auto p=[=](float u,float v){return P{x+r*u,y+r*v};};
    dl->PathLineTo(p(-.18f,-2.15f));
    dl->PathBezierCubicCurveTo(p(.12f,-1.72f),p(1,-.87f),p(1,0),6);
    dl->PathBezierCubicCurveTo(p(1,1.24f),p(-1,1.33f),p(-1,0),9);
    dl->PathBezierCubicCurveTo(p(-1,-.72f),p(-.24f,-1.32f),p(-.18f,-2.09f),6);
    paint(rgb(ice?0x1376bd:0x920326),rgb(ice?0x191934:0x460721),r*.34f);
    circle(x-r*.12f,y-r*.19f,r*.69f,rgb(ice?0x56dafa:0xfb1731));
    circle(x-r*.35f,y-r*.43f,r*.25f,rgb(0xfff6ee));
}
void star(float x,float y,float r,float rotation,bool sparkle){
    if(r<.85f) return;
    int n=sparkle?4:5;
    for(int j=0;j<2*n;++j){
        float a=rotation+j*PI/n, l=j%2?r*(sparkle?.36f:.55f):r;
        float height=sparkle?1.23f:1;
        auto tip=[&](float offset){
            return P{x+l*cosf(a+offset),y+l*sinf(a+offset)*height};
        };
        if(j%2) dl->PathLineTo(tip(0));
        else {
            dl->PathLineTo(tip(-.072f));
            dl->PathLineTo(tip(.072f));
        }
    }
    paint(rgb(0xffab13),rgb(0x80340b),r*.23f);
    for(int j=0;j<2*n;++j){
        float a=rotation+j*PI/n, l=j%2?r*(sparkle?.3f:.44f):r*.78f;
        dl->PathLineTo({x+l*cosf(a),y+l*sinf(a)*(sparkle?1.23f:1)-.08f*r});
    }
    paint(rgb(0xffed60));
    circle(x-.1f*r,y-.27f*r,.21f*r,cream);
}

// A curved tongue with a rolling shoulder, a curling tip and a hot inner core.
void flame(float x,float y,float w,float h,float bend){
    auto p=[=](float u,float v){return P{x+w*(u+bend*v*v),y-h*v};};
    dl->PathLineTo(p(-.96f,.08f));
    dl->PathBezierCubicCurveTo(p(-1.38f,.49f),p(.12f,.52f),p(-.22f,.94f),7);
    dl->PathBezierCubicCurveTo(p(-.36f,1.17f),p(.75f,.81f),p(.49f,.49f),7);
    dl->PathBezierCubicCurveTo(p(.35f,.27f),p(.99f,.59f),p(.94f,.26f),6);
    dl->PathBezierCubicCurveTo(p(1.28f,-.27f),p(-.57f,-.34f),p(-.94f,.06f),8);
    paint(rgb(0xdb2611),rgb(0x67102a),w*.15f);
    dl->PathLineTo(p(-.72f,.03f));
    dl->PathBezierCubicCurveTo(p(-1,.36f),p(.26f,.48f),p(.06f,.8f),7);
    dl->PathBezierCubicCurveTo(p(.76f,.52f),p(-.06f,.19f),p(.74f,.35f),7);
    dl->PathBezierCubicCurveTo(p(.99f,-.14f),p(-.28f,-.28f),p(-.72f,.02f),7);
    paint(rgb(0xff8611));
    dl->PathLineTo(p(-.5f,0));
    dl->PathBezierCubicCurveTo(p(-.57f,.27f),p(.06f,.28f),p(.05f,.51f),6);
    dl->PathBezierCubicCurveTo(p(.5f,.27f),p(.81f,-.19f),p(-.48f,-.01f),7);
    paint(rgb(0xffec58));
    circle(x,y,.24f*w,rgb(0xfff9bc));
}

// Vary depth, thickness and curl around a rounded-square orbit. The leading
// end disappears behind the die while the trailing ribbon spills over its rim.
void shadows(float x,float y,float size,float a,bool behind){
    constexpr int n=32;
    for(int side:{-1,1}){
        P outer[n+1],inner[n+1],light[n+1];
        for(int k=0;k<=n;k++){
            float t=float(k)/n, u=a+t*(behind?1.5f:2.46f)+(behind?2.32f:0);
            float c=cosf(u),s=sinf(u);
            float curve=sqrtf(sqrtf(c*c*c*c+s*s*s*s));
            float wave=sinf(13*t-a*3)+.38f*sinf(21*t+a*2);
            float radius=(behind?.38f:.367f)+.041f*wave;
            float width=(.054f+.012f*cosf(15*t+a*4))*sinf(t*PI);
            auto point=[&](float d){
                float r=size*side*(radius+d*width)/curve;
                return P{x+c*r,y+s*r};
            };
            outer[k]=point(1);
            inner[k]=point(-1);
            light[k]=point(.46f);
        }
        dl->PathLineTo(outer[0]);
        for(int j=1;j<=n;j++) dl->PathLineTo(outer[j]);
        for(int j=n-1;j>0;j--) dl->PathLineTo(inner[j]);
        paint(rgb(behind?0x392e55:0x50416e),rgb(0x160f2d),size*.022f);
        dl->AddPolyline(light+6,n-11,rgb(behind?0x665283:0x9a88b7),0,size*.022f);
        if(!behind) dl->AddPolyline(light+10,6,rgb(0xccc1da),0,size*.012f);
    }
}
} // namespace affliction

// Stay behind the rolling faces. Slotted dice keep their fire at the sides.
void flameRing(float x,float y,float s,float time,bool slotted=false){
    float a=affliction::angle(time);
    for(int j=0;j<10;j++)
        circle(x,y,s*(.79f-.024f*j),rgb(0xff5016,5+j*2));
    for(int j=0;j<5;j++){
        float f=a*5+j*2.6f;
        float px=x+s*(slotted?(j%2?-.49f:.49f):.245f*(j-2));
        float py=y+s*(slotted?.3f-.16f*j:-.44f+.045f*abs(j-2));
        float h=(slotted?.33f:.54f-.068f*abs(j-2))+.065f*sinf(f)+.03f*sinf(2*f);
        affliction::flame(px,py,s*(slotted?.16f:.2f),s*h,.62f*sinf(3*a+j*1.7f));
    }
    for(int j=0;j<4;j++){
        float t=affliction::cycle(5*a+j*1.67f);
        float px=x+s*(j%2?1:-1)*((slotted?.67f:.44f)+.1f*sinf(5*t+j));
        float py=y-s*((slotted?-.2f:.63f)+.52f*t);
        float r=s*.041f*sinf(PI*t);
        if(r<.65f) continue;
        circle(px,py,r*1.33f,rgb(0x76142a));
        circle(px,py,r,rgb(0xff7d14));
        circle(px,py-r*.16f,r*.59f,rgb(0xfff16f));
    }
}
void statusMotion(int kind,float x,float y,float size,float a){
    float r=size*.42f;
    if(kind==0){
        float u=a*3;
        P path[15];
        for(int j=0;j<15;j++){
            float t=u-.08f*(14-j);
            path[j]={x+r*cosf(t),y-r*(.85f+.28f*sinf(t))};
        }
        dl->AddPolyline(path,15,rgb(0x71320c),0,r*.135f);
        dl->AddPolyline(path,15,gold,0,r*.072f);
        affliction::star(path[14].x,path[14].y,r*.296f,u,false);
    }else if(kind==1){
        // Blue-edged wind whorls skim the ice in opposite directions.
        for(int k=0;k<2;k++){
            float t=affliction::cycle(3*a+k*PI), f=sinf(PI*t);
            if(f<.09f) continue;
            float dir=k?1:-1;
            float cx=x+dir*r*(2*t-1), cy=y+dir*r*(.96f+.105f*sinf(2*PI*t));
            P path[23];
            for(int j=0;j<23;j++){
                float u=j/22.f, angle=PI*(.5f-2.05f*u);
                float w=r*f*(.245f-.2f*u);
                path[j]={cx+dir*(cosf(angle)*w-.75f*r*f*powf(1-u,9)),cy+dir*sinf(angle)*w};
            }
            dl->AddPolyline(path,23,rgb(0x133863),0,.139f*r*f);
            dl->AddPolyline(path,23,rgb(0x71cfff),0,.089f*r*f);
            dl->AddPolyline(path,23,rgb(0xf2ffff),0,.043f*r*f);
        }
    }else if(kind==4){
        affliction::shadows(x,y,size,a,false);
        float t=affliction::cycle(a*2);
        affliction::drop(x+.84f*r,y+r*(-.18f+.94f*t*t),.184f*r*sinf(PI*t),true);
    }else if(kind==5){
        for(int k=0;k<4;k++){
            float u=k*PI/2+a;
            float l=.154f+.116f*sinf(4*a+2*k);
            affliction::star(x+r*cosf(u),y+r*sinf(u),r*l,.17f*sinf(3*a+k),true);
        }
    }else if(kind==2 || kind==3 || kind==6){
        for(int k=0;k<3;k++){
            float t=affliction::cycle(a*(kind==6?2:4)+k*2.1f);
            float dir=k==1?-1:1;
            float px=x+r*dir*(.81f+.078f*sinf(6*t+k));
            float py=y+r*(kind==2?.84f-t*1.96f:-.61f+t*1.59f);
            float w=r*(k==2?.119f:.162f)*sinf(PI*t);
            if(w<.58f) continue;
            if(kind==2){
                circle(px,py,w*1.14f,rgb(0x3c0955));
                circle(px,py,w*.89f,rgb(0x8909b3));
                circle(px-w*.1f,py-w*.17f,w*.66f,rgb(0xdb3cfc));
                circle(px-w*.31f,py-w*.37f,w*.26f,cream);
            }else if(kind==3){
                affliction::drop(px,py,w,false);
            }else{
                // Beveled flakes break off and tumble down the sides.
                px+=dir*r*t*.37f;
                float c=cosf(t*4),s=sinf(t*4);
                auto p=[&](float u,float v){return P{px+w*(c*u-s*v),py+w*(s*u+c*v)};};
                for(P v:{p(-1,-.3f),p(.13f,-1),p(.86f,-.5f),p(.55f,.79f),p(-.72f,.71f)})
                    dl->PathLineTo(v);
                affliction::paint(rgb(0x686671),ink,w*.32f);
                dl->AddTriangleFilled(p(-.8f,-.21f),p(.13f,-.79f),p(.62f,-.4f),rgb(0xd4d4db));
            }
        }
    }
}
void combatDie(int i,float x,float y,float s,int v,Q q){
    bool empowered=i<game.nativeDice && i>=game.nativeDice-game.empoweredCount;
    bool cold=valid(game.frozen,i) && game.frozen[i];
    float time=now+i*1.37f;
    if(game.burning(i)) flameRing(x,y,s,time,game.assigned(i));
    if(game.borrowed(i)){
        auto &loan=game.loans[i-game.nativeDice];
        loanHeart(x,y,s,v,classHue(loan.animal,loan.form),cold);
        return;
    }
    if(empowered){
        for(int j=0;j<14;++j)
            circle(x,y,s*(.94f-.027f*j+.045f*sinf(time*4)),rgb(0xffc627,6+j*2));
    }
    bool rage=i==game.rageIndex;
    float pulse=.5f+.5f*sinf(time*5);
    if(rage){
        for(int j=0;j<10;++j)
            circle(x,y,s*(.68f+.13f*pulse-.018f*j),rgb(0xff1724,9+int(14*pulse)));
        s*=1+.052f*pulse;
    }
    die(x,y,s,v,q,false,rage?DieHue::Rage:cold?DieHue::Ice:empowered?DieHue::Radiant:actorHue());
    if(rage){
        float cx=x+.43f*s,cy=y-.46f*s,r=s*(.15f+.036f*pulse);
        for(int pass=0;pass<3;++pass) for(int a:{-1,1}) for(int b:{-1,1}){
            Ink color=pass==0?ink:pass==1?cream:rgb(0xde0d21);
            dl->AddBezierQuadratic({cx+a*r*.23f,cy+b*r},{cx+a*r*.23f,cy+b*r*.23f},
                                   {cx+a*r,cy+b*r*.23f},color,r*(pass==0?.73f:pass==1?.53f:.31f),8);
        }
    }
    if(cold){
        // Six branching crystal arms at the corner leave the pips readable.
        for(int j=0;j<6;++j){
            float a=j*PI/3+.15f,c=cosf(a),b=sinf(a);
            auto point=[&](float u,float w){return P{x+s*(.44f+c*u-b*w),y+s*(-.41f+b*u+c*w)};};
            for(int pass=0;pass<2;++pass){
                Ink col=pass?rgb(0xf5ffff):rgb(0x358bb8);
                float stroke=max(1.f,s*(pass?.033f:.071f));
                dl->AddLine(point(0,0),point(.22f,0),col,stroke);
                for(int side:{-1,1}) dl->AddLine(point(.11f,0),point(.165f,.065f*side),col,stroke);
            }
        }
    }
    if(empowered) for(int j=0;j<4;++j){
        float p=fmodf(time*.78f+j*.25f,1.f), pulse=sinf(PI*p);
        float a=x+s*((j%2?.64f:-.64f)+.12f*sinf(time*3+j)), b=y+s*(.38f-1.37f*p);
        float r=s*(.033f+.032f*pulse);
        if(game.giftedRoll){
            for(int pass=0;pass<2;++pass){
                Ink col=rgb(pass?0xff7395:0x922b55,int(255*pulse));
                float w=r*(pass?1.f:1.27f);
                for(int side:{-1,1}) circle(a+side*w*.73f,b,w,col);
                dl->AddTriangleFilled({a-w*1.6f,b+w*.48f},{a+w*1.6f,b+w*.48f},{a,b+w*2.13f},col);
            }
        }else{
            affliction::star(a,b,r*1.4f*pulse,.17f*sinf(3*time+j),true);
        }
    }
}
void d20(float x, float y, float radius, Q q, Ink tint) {
    int top = ico.top(q) - 1;
    // Transform shared vertices once. Draw every visible edge once with round
    // junctions instead of mitering individual triangles at grazing angles.
    array<P,12> screen;
    bool edge[12][12]{}, joint[12]{};
    auto pos = [&](V v) {
        V p=Vector3RotateByQuaternion(v,q);
        return P{x+p.x*radius/.66f,y+p.y*radius/.66f};
    };
    transform(ico.vertices.begin(),ico.vertices.end(),screen.begin(),pos);
    auto flags=dl->Flags;
    dl->Flags &= ~ImDrawListFlags_AntiAliasedFill;
    for (int j=0;j<20;++j) {
        V n=Vector3RotateByQuaternion(ico.normals[j],q);
        if (n.z<=0) continue;
        auto tri=ico.triangles[j];
        P a=screen[tri[0]], b=screen[tri[1]], c=screen[tri[2]];
        if((b.x-a.x)*(c.y-a.y)<(b.y-a.y)*(c.x-a.x)) swap(b,c);
        dl->AddTriangleFilled(a,b,c,tint);
        if(j!=top) dl->AddTriangleFilled(a,b,c,rgb(0x1c1038,int(170-90*n.z+45*n.y)));
        for(int k=0;k<3;++k) {
            int l=tri[k], r=tri[(k+1)%3];
            edge[min(l,r)][max(l,r)]=true;
            joint[l]=true;
        }
    }
    dl->Flags=flags;
    for(int pass=0;pass<2;++pass) {
        float width=max(1.f,radius*(pass ? .011f : .038f));
        Ink color=pass ? rgb(0xf1cba7) : ink;
        for(int i=0;i<12;++i) if(joint[i]) {
            for(int j=i+1;j<12;++j)
                if(edge[i][j]) dl->AddLine(screen[i],screen[j],color,width);
            dl->AddCircleFilled(screen[i],width*.5f,color,10);
        }
    }
    for(int j=0;j<20;++j) {
        auto n=Vector3RotateByQuaternion(ico.normals[j],q);
        if (n.z > .4f) {
            auto m = pos(ico.normals[j] * .52f);
            text(str(j + 1), m.x, m.y, radius * (j == top ? .39f : .176f),
                 j == top ? cream : rgb(0xffebde, 165), 120, true);
        }
    }
}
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
        text(a[j] == "Any" ? "?" : a[j] == "Double" ? "Pair" : a[j], cx, ySlot, s * .39f, brown, s - 4);
        if (t.value("LockMask", 0) & (1 << j))
            pad(cx + s * .42f, ySlot - s * .4f);
        if (studio)
            slotDropdown(t, j, center(cx, ySlot, s, s));
    }
}

