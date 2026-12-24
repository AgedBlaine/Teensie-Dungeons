#pragma once
namespace enemyIcons {
// Negative IDs are drawn in the same 43-unit space as the atlas icons.
enum Symbol { Bola=-1, Beak=-2, Drop=-3, Flame=-4, Bolt=-5, Spade=-6,
              Note=-7, Discord=-8, Frost=-9, Wave=-10, EmberFist=-11, Spark=-12, Crown=-13, Tongue=-14, Vine=-15, Thread=-16 };
int select(const J &t){
    static const map<string,int> art={
        {"Axe Chop",12},{"Shield Jab",1},{"Backstab",36},{"Quick Cut",18},
        {"Cinder Hex",83},{"Spark",Spark},{"Royal Smash",3},{"Crown Strike",Crown},{"Bash",40},
        {"Dissolve",48},{"Undermine",Spade},{"Peck",Beak},{"Envenom",26},
        {"Shield Heavy!",51},{"Slam",40},{"Nibble",47},{"Bola",Bola},{"Shortsword",61},
        {"Glare",55},{"Bite",21},{"Tail Swipe",39},{"Crush!",3},{"Smash!",84},{"Shatter!!",31},
        {"Inferno",Flame},{"Trick",42},{"Sling Fire",14},{"Whelm",Wave},{"Drown",Drop},
        {"Burdening Curse",10},{"Photosynthesize",80},{"Poisonous Barb",23},{"Whorl",25},
        {"Breeze",88},{"Spray",Drop},{"Rampant Growth",80},{"Lash",Vine},
        {"Siphon Near",47},{"Siphon Far",24},{"Chomp!",21},{"Rollout",Flame},
        {"Waterfall",Wave},{"Lightning",Bolt},{"Flaming Fist",EmberFist},{"Earthen Summons",58},
        {"Ward",33},{"Haunt",57},{"Lick",Tongue},{"Shame",55},{"Hide",43},{"Fear",50},
        {"Claw",27},{"Death Knell",81},{"Bell Bash",81},{"Candlelight",90},{"Evil Eye",55},
        {"Cold Feet",Frost},{"Last Dance",35},{"Shovel Swing",Spade},{"Rotting Bite",23},
        {"Red Thread",Thread},{"Unravel",76},{"Chorus of Agony",45},{"Bloodcurdle",46},
        {"Discord",Discord},{"Final Note",Note}
    };
    auto it=art.find(t.value("Name",""));
    if(it!=art.end())return it->second;
    static const map<string,int> effects={{"Heal",2},{"Ward",33},{"Armor",51},{"Poison",26},
        {"Burn",Flame},{"Bleed",46},{"Stun",Spark},{"Chilly",Frost},{"Enfeeble",10},
        {"Push",25},{"Pull",Bola},{"Pierce",15},{"Summon",57},{"Empower",41},{"Damage",0}};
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
