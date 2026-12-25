#pragma once
#include "balance_settings.hpp"
const map<string,VS> passiveOptions={
    {"Attack",{"Pierce","Damage"}},{"Battle start",{"Armor","Ward","Heal","Reroll"}},
    {"Turn start",{"Armor","Ward","Heal","Reroll"}},{"Roll",{"Golden die"}},
    {"Spend a six",{"Ward"}},{"Flip refund",{"Reroll"}},{"Apply poison",{"Poison"}},
    {"Purge ally",{"Ward"}},{"Unlock die",{"Purge"}},{"Pull closer",{"Ward"}},
    {"Push or pull",{"Break armor"}},{"Flurry",{"Ward"}},{"Lock die",{"Burn all"}},
    {"Ally spends loan",{"Ward"}},{"Swap allies",{"Ward","Quills"}},
    {"Poisoned foe falls",{"Transfer poison"}},{"Pull to front",{"Gold"}},
    {"Shopping",{"Discount"}},{"Initiative",{"Initiative"}}};
VS passiveConditions(string trigger){
    if(trigger=="Shopping")return {"Always","First purchase"};
    if(trigger=="Battle start")return {"Always","Front rank","Rear rank"};
    return {"Always","Front rank","Rear rank","Opening round"};
}
VS passiveFrequencies(string trigger,string effect){
    if(trigger=="Swap allies")return effect=="Ward"?VS{"Per turn"}:VS{"Per round"};
    if(trigger=="Ally spends loan")return {"Per round"};
    if(trigger=="Lock die" || trigger=="Pull to front")return {"Per battle"};
    if(trigger=="Attack")return {"Per target","Per hit"};
    if(trigger=="Shopping")return {"Per purchase"};
    if(trigger=="Battle start")return {"Per battle"};
    if(trigger=="Turn start")return {"Per turn"};
    if(trigger=="Initiative" || trigger=="Roll")return {"Per roll"};
    return {"Per event"};
}
void validatePassive(const J &p){
    auto trigger=txt(p,"Trigger");
    require(passiveOptions.count(trigger) && has(passiveOptions.at(trigger),txt(p,"Effect")) &&
        has(passiveConditions(trigger),txt(p,"Condition")) && has(passiveFrequencies(trigger,txt(p,"Effect")),txt(p,"Frequency")) &&
        p.at("Amount").is_number_integer() && p.at("Amount")>=1 && p.at("Amount")<=99 &&
        (trigger!="Roll" || p.at("Amount")<=6),"Invalid passive rule");
}
void configureRules(){
    auto &d=dungeon();
    for(auto &entry:settings)require(d.at(entry.key).is_number_integer() && d.at(entry.key)>=entry.lo && d.at(entry.key)<=entry.hi,"Check "+entry.label);
    require(d.at("CampPath")<=d.at("Paths"),"Camp must be on an available path");
    require(d.at("EquipmentStock").get<int>()+d.at("ConsumableStock").get<int>()<=6,"The shop has six slots");
    for(auto &g:dataSet.at("Gear")){
        for(auto key:{"InShop","InLoot"})require(!g.contains(key) || g.at(key).is_boolean(),"Invalid gear eligibility");
        if(g.contains("Passive"))require(!g.contains("Trait") && g.at("Use").empty(),"Custom passives require non-consumable gear without a trait");
    }
    for(auto &p:dataSet.at("Passives"))validatePassive(p);
    for(auto &g:dataSet.at("Gear"))if(g.contains("Passive"))validatePassive(g.at("Passive"));
    for(auto &name:conditions){
        auto &rule=dataSet.at("Statuses").at(name);
        require(rule.at("Purgeable").is_boolean() && has(VS{"Keep","Clear","Decay","Roll"},txt(rule,"Recovery")),"Check recovery for "+name);
        if(rule.at("Recovery")=="Decay")require(rule.at("Decay").is_number_integer() && rule.at("Decay")>0,"Invalid decay");
        int cap=rule.at("Cap");
        require(cap>=0 && cap<=6 && (cap || name=="Poison" || name=="Burn"),"Status cap for "+name);
    }
    require(burnDamage()>=0 && burnDamage()<=99,"Invalid burn cost");
    auto groups=dataSet.at("Effects").get<vector<pair<string,VS>>>();
    VS listed;
    for(auto &[group,items]:groups)for(auto &id:items)listed.push_back(id);
    require(is_permutation(listed.begin(),listed.end(),effects.begin(),effects.end()),"Unknown, duplicate or missing effect");
    VS weather;
    for(auto &[name,p]:dataSet.at("Presentation").at("Weather").items()){
        require(has(VS{"None","Embers","Rain","Snow"},txt(p,"Type")) && p.at("Count").is_number_integer() &&
            p.at("Count")>=0 && p.at("Count")<=500 && p.value("Speed",0.f)>=0 && p.value("Speed",0.f)<=10,"Invalid weather preset "+name);
        if(p.at("Type")=="Snow")for(float side:p.at("Braziers"))require(side>=0 && side<=1,"Invalid brazier position");
        weather.push_back(name);
    }
    for(auto &[key,value]:animation().items())require(value.is_number() && value>=.001 && value<=500,"Check animation "+key);
    effectGroupsMenu=move(groups);weatherTypes=move(weather);
}
