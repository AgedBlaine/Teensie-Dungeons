#pragma once
void testRuleBuilder(function<void(bool,string)> check,Game base){
    auto old=gear(6);
    auto preset=[](string key){return dataSet.at("Passives").at(key);};
    gear(6).erase("Trait");
    auto &def=gear(6)["Passive"];
    auto reject=[&](J p,string label){
        bool failed=false;
        try{validatePassive(p);}catch(const exception &){failed=true;}
        check(failed,label);
    };
    J a=preset("Prism");
    a["Reward"]="Charge";reject(a,"Reject recursive charge rewards");
    a=preset("Prism");a["Required"]=2;reject(a,"Reject unreachable charge threshold");
    a=preset("Prism");a["Spend"]=2;reject(a,"Reject overspending charges");
    a=preset("Pearl");a["Amount"]=7;reject(a,"Reject invalid die face");
    a=preset("Quickwind");a["Target"]="Wearer";reject(a,"Reject unavailable summon target");
    a=preset("Wildflower");a["Rules"][0]["Form"]=0;reject(a,"Reject non-form summon");
    a=preset("Wildflower");a["Rules"][1]["Form"]=5;reject(a,"Reject duplicate form");
    for(auto &[event,options]:passiveOptions)for(auto &effect:options){
        auto rule=newPassiveRule(event,effect);
        validatePassive(rule);
        require(!passiveDescription(rule).empty(),"Missing preview for "+event);
    }
    check(true,"Every Studio trigger and effect has a valid default and preview");

    base.hero().bag={{6}};
    base.hero().hp=base.hero().maximum=40;
    base.hero().armor=4;base.hero().clearWard();base.hero().cover=0;
    base.u[4].hp=base.u[4].maximum=40;base.u[4].armor=base.u[4].cover=0;base.u[4].clearWard();
    base.tracePassives=true;
    def={{"Rules",J::array({preset("Prism"),preset("Pearl"),preset("Rage")})}};
    auto &rules=def.at("Rules");
    rules[0].update(J{{"Capacity",3},{"Required",2},{"Spend",2},{"Activation","Hit"},{"Power",5},{"Reset","Turn"}});
    rules[1]["Amount"]=4;rules[2]["Threshold"]=75;
    checkCatalog();
    auto g=base;
    auto hit=[&]{g.apply(J::array({J{{"Kind","Damage"},{"Target","Target"},{"Amount",1}}}),4);};
    g.hitUnit(g.hero(),3);hit();
    check(g.u[4].hp==39 && g.hero().charges("Armor block")==1,"Custom charge waits for threshold");
    g.hitUnit(g.hero(),3);g.hitUnit(g.hero(),3);g.hitUnit(g.hero(),3);hit();
    check(g.u[4].hp==33 && g.hero().charges("Armor block")==1,"Custom charge cap, cost and damage");
    g.hitUnit(g.hero(),11,true);g.roll();
    check(g.rageIndex==0 && g.dice.at(1)==4,"Custom threshold and fixed die compose");
    check(!g.passiveLog.empty() && g.passiveTag(3,gear(6))!="Ready","Sandbox log and live passive state");
    g.nextTurn();
    check(!g.u[3].charges("Armor block"),"Configured turn reset clears charges");
    def=preset("Grave Lantern");def["Source"]="Fixed";def["Target"]="Wearer";def["Amount"]=7;
    validatePassive(def);
    g=base;g.u[2].owner=3;g.u[2].pet=3;g.u[2].cover=1;
    g.hitUnit(g.u[2],1);
    check(g.hero().ward==7,"Alternate summon beneficiary and fixed Ward");
    def=preset("Star Charts");def["Amount"]=5;def["Frequency"]="Per battle";
    g=base;g.dice={0,0,0};g.traits.spentValues={0,0,0};
    g.refundSpent("Spend doubles",{1,0});
    g.traits.spentValues={4,4,0};g.refundSpent("Spend doubles",{1,0});
    ++g.turn;++g.round;g.refundSpent("Spend doubles",{0});
    check(g.dice==VI{0,5,0},"Failed refunds preserve the use and successful refunds follow slot order and frequency");
    def={{"Rules",J::array({preset("Eclipse"),preset("Cinder")})}};
    g=base;g.hero().kit.choose(21);g.nativeDice=3;g.foes={4,5,6};
    g.frozen={0,1,0};g.u[4].status[7]=0;
    require(g.act({Slot,0,75,0}) && g.act({Cast,4}),"Linked die lock");
    check(g.dice==VI{0,6,6} && !g.frozen[1] && g.u[4].status[7]==2 &&
          !g.triggerBonus(3,"Lock die","Burn all") && !g.triggerBonus(3,"Lock die","Set dice"),
          "Two different lock effects each spend their battle use");
    def={{"Rules",J::array({preset("Star Charts"),preset("Inkpot")})}};
    g=base;g.hero().kit.skills={5,8};g.nativeDice=3;g.dice={4,4,6};
    for(int i:g.party){g.u[i].hp=40;g.u[i].cover=0;}
    g.u[1].hp=g.u[2].hp=2;g.party={3,2,1,0};
    require(g.act({Slot,0,10,0}) && g.act({Slot,1,10,1}) && g.act({Cast,4}),"Linked doubles");
    check(g.dice==VI{1,0,6} && g.u[2].cover==4 && !g.u[1].cover && g.u[2].owner==3,
          "Doubles refund and Decoy compose with party-order tie breaking");
    def=preset("Stillwater");def["Condition"]="All even";
    bool matched=false;
    for(int seed=1;seed<=200 && !matched;++seed){
        auto control=base;control.hero().bag.clear();control.rng.seed(seed);control.roll();
        if(any_of(control.dice.begin(),control.dice.end(),[](int v){return v%2;}))continue;
        g=base;g.rng.seed(seed);g.hero().incoming.push_back({3,2,10,-1});g.roll();
        auto expected=control.dice;expected.push_back(3);
        require(g.dice==expected && g.rng==control.rng,"Odd loan prevents even reroll");
        g=base;g.rng.seed(seed);g.roll();control.roll(true);
        matched=g.dice==control.dice && g.rng==control.rng;
    }
    check(matched,"Parity rule includes loaned dice and preserves reroll RNG order");
    gear(6)=old;
}
