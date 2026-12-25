#pragma once
namespace art {
struct Pose {string sheet;int cell=0,scale=100;};
struct Hero {string name;Pose neutral,attack,damage;int hue;};
struct Registry {
    vector<Hero> heroes;
    vector<Pose> icons;
    map<string,int> techniques,effects;
};
Registry current;
const VS hues={"Ivory","Red","Green","Blue","Gold","Pink","Gray","Radiant","Ice","Rage"};
}
