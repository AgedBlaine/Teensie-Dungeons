#pragma once
// The menu supplies ordering. The definitions supply behavior and wording.
inline vector<pair<string,VS>> effectGroupsMenu;
inline VS effects,rules;
inline map<string,unsigned> dieMasks;
inline const VS targets={"Target","Self","Allies","Enemies","Others"};
inline const VS effectConditions={"Always","Previously attacked","Combo","Front rank","Rear rank","Wounded","Has defense"};
inline const VS formDurations={"Until reverted","Next turn"};
inline const J &techRules(){return dataSet.at("TechniqueRules");}
inline const J &effectRule(const string &name){return dataSet.at("EffectRules").at(name);}
inline const J &definition(const J &e){return effectRule(e.at("Kind").get_ref<const string&>());}
inline const string &operation(const J &e){return definition(e).at("Op").get_ref<const string&>();}
inline bool hasOperation(const J &t,const string &op){
    for(auto &e:t.at("Effects"))if(operation(e)==op)return true;
    return false;
}
inline bool refundsDice(const string &name){return effectRule(name).at("Op")=="Refund";}
inline bool potionDiceEffect(const string &name){return effectRule(name).value("Context","")=="Consumable";}
inline bool allowedEffect(const J &spec,const string &context){
    return !spec.contains("Context") || spec.at("Context")=="All" || spec.at("Context")==context;
}
inline bool conditionalOp(const string &op){
    return op=="Strike" || op=="Heal" || op=="Status" || op=="Armor" || op=="Ward" ||
           op=="Quills" || op=="Break Defense" || op=="Purge" || op=="Move" ||
           op=="Give Reroll" || op=="Hide" || op=="Shame" || op=="Unlock" || op=="Summon";
}
inline bool comboBonus(const J &spec){
    static const VS excluded={"Combo","Lend","Refund","Share Skill","Golden Six","Midas"};
    return allowedEffect(spec,"Hero") && !has(excluded,txt(spec,"Op"));
}
inline bool matches(int v,const string &rule){
    if(v<1 || v>6)return false;
    if(rule=="Double")return true;
    auto it=dieMasks.find(rule);
    return it!=dieMasks.end() && (it->second & (1u<<v));
}
inline int consumableSide(const J &list){
    for(auto &e:list)if(e.at("Target")=="Target" || e.at("Target")=="Others")
        return definition(e).value("Friendly",false)?1:2;
    return 0;
}
inline const J *sourceCard(int k){
    if(k<0)return nullptr;
    if(k>=thirdBase)return &skill(k-thirdBase);
    if(k>=itemBase)return &gear(k-itemBase);
    return k<formBase?&skill(k/2):nullptr;
}
inline J runeVersion(const J &base){
    if(base.contains("Runeforge"))return base.at("Runeforge");
    auto &upgrade=techRules().at("Runeforge");
    J t=base;
    for(auto &step:upgrade.at("Priority")){
        int uses=t.value("Uses",1);
        if(step=="Uses" && uses)t["Uses"]=uses==1?2:0;
        else if(step=="Unlock" && t.value("LockMask",0))t["LockMask"]=0;
        else if(step=="Any" && t.at("Rule")!="Any")t["Rule"]=txt(t,"Rule").find('&')==string::npos?"Any":"Any&Any";
        else if(step=="Bonus"){t.at("Effects").push_back(upgrade.at("Bonus"));t["Caption"]="";}
        else continue;
        break;
    }
    return t;
}
