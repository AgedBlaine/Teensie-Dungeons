#pragma once
void testStatusRules(function<void(bool,string)> check){
    J original=dataSet;
    auto legacy=original;
    legacy.erase("StatusRevision");
    for(auto k:{"Hide","Shame","Quills"}){
        legacy.at("Statuses").erase(k);
        legacy.at("EffectRules")[k]={{"Op",k},{"Text",k}};
    }
    legacy["Statuses"]["Burn"]={{"Cap",0},{"Cost",4},{"Purgeable",false},{"Recovery","Clear"}};
    legacy["Statuses"]["Poison"]={{"Cap",0},{"Decay",3},{"Purgeable",true},{"Recovery","Decay"}};
    migrateStatuses(legacy);
    auto once=legacy;migrateStatuses(legacy);
    check(once==legacy && legacy["Statuses"]["Poison"]["Decay"]==3 &&
        legacy["Statuses"]["Burn"]["Rules"][0]["Value"]==4 && legacy["Statuses"]["Burn"]["Purgeable"]==false &&
        legacy["EffectRules"]["Quills"]["Op"]=="Status","Status migration preserves legacy settings exactly once");
    auto game=[]{
        Game g;g.begin(31);g.battle(true);g.act({RollTurn});g.phase=Battle;g.actor=3;
        for(auto &h:g.u){h.bag.clear();h.hp=h.maximum=40;h.armor=h.cover=0;h.clearWard();}
        return g;
    };
    auto g=game();
    duplicateStatus("Poison","Frost rot");
    auto &d=dataSet.at("Statuses").at("Frost rot");
    d["Rules"]=J::array({J{{"Op","Movement damage"},{"Value",2},{"PerStack",true}},
                         J{{"Op","Turn end damage"},{"Value",3},{"PerStack",false}},
                         J{{"Op","Prevent healing"}}});
    d["Cap"]=4;d["Decay"]=2;d["Stack"]="Highest";
    checkCatalog();
    int id=statusId("Frost rot");
    check(id>=11 && has(effects,"Frost rot") && !d.contains("Links") && keywordHelp("Frost rot",3).find("6 HP")!=string::npos,
          "Studio duplicate adds an independent technique effect and generated tooltip");
    auto &target=g.u[4];
    auto apply=[&](int n){g.apply(J::array({J{{"Kind","Frost rot"},{"Target","Target"},{"Amount",n}}}),4);};
    apply(3);apply(1);
    require(target.level(id)==3 && g.feedback.front().status.at(id)==3,"New status on a pre-existing unit and feedback");
    apply(9);require(target.level(id)==4,"Highest stacks respect the cap");
    g.shift(4,1);target.heal(9);target.finish(g.rng);
    check(target.hp==29 && target.level(id)==2,"Status combines movement damage, healing prevention, flat turn damage and decay");
    target.purge(2);target.heal(4);
    check(target.hp==33 && !target.level(id),"Purge clears all behavior of a custom status");
    d["Stack"]="Replace";d["Purgeable"]=false;d["ClearBattle"]=true;
    d["Rules"]=J::array({J{{"Op","Die cost"},{"Value",3}},J{{"Op","Lower highest"},{"Value",1},{"PerStack",true}}});
    checkCatalog();
    auto &h=g.hero();h.addStatus(id,4);h.addStatus(id,1);h.purge(5);
    require(h.level(id)==1,"Replace and non-purgeable");
    g.dice={6,4,1};g.burnRanks={0,1,2};
    h.addStatus(statusId("Burn"),2);
    check(g.dieCost(0)==5 && g.dieCost(1)==2 && !g.dieCost(2) && g.burnCost({0,1})==7,
          "Two independent die costs combine by die identity");
    g.payBurn({0,1});require(h.hp==33,"Custom costs charged once");
    h.expireStatuses("Battle end");require(!h.level(id),"Status battle expiration");

    d["Rules"]=J::array({J{{"Op","Golden dice"},{"Value",1},{"PerStack",true}},
                         J{{"Op","Set starting dice"},{"Value",4}}});
    d["Expiry"]="After roll";checkCatalog();
    g=game();auto &caster=g.hero();
    caster.addStatus(id,2,true);g.roll();
    check(g.giftedRoll==2 && g.empoweredCount==2 && !caster.level(id) &&
        all_of(g.dice.begin(),g.dice.end(),[](int v){return v==4;}),"Custom golden dice and forced faces expire after the opening roll");
    d["Rules"]=J::array({J{{"Op","Retaliate"},{"Value",2},{"PerStack",true}},J{{"Op","Untargetable"}}});
    d["Expiry"]="Turn start";checkCatalog();
    g.u[4].addStatus(id,2);g.target=1;
    require(!g.validTarget(4),"Custom concealment");
    g.hitUnit(g.u[4],1);require(g.hero().hp==36,"Custom retaliation");
    g.queue={4};g.nextTurn();
    check(!g.u[4].hidden() && !g.u[4].power(StatusOp::Retaliate),"Turn-start expiry removes both mechanics");

    auto reject=[&](string key,J value,string label){
        auto old=d.at(key);d[key]=value;bool failed=false;
        try{configureStatuses();}catch(exception &){failed=true;}
        d[key]=old;check(failed,label);
    };
    reject("Index",0,"Reject duplicate status indices");
    reject("Rules",J::array({J{{"Op","Unknown"}}}),"Reject unknown status mechanics");
    reject("Color","zz9911","Reject invalid status colors");
    reject("Rules",J::array({J{{"Op","Set starting dice"},{"Value",7}}}),"Reject impossible starting faces");
    d["Cap"]=0;
    reject("Recovery","Roll","Reject uncapped D6 recovery");
    dataSet=move(original);checkCatalog();
    // Preserve the original RNG stream, including the order of the five recovery rolls.
    Unit u;u.hp=u.maximum=30;
    for(int i=0;i<8;i++)u.addStatus(i,3);
    mt19937 actual(42),expected(42);u.finish(actual);
    require(u.hp==27 && u.level(2)==2 && u.level(5)==3 && !u.level(7),"Default status timing");
    for(int i:{0,1,3,4,6})require(u.level(i)==(Toss(expected()).face>=3?0:3),"Stable status recovery order");
    check(actual==expected,"Original D6 recovery order and random stream");
}
