#pragma once
// These are engine event contracts. Only offer recipients that exist at that point.
inline VS passiveTargets(const string &t,const string &e){
    if(t=="Attack" || t=="First attack")return {"Enemy targets"};
    if(t=="Apply poison" || t=="Push or pull")return {"Affected enemy"};
    if(t=="Purge ally" || t=="Unlock die")return {"Affected ally"};
    if(t=="Swap allies")return {"Both allies"};
    if(t=="Ally spends loan")return {"Borrower"};
    if(t=="Poisoned foe falls")return {"Random living enemy"};
    if(t=="Shopping")return {"Party"};
    if(t=="Summon falls")return {"Protected ally","Wearer"};
    if(t=="Deploy summon")return {"New summon"};
    if(e=="Burn all")return {"All enemies"};
    if(e=="Set dice")return {"Loose dice"};
    if(e=="Refund die")return {"First spent","Lowest spent"};
    if(e=="Decoy")return {"Lowest HP uncovered ally","Wearer"};
    return {"Wearer"};
}
inline int passiveLimit(const string &e){
    if(e=="Set dice" || e=="Fixed die" || e=="Refund die" || e=="Golden die")return 6;
    if(e=="Reroll dice" || e=="Bypass defense" || e=="Act immediately" || e=="Rage die")return 1;
    return 99;
}
inline const VS activations={"Hit","Spell hit"},rewards={"Damage","Break armor","Piercing hit"},resets={"Turn","Battle"};
inline const VS wardSources={"Fixed","Summon dice"};
