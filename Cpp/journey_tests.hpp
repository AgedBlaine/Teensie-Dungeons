#pragma once
// Exercise gameplay with in-memory overrides, then restore the shipped catalog.
void testJourneyRules(){
    auto original=dungeon();
    for(auto &row:original.at("Events")){
        dungeon()["Events"]=J::array({row});
        Game base;base.floor=max(1,row.value("Floor",0));base.begin(47);
        base.paths={6};
        require(base.act({PickPath,0}) && base.mystery==row,"Discover "+txt(row));
        int i=0;
        for(auto &c:row.at("Choices")){
            Game probe=base;
            for(int id:probe.party)probe.u[id].bag.clear();
            auto &front=probe.u[3];
            if(int needs=c.value("Needs",-1);needs>=0){
                require(!probe.resolveChoice(i,false),"Check item requirement");
                front.bag.push_back(front.fit(needs).value());
            }
            require(front.money(12) && probe.resolveChoice(i,false) && probe.act({Next,i}),txt(c,"Label"));
            require(probe.funds()==12-c.value("Cost",0)+c.value("Gold",0),"Event payout");
            if(int item=c.value("Item",-1);item>=0)require(front.item(item)>=0,"Event item");
            if(c.contains("Status"))for(int id:probe.party)
                require(probe.u[id].level(statusId(txt(c,"Status")))==c.at("Stacks"),"Event status");
            if(c.contains("Fight"))require(!probe.foes.empty() && probe.majorFight==(c.at("Fight")==2),"Event battle");
            else require(probe.leg==1,"Event advances one path");
            ++i;
        }
    }
    dungeon()["Events"]=J::array();
    Game g;g.begin(173);
    g.paths={6};
    auto generator=g.rng;
    require(g.act({PickPath,0}) && g.phase==Mystery && g.mystery.is_null() && g.rng==generator,
        "No-op mystery preserves the RNG stream");
    require(g.act({Next}) && g.leg==1,"Default mystery advances one path");
    floorDef(1)["PathDice"]=1;g.route();
    require(g.paths.size()==1,"Floor-specific path dice");
    auto &routes=floorDef(1)["Routes"]=dungeon().at("Routes");
    routes["Faces"]=VI{2,2,2,2,2,2};
    routes["Merchant"]={{"Minimum",1},{"Parity","Odd"},{"Matching",1}};
    routes["Forge"]["Minimum"]=0;
    require(pathOdds(3)==array<int,5>{0,0,100,88,0},"Floor override updates cached odds");
    g.paths={1,1,3};
    require(g.pathChoice(merchantRoute) && !g.pathChoice(forgeRoute),"Host uses custom bonus rules");
    J offer={{"Name","Crossroads"},{"Text","An old shrine."},{"Once",true},{"Floor",1},{"Weight",5},
        {"Choices",J::array({
            J{{"Label","Pay tribute"},{"Cost",3},{"Health",2},{"Gold",1},{"Status","Chilly"},{"Stacks",2}},
            J{{"Label","Fight"},{"Fight",2}},J{{"Label","Take ring"},{"Item",4},{"Cost",1}}})}};
    dungeon()["Events"]=J::array({offer});
    checkJourney();
    require(g.act({PickPath,0}) && g.phase==Mystery && g.mystery==offer,"Custom die face selects event");
    require(!g.act({Next,0}) && !g.act({Next,3}) && g.phase==Mystery && !g.funds(),"Reject unavailable and invalid choices");
    g.u[3].hp=1;require(g.u[3].money(5),"Fund event");
    auto before=g.rng;
    require(g.resolveChoice(0,false) && g.u[3].hp==1 && g.funds()==5 && g.rng==before,"Choice preview is read-only");
    auto replay=g, fight=g, item=g;
    require(g.act({Next,0}) && g.leg==2 && g.funds()==3 && g.u[3].hp==3 &&
        g.u[3].level(statusId("Chilly"))==2,"Atomic cost, healing and status");
    require(replay.act({Next,0}) && replay.paths==g.paths && replay.rng==g.rng && replay.funds()==g.funds(),"Deterministic choice replay");
    require(g.act({PickPath,0}) && g.mystery.is_null(),"Once per run events expire");
    require(fight.act({Next,1}) && fight.leg==1 && fight.majorFight && !fight.foes.empty(),"Encounter occupies the event path");
    for(int id:item.party)item.u[id].bag.clear();
    require(item.u[3].money(1) && item.act({Next,2}) && item.u[3].item(4)>=0,"Reward uses space freed by payment");
    auto blocked=replay;blocked.phase=Mystery;blocked.mystery=offer;
    for(int id:blocked.party)blocked.u[id].bag.push_back(Piece{4,0,0});
    require(!blocked.act({Next,2}) && blocked.funds()==3,"No payment if reward cannot fit");
    auto invalid=[&](){
        try{checkJourney();}catch(const exception &){return true;}
        return false;
    };
    routes["Faces"][0]=3;require(invalid(),"Reject invalid die destinations");
    routes["Faces"][0]=2;
    dungeon()["Events"][0]["Choices"][0]["Item"]=retiredSword;
    require(invalid(),"Reject invalid item rewards");
    dungeon()=original;
    require(pathOdds(3)==array<int,5>{96,42,42,22,10},"Restored route odds");
}
