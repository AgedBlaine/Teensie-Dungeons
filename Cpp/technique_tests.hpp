#pragma once
// Exercise designer edits in memory and leave the loaded rules unchanged.
void testTechniqueRules(function<void(bool,string)> check){
    J original=dataSet;
    auto legacy=original;
    for(auto field:{"TechniqueRevision","EffectRules","TechniqueRules"})legacy.erase(field);
    auto &martial=legacy["Skills"][15];
    martial["First"].erase("PassiveEvent");martial["FlurrySecond"]=true;
    martial["Second"]["Name"]="Renamed combo";
    legacy["Skills"][19].erase("FormDuration");
    migrateTechniqueRules(legacy);
    auto migrated=legacy;
    migrateTechniqueRules(legacy);
    check(migrated==legacy && martial["Second"]["PassiveEvent"]=="Flurry" &&
          martial["Second"]["Name"]=="Renamed combo" && !martial.contains("FlurrySecond") &&
          legacy["Skills"][19]["FormDuration"]=="Next turn","Migrate swapped and renamed techniques exactly once");

    auto &config=dataSet.at("TechniqueRules");
    auto &defs=dataSet.at("EffectRules");
    config["Dice"].push_back(J::array({"Edges",VI{1,6}}));
    config["PassiveEvents"]["Volley"]={"Armor"};
    config["Runeforge"]["Priority"]={"Bonus"};
    config["Runeforge"]["Bonus"]={{"Kind","Ward"},{"Target","Self"},{"Amount",4}};
    defs["Volley"]={{"Op","Strike"},{"Hits",3},{"Pierce",true},{"Text","{hits} x {value} Piercing Damage"}};
    dataSet["Effects"][0][1].push_back("Volley");
    auto &card=skill(0);
    auto &t=card.at("First");
    t=config.at("NewTechnique");
    t["Rule"]="Edges";t["PassiveEvent"]="Volley";
    t["Effects"]=J::array({J{{"Kind","Volley"},{"Target","Target"},{"Amount",2}}});
    gear(58).erase("Trait");
    gear(58)["Passive"]={{"Trigger","Volley"},{"Condition","Always"},{"Effect","Armor"},{"Amount",3},{"Frequency","Per event"}};
    checkCatalog();
    check(info(t)=="3 x 2 Piercing Damage" && has(effects,"Volley") && matches(6,"Edges") && !matches(2,"Edges"),
          "New effect, caption, die rule and equipment event from catalog");
    auto base=[]{
        Game g;g.begin(31);g.battle(true);g.act({RollTurn});
        g.actor=3;g.phase=Battle;g.dice={2,6,1};g.nativeDice=3;
        g.hero().kit.skills={0,1};g.hero().bag={{58}};g.hero().armor=0;g.hero().clearWard();
        g.u[4].kind=0;g.u[4].hp=g.u[4].maximum=40;g.u[4].armor=10;g.u[4].cover=0;
        return g;
    };
    auto g=base();
    check(!g.act({Slot,0,0,0}) && g.act({Slot,1,0,0}) && g.act({Cast,4}) &&
          g.u[4].hp==34 && g.hero().armor==3,"Custom piercing volley activates its equipment event once per cast");
    g=base();g.runes[3][0]=runeVersion(t);
    check(g.act({Slot,1,0,0}) && g.act({Cast,4}) && g.hero().ward==4 && g.hero().armor==3,
          "Data-driven Runeforge fallback preserves equipment trigger");
    g=base();auto upgraded=t;upgraded.erase("PassiveEvent");
    g.runes[3][0]=upgraded;
    check(g.act({Slot,1,0,0}) && g.act({Cast,4}) && g.hero().armor==3,"Custom upgrade inherits its base event");
    g=base();g.u[4].attacked=false;
    auto hits=t["Effects"];hits[0]["When"]="Previously attacked";
    hits.insert(hits.begin(),J{{"Kind","Pierce"},{"Target","Target"},{"Amount",1}});
    g.apply(hits,4);require(g.u[4].hp==39,"Condition uses pre-cast state");
    g.apply(hits,4);check(g.u[4].hp==32,"Prior attack condition applies only on later casts");
    g=base();card["FormDuration"]="Next turn";
    J form=J::array({J{{"Kind","Summon"},{"Target","Self"},{"Creature",5}}});
    g.apply(form,3,0,0,0);
    require(g.hero().revertNextTurn,"Duration is independent of skill ID");
    g.hero().revert();form[0]["Duration"]="Until reverted";g.apply(form,3,0,0,0);
    check(g.hero().form==5 && !g.hero().revertNextTurn,"Effect duration overrides the card default");
    g=base();t["Effects"]=J::array({J{{"Kind","Increment Refund"},{"Step",3},{"Target","Self"}},
                                   J{{"Kind","Give Reroll"},{"Count",2},{"Target","Self"}}});
    g.rerolls=0;check(g.act({Slot,2,0,0}) && g.act({Cast,3}) && g.dice[2]==4 && g.rerolls==2,
                       "Custom refund step and reroll count");
    auto reject=[&](J e,string label){
        bool failed=false;
        try{checkEffect(e,"Hero");}catch(exception &){failed=true;}
        check(failed,label);
    };
    reject({{"Kind","Combo"},{"BonusKind","Combo"},{"Target","Target"}},"Reject recursive Combo");
    reject({{"Kind","Volley"},{"Hits",0},{"Target","Target"}},"Reject invalid strike count");
    reject({{"Kind","Flip Refund"},{"When","Wounded"},{"Target","Self"}},"Reject unsupported refund condition");
    dataSet=move(original);checkCatalog();
}
