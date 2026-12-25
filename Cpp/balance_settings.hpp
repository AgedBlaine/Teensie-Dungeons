#pragma once
struct Setting {string key,label;int lo,hi;};
inline const vector<Setting> settings={
    {"Paths","Paths before boss",1,7},{"CampPath","Camp option",1,7},{"PathDice","Base path dice",1,6},
    {"MajorHealth","Major extra HP",0,999},{"MajorArmor","Major extra armor",0,99},
    {"MajorEnemies","Major enemies",1,4},{"MinorMax","Max minor enemies",1,4},
    {"EquipmentStock","Gear for sale",0,6},{"ConsumableStock","Supplies for sale",0,6},
    {"MinorGold","Minor base gold",0,99},{"MinorGrowth","Minor gold / floor",0,99},
    {"MinorVariance","Minor extra roll",0,99},{"MajorGold","Major base gold",0,99},
    {"MajorGrowth","Major gold / floor",0,99},{"Loot","Regular loot",0,12},{"BossLoot","Boss loot",0,12}
};
