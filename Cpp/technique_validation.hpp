#pragma once
void checkEffect(const J &e,string context){
    string name=txt(e,"Kind");
    require(dataSet.at("EffectRules").contains(name) && has(targets,txt(e,"Target")),"Unknown effect or target for "+name);
    if(e.contains("Amount"))require(e.at("Amount").is_number_integer(),"Invalid amount on "+name);
    if(e.contains("Dice"))require(e.at("Dice").is_boolean(),"Invalid dice option on "+name);
    auto &spec=definition(e);
    auto &op=operation(e);
    require(allowedEffect(spec,context),name+" is unavailable for "+context);
    if(e.contains("When") || spec.contains("When")){
        string when=e.value("When",spec.value("When","Always"));
        require(conditionalOp(op) && has(effectConditions,when) && (when!="Combo" || context=="Hero"),
                "Invalid condition for "+name);
    }
    if(op=="Combo"){
        auto &bonus=effectRule(e.value("BonusKind","Damage"));
        require(comboBonus(bonus),"Unsupported Combo bonus");
    }
    auto &applied=op=="Combo"?effectRule(e.value("BonusKind","Damage")):spec;
    if(applied.contains("Hits")){
        int hits=e.value("Hits",applied.value("Hits",2));
        require((!e.contains("Hits") || e.at("Hits").is_number_integer()) && hits>=1 && hits<=20,"Hit count must be between 1 and 20");
    }
    if(applied.at("Op")=="Summon"){
        int pet=e.value("Creature",0);
        require(valid(dataSet.at("Summons"),pet),"Unknown summoned creature");
        if(e.contains("Duration"))require(petDef(pet).value("Form",false) && has(formDurations,txt(e,"Duration")),"Invalid form duration");
    }
    if(e.contains("Count"))require(applied.at("Op")=="Give Reroll" && e.at("Count").is_number_integer() &&
        e.at("Count")>=1 && e.at("Count")<=99,"Invalid reroll count");
    if(e.contains("Step"))require(spec.value("Mode","")=="Adjust" && e.at("Step").is_number_integer() &&
        e.at("Step")>=-5 && e.at("Step")<=5 && e.at("Step")!=0,"Refund adjustment must be between -5 and 5 and nonzero");
}
void configureTechniques(){
    static const VS ops={"Strike","Break Defense","Combo","Armor","Ward","Heal","Purge","Share Skill",
        "Move","Swap","Swap Allies","Switch Ranks","Unlock","Golden Six","Give Reroll","Lend","Refund","Status",
        "Lose Health","Gold","Midas","Summon","Revert"};
    auto groups=dataSet.at("Effects").get<vector<pair<string,VS>>>();
    VS names,requirements;
    auto &defs=dataSet.at("EffectRules");
    for(auto &[group,items]:groups)for(auto &name:items){
        require(!name.empty() && !has(names,name) && defs.contains(name),"Duplicate or undefined effect "+name);
        names.push_back(name);
        auto &spec=defs.at(name);
        string op=txt(spec,"Op");
        require(has(ops,op) && !txt(spec,"Text").empty(),"Invalid operation or missing text for "+name);
        string scope=spec.value("Context","All");
        require(has(VS{"Hero","Consumable","All"},scope),"Invalid effect context for "+name);
        for(auto field:{"Friendly","Reroll","Hostile","Pierce","UsesAmount"})if(spec.contains(field))
            require(spec.at(field).is_boolean(),name+" needs a boolean "+field);
        for(auto field:{"Text","FormText","Splash"})if(spec.contains(field)){
            auto text=txt(spec,field);
            size_t cursor=0;
            while((cursor=text.find_first_of("{}",cursor))!=string::npos){
                size_t end=text.find('}',cursor);
                require(text[cursor]=='{' && end!=string::npos,"Malformed effect text for "+name);
                auto token=text.substr(cursor+1,end-cursor-1);
                require(token=="value" || token=="self" || token=="six" || (token=="hits" && spec.contains("Hits")) ||
                    (token=="creature" && op=="Summon") || (token=="bonus" && op=="Combo"),"Unknown placeholder in "+name);
                cursor=end+1;
            }
        }
        if(spec.contains("Hits"))require(op=="Strike" && spec.at("Hits").is_number_integer() && spec.at("Hits")>=1 && spec.at("Hits")<=20,"Invalid strike count");
        if(spec.contains("Count"))require(op=="Give Reroll" && spec.at("Count").is_number_integer() && spec.at("Count")>=1 && spec.at("Count")<=99,"Invalid reroll count");
        if(spec.contains("When"))require(conditionalOp(op) && has(effectConditions,txt(spec,"When")),"Invalid default condition for "+name);
        if(op=="Move")require(spec.contains("Hostile") && (spec.at("Direction")==1 || spec.at("Direction")==-1),"Invalid movement "+name);
        if(spec.contains("Fixed"))require(op=="Status" && spec.at("Fixed").is_number_integer() && spec.at("Fixed")>0,"Invalid fixed stacks for "+name);
        if(op=="Status")require(has(conditions,txt(spec,"Status")),"Unknown status for "+name);
        if(op=="Summon")require(!txt(spec,"FormText").empty(),"Missing form text");
        if(op=="Midas" || op=="Golden Six")require(scope=="Consumable","Consumable dice effects require a consumable");
        if(op=="Lend" || op=="Refund" || op=="Combo" || op=="Swap Allies" || op=="Share Skill")
            require(scope=="Hero","Hero technique required for "+name);
        if(op=="Refund"){
            require(group=="Dice" && has(VS{"Flip","Mirror","Adjust","Reroll"},txt(spec,"Mode")),"Invalid refund "+name);
            if(spec.at("Mode")=="Adjust")require(spec.at("Step").is_number_integer() && spec.at("Step")>=-5 &&
                spec.at("Step")<=5 && spec.at("Step")!=0,"Invalid refund step");
        }
    }
    require(names.size()==defs.size(),"Each effect needs a Studio category");
    auto &config=techRules();
    map<string,unsigned> masks;
    for(auto &[label,faces]:config.at("Dice").get<vector<pair<string,VI>>>()){
        require(!label.empty() && label.find('&')==string::npos && label!="Double" && label!="Doubles" &&
                !masks.count(label) && !faces.empty(),"Duplicate or invalid die requirement "+label);
        requirements.push_back(label);
        for(int face:faces){
            require(face>=1 && face<=6 && !(masks[label]&(1u<<face)),"Invalid die face for "+label);
            masks[label]|=1u<<face;
        }
    }
    require(masks["Any"]==126,"Any must accept every face");
    require(config.at("FrontRanks").is_number_integer() && config.at("FrontRanks")>=1 && config.at("FrontRanks")<=4,"Invalid front ranks");
    auto &upgrade=config.at("Runeforge");
    auto order=upgrade.at("Priority").get<VS>();
    require(!order.empty() && order.back()=="Bonus","Runeforge needs a fallback bonus");
    set<string> seen;
    for(auto &key:order)require(has(VS{"Uses","Unlock","Any","Bonus"},key) && seen.insert(key).second,"Invalid Runeforge step");
    checkEffect(upgrade.at("Bonus"),"Hero");
    require(conditionalOp(operation(upgrade.at("Bonus"))) && upgrade.at("Bonus").at("Target")=="Self","Runeforge requires a self bonus");
    dieMasks=move(masks);rules=move(requirements);effects=move(names);effectGroupsMenu=move(groups);
}
