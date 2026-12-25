#pragma once
void icon(int id, float x, float y, float w, float angle = 0, bool actor = false, Ink color = 0xffffffff,
          float stretch = 1) {
    R bounds=center(x,y,w,w*stretch);
    if(actor)return sprite("actors",id,bounds,angle,color);
    if(id!=28){
        if(!valid(art::current.icons,id))return;
        auto &a=art::current.icons[id];
        return sprite(a.sheet,a.cell,bounds,angle,color);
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

}
enum class HeroPose { Neutral, Attacking, Damaged };
R heroPoseBounds(int spriteId, HeroPose pose, float x, float y, float size, float stretch, float angle) {
    auto &h=art::current.heroes.at(spriteId);
    float width=size*(pose==HeroPose::Attacking?h.attack.scale:pose==HeroPose::Damaged?h.damage.scale:100)/100.f;
    // Set-RevisedHero places the baseline 17 px above the bottom of a 398 px cell.
    // Scale around that point in local coordinates, including during recoil.
    float shift=(width-size)*stretch*(.5f-17.f/398.f);
    return center(x+shift*sinf(angle),y-shift*cosf(angle),width,width*stretch);
}
void portrait(int id, float x, float y, float size, float angle = 0, float stretch = 1,
              Ink color = 0xffffffff, bool reverse = false, HeroPose pose = HeroPose::Neutral) {
    int overrideId = cls(id).value("Sprite", -1);
    if (overrideId >= 0)
        id = overrideId;
    auto &h=art::current.heroes.at(id);
    auto &a=pose==HeroPose::Attacking?h.attack:pose==HeroPose::Damaged?h.damage:h.neutral;
    sprite(a.sheet,a.cell,heroPoseBounds(id,pose,x,y,size,stretch,angle),angle,color,reverse);
}
void cryptSprite(int n,float x,float y,float size,float angle=0,Ink tint=0xffffffff,float stretch=1){
    sprite("cryptfolk",n,center(x,y,size,size*stretch),angle,tint);
}
void bogrin(float x,float y,float size){cryptSprite(6,x,y,size);}
string floorScene(){
    return view==Play?txt(floorDef(game.floor),"Background"):"hall";
}
