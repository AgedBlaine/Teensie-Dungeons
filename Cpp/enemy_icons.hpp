#pragma once
namespace enemyIcons {
// Negative IDs are drawn in the same 43-unit space as the atlas icons.
enum Symbol { Bola=-1, Beak=-2, Drop=-3, Flame=-4, Bolt=-5, Spade=-6,
              Note=-7, Discord=-8, Frost=-9, Wave=-10, EmberFist=-11, Spark=-12, Crown=-13, Tongue=-14, Vine=-15, Thread=-16 };
int select(const J &t){
    auto &art=::art::current.techniques;
    auto it=art.find(t.value("Name",""));
    if(it!=art.end())return it->second;
    auto &effects=::art::current.effects;
    for(auto &e:t.at("Effects")){
        auto a=effects.find(e.value("Kind",""));
        if(a!=effects.end())return a->second;
    }
    return 24;
}
void draw(int id,float x,float y){
    if(id>=0){icon(id,x,y,43);return;}
    sprite("enemytech",-id-1,center(x,y,43,43));
}
}
