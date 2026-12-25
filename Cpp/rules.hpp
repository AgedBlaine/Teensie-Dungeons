#pragma once
#include "balance_settings.hpp"
#include "passive_schema.hpp"
const map<string,VS> builtInPassives={
    {"Attack",{"Pierce","Damage"}},{"Battle start",{"Armor","Ward","Heal","Reroll"}},
    {"Turn start",{"Armor","Ward","Heal","Reroll"}},{"Roll",{"Golden die","Fixed die"}},
    {"Spend a six",{"Ward"}},{"Flip refund",{"Reroll"}},{"Apply poison",{"Poison"}},
    {"Purge ally",{"Ward"}},{"Unlock die",{"Purge"}},{"Pull closer",{"Ward"}},
    {"Push or pull",{"Break armor"}},{"Lock die",{"Burn all","Set dice"}},
    {"Ally spends loan",{"Ward"}},{"Swap allies",{"Ward","Quills"}},
    {"Poisoned foe falls",{"Transfer poison"}},{"Pull to front",{"Gold"}},
    {"Health drops",{"Rage die"}},{"First attack",{"Bypass defense"}},{"Starting dice",{"Reroll dice"}},
    {"Armor block",{"Charge"}},{"Health cost",{"Charge"}},{"Advance",{"Charge"}},
    {"Spend doubles",{"Refund die","Decoy"}},{"Break last armor",{"Refund die"}},
    {"Transform",{"Ward","Armor","Reroll"}},{"Party drinks potion",{"Empty flask"}},
    {"Summon falls",{"Ward"}},{"Deploy summon",{"Act immediately"}},
    {"Shopping",{"Discount"}},{"Initiative",{"Initiative"}}};
auto passiveOptions=builtInPassives;
VS passiveConditions(string trigger){
    if(trigger=="Starting dice")return {"All odd","All even"};
    if(trigger=="Health drops" || trigger=="Armor block")return {"Always"};
    if(trigger=="Shopping")return {"Always","First purchase"};
    if(trigger=="Battle start")return {"Always","Front rank","Rear rank"};
    return {"Always","Front rank","Rear rank","Opening round"};
}
VS passiveFrequencies(string trigger,string effect){
    if(trigger=="Starting dice")return {"Per roll"};
    if(trigger=="Health drops" || trigger=="First attack" || trigger=="Transform")return {"Per battle"};
    if(trigger=="Deploy summon" || effect=="Decoy")return {"Per round","Per battle"};
    if(effect=="Refund die")return {"Per turn","Per round","Per battle"};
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
void validateRule(const J &p){
    string t=txt(p,"Trigger"),e=txt(p,"Effect");
    auto range=[&](string k,int lo,int hi){
        require(p.contains(k) && p.at(k).is_number_integer() && p.at(k)>=lo && p.at(k)<=hi,
                t+" / "+e+" requires "+k+" between "+str(lo)+" and "+str(hi));
    };
    require(passiveOptions.count(t) && has(passiveOptions.at(t),e),"Unsupported passive "+t+" / "+e);
    require(has(passiveConditions(t),txt(p,"Condition")) && has(passiveFrequencies(t,e),txt(p,"Frequency")),
            "Invalid condition or frequency for "+t);
    auto targets=passiveTargets(t,e);
    require((p.contains("Target") && has(targets,txt(p,"Target"))) || (!p.contains("Target") && targets.size()==1),
            "Invalid target for "+t+" / "+e);
    range("Amount",1,passiveLimit(e));
    VS fields={"Trigger","Condition","Effect","Target","Amount","Frequency"};
    if(t=="Health drops"){fields.push_back("Threshold");range("Threshold",1,100);}
    if(t=="Transform"){
        fields.push_back("Form");range("Form",0,int(dataSet.at("Summons").size())-1);
        require(petDef(p.at("Form")).value("Form",false),"Select a valid transformation");
    }
    if(t=="Summon falls"){fields.push_back("Source");require(has(wardSources,txt(p,"Source")),"Invalid Ward source");}
    if(e=="Decoy")require(any_of(dataSet.at("Summons").begin(),dataSet.at("Summons").end(),
        [](auto &s){return s.value("Decoy",false);}),"Add a Decoy summon first");
    if(e=="Charge"){
        fields.insert(fields.end(),{"Capacity","Activation","Reward","Required","Spend","Power","Reset"});
        range("Capacity",0,99);range("Required",1,p.value("Capacity",0)?p.value("Capacity",0):99);
        range("Spend",1,p.at("Required"));range("Power",1,99);
        require(has(activations,txt(p,"Activation")) && has(rewards,txt(p,"Reward")) && has(resets,txt(p,"Reset")),
                "Charge must activate on a hit and grant damage, an armor break or a piercing hit");
    }
    for(auto &[k,v]:p.items())require(has(fields,k),"Unsupported passive field "+k+" for "+t);
}
void validatePassive(const J &p){
    if(!p.contains("Rules")){validateRule(p);return;}
    auto &list=p.at("Rules");
    require(p.size()==1 && list.is_array() && !list.empty() && list.size()<=8,"Use 1 to 8 linked passive rules");
    set<string> seen;
    for(auto &r:list){
        validateRule(r);
        string key=txt(r,"Trigger")+"/"+(r.contains("Form")?str(r.at("Form")):txt(r,"Effect"));
        require(seen.insert(key).second,"Duplicate passive rule "+key);
    }
}
void configureRules(){
    auto options=builtInPassives;
    for(auto &[event,bonuses]:techRules().at("PassiveEvents").items()){
        require(!event.empty() && !options.contains(event) && bonuses.is_array() && !bonuses.empty(),"Invalid technique event "+event);
        for(auto &effect:bonuses){
            auto name=effect.get<string>();
            require(has(VS{"Ward","Armor","Heal","Reroll"},name) && !has(options[event],name),"Invalid bonus for "+event);
            options[event].push_back(name);
        }
    }
    passiveOptions=move(options);
    auto &d=dungeon();
    for(auto &entry:settings)require(d.at(entry.key).is_number_integer() && d.at(entry.key)>=entry.lo && d.at(entry.key)<=entry.hi,"Check "+entry.label);
    require(d.at("EndAfterFinal").is_boolean() && d.at("PreBossCamp").is_boolean(),"Check progression switches");
    require(d.at("BossRank")<=d.at("BossCount"),"Boss rank exceeds formation size");
    for(int depth=1;depth<=floorCount();++depth){
        const auto &row=floorDef(depth);
        for(auto &s:settings)bounded(row,s.key,s.lo,s.hi);
        bounded(row,"ScalingStarts",1,999);bounded(row,"FloorHealth",0,999);
        bounded(row,"FloorHeal",0,999);bounded(row,"CampHeal",0,100);
        require(!row.contains("PreBossCamp") || row.at("PreBossCamp").is_boolean(),"Check pre-boss camp");
        require(floorRule(depth,"GoldCap")+floorRule(depth,"FloorGold")<=25*goldStackLimit(),"Gold cap and floor bonus must fit in the chest");
        require(floorRule(depth,"BossRank")<=floorRule(depth,"BossCount"),"Check boss rank on floor "+str(depth));
        require(floorRule(depth,"EquipmentStock")+floorRule(depth,"ConsumableStock")<=6,"The shop has six slots");
    }
    require(d.at("CampPath")<=d.at("Paths"),"Camp must be on an available path");
    require(d.at("EquipmentStock").get<int>()+d.at("ConsumableStock").get<int>()<=6,"The shop has six slots");
    for(auto &g:dataSet.at("Gear")){
        for(string source:{"Shop","Loot"}){
            bounded(g,source+"Weight",1,999);bounded(g,source+"Start",1,999);bounded(g,source+"End",0,999);
            int last=g.value(source+"End",0);
            require(!last || last>=g.value(source+"Start",1),"Check "+source+" floor range");
        }
        for(auto key:{"InShop","InLoot","BossOnly"})require(!g.contains(key) || g.at(key).is_boolean(),"Invalid gear eligibility");
        if(g.contains("Trait"))require(dataSet.at("Passives").contains(txt(g,"Trait")),"Unknown passive on "+txt(g,"name"));
        if(g.contains("Passive"))require(!g.contains("Trait") && g.at("Use").empty(),"Custom passives require non-consumable gear without a trait");
    }
    for(auto &p:dataSet.at("Passives"))validatePassive(p);
    for(auto &g:dataSet.at("Gear"))if(g.contains("Passive"))validatePassive(g.at("Passive"));
    configureStatuses();
    for(auto &s:statusCatalog.entries)if(s.display=="Badge")require(valid(art::current.icons,s.icon),"Missing status badge");
    configureTechniques();
    VS weather;
    for(auto &[name,p]:dataSet.at("Presentation").at("Weather").items()){
        require(has(VS{"None","Embers","Rain","Snow"},txt(p,"Type")) && p.at("Count").is_number_integer() &&
            p.at("Count")>=0 && p.at("Count")<=500 && p.value("Speed",0.f)>=0 && p.value("Speed",0.f)<=10,"Invalid weather preset "+name);
        if(p.at("Type")=="Snow")for(float side:p.at("Braziers"))require(side>=0 && side<=1,"Invalid brazier position");
        weather.push_back(name);
    }
    for(auto &[key,value]:animation().items())require(value.is_number() && value>=.001 && value<=500,"Check animation "+key);
    weatherTypes=move(weather);
}
