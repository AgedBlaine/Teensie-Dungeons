#pragma once
#include "passive_tests.hpp"
#include "technique_tests.hpp"
#include "status_tests.hpp"
#include "journey_tests.hpp"
// No window, Steam, audio, screenshots or persistent edits.
void verifyFloors(){
    const auto original=dungeon();
    dungeon().erase("Encounters");
    Game probe;
    probe.begin(31);
    auto &rows=dungeon().at("Floors");
    int shipped=floorCount();
    auto extra=rows.at(0);
    extra["Name"]="Verification floor";
    extra["Boss"]=1;
    extra["Roster"]=VI{0,2};
    extra["Weather"]="None";
    rows.push_back(extra);
    checkFloors();
    for(int f=1;f<=floorCount()+1;++f){
        auto &level=floorDef(f);
        VI pool=level.at("Roster");
        probe.floor=f;probe.leg=0;
        for(int n=0;n<12;++n){
            probe.battle(n%2);
            for(int id:probe.foes)require(has(pool,probe.u[id].kind),"Unexpected enemy on floor "+str(f));
        }
        probe.leg=bossLeg();probe.battle(false);
        int boss=level.at("Boss");
        require(probe.u[5].kind==boss && probe.u[4].kind!=boss && probe.u[6].kind!=boss,"Boss formation on floor "+str(f));
        if(f>shipped)require(boss==1 && level.at("Weather")=="None","Extra floor and repeat");
        probe.awaitingRoll=false;probe.phase=Won;
        require(probe.act({Next}) && probe.floor==f+1 && probe.leg==0,"Advance from floor "+str(f));
    }
    dungeon()["Encounters"]=J::array({J{{"Floor",1},{"Units",VI{2,1}},{"Major",false}}});
    probe.floor=1;probe.leg=0;probe.battle(false);
    require(probe.foes.size()==2 && probe.u[4].kind==2 && probe.u[5].kind==1,"Custom formation");
    dungeon()["Encounters"][0]["Units"]=VI{2};
    for(int paths=1;paths<=7;++paths){
        floorDef(1)["Paths"]=paths;
        probe.leg=paths-1;probe.battle(false);
        require(probe.foes.size()==1 && probe.u[4].kind==2,"Regular encounters on every path");
        probe.awaitingRoll=false;probe.advance();
        require(probe.phase==Camp && probe.act({Next}) && probe.foes.size()==3 &&
            probe.u[5].kind==floorDef(1)["Boss"],"Boss protected from minor encounter on path "+str(paths));
    }
    floorDef(1)["PreBossCamp"]=false;
    dungeon()["Encounters"].push_back(J{{"Floor",1},{"Major",false},{"BossFight",true},{"Units",VI{floorDef(1)["Boss"]}},{"ExtraArmor",4}});
    probe.leg=6;probe.advance();
    require(probe.foes==VI{4} && probe.u[4].kind==floorDef(1)["Boss"] && probe.u[4].armor>=4,"Authored boss without camp");
    probe.floor=floorCount();probe.leg=bossLeg(probe.floor);dungeon()["EndAfterFinal"]=true;
    probe.advance();require(probe.phase==Cleared,"Finite run");
    dungeon()=original;
    auto local=dataSet;
    auto &savedFloors=local["Dungeon"][0];
    savedFloors["Floors"][0]["Name"]="Personal keep";
    savedFloors["Floors"].erase(shipped-1);
    savedFloors["ShippedFloors"]=shipped-1;
    migrateFloors(local);
    require(savedFloors.at("Floors").size()==shipped && savedFloors.at("Floors").at(0).at("Name")=="Personal keep","Append a new floor without replacing Studio edits");
}
void quickTests(const string &mode){
    ofstream log("../quick.log");
    auto check=[&](bool pass,string label){require(pass,label);log<<"PASS "<<label<<endl;};
    if(mode=="--verify-combat"){testTechniqueRules(check);testStatusRules(check);}
    if(mode=="--verify-replay")testReplay(check);
    if(mode=="--verify-inventory"){
        testInventory(check);
        auto before=dataSet;
        for(auto &item:dataSet["Gear"])item["InShop"]=item["InLoot"]=false;
        gear(6)["InShop"]=true;gear(7)["InLoot"]=true;
        Game probe;probe.begin(71);probe.shop();check(probe.stock==VI{6},"Merchant inclusion flags");
        probe.battle(true);for(int id:probe.foes)probe.u[id].hp=0;
        check(probe.result() && probe.chest.item(7)>=0 && probe.chest.item(6)<0,"Victory loot inclusion flags");
        gear(6)["ShopStart"]=2;probe.shop();check(probe.stock.empty(),"Merchant minimum floor");
        probe.floor=2;probe.shop();check(probe.stock==VI{6},"Merchant floor unlocked");
        gear(7)["InShop"]=true;gear(7)["ShopWeight"]=999;
        int preferred=0;
        for(int i=0;i<40;++i){
            probe.shop();
            require(probe.stock.size()==2 && probe.stock[0]!=probe.stock[1],"No duplicate weighted stock");
            preferred+=probe.stock.front()==7;
        }
        check(preferred>=35,"Weighted shop order");
        gear(7)["BossOnly"]=true;
        dungeon()["GoldCap"]=3;dungeon()["FloorGold"]=2;
        probe.battle(true);for(int id:probe.foes)probe.u[id].hp=0;
        check(probe.result() && probe.chest.item(7)<0 && probe.chest.funds()==3,"Capped payout excludes boss loot");
        probe.leg=bossLeg(2);probe.battle(false);for(int id:probe.foes)probe.u[id].hp=0;
        check(probe.result() && probe.chest.item(7)>=0 && probe.chest.funds()==5,"Boss loot and completion bonus");
        dungeon()["Resale"]=75;dungeon()["StackLimit"]=10;
        dungeon()["BankGold"]=9;
        probe.u[3].bag={Piece{26,0,0}};probe.battle(true);
        check(probe.u[3].bag[0].stored==9,"Configured bank accrual");
        Unit purse;check(salePrice(7)==5 && purse.money(11) && purse.bag.size()==2,"Resale rounding and custom piles");
        dataSet=move(before);
    }
    if(mode=="--verify-passives"){
        Game base;base.begin(31);base.battle(true);base.act({RollTurn});
        for(int j=0;j<3;j++)base.u[4+j].kind=j;
        base.phase=Battle;base.actor=3;base.dice={3,2,5};base.rerolls=0;
        testClassGear(check,base);
        auto original=dataSet;
        int copies=0;
        for(auto &item:dataSet.at("Gear"))if(item.contains("Trait")){
            auto key=txt(item,"Trait");
            item["Passive"]=dataSet.at("Passives").at(key);
            item.erase("Trait");
            item["desc"]="";
            require(!passiveDescription(item.at("Passive")).empty(),"Missing generated text for "+key);
            ++copies;
        }
        check(copies==33,"Every preset can be copied to an independent custom passive");
        dataSet["Passives"]=J::object();
        checkCatalog();
        testClassGear([&](bool ok,string label){check(ok,"Custom / "+label);},base);
        dataSet=move(original);
        testRuleBuilder(check,base);
        auto old=gear(6);gear(6).erase("Trait");gear(6)["Passive"]=dataSet.at("Passives").at("Front Pierce");
        auto &p=gear(6)["Passive"];p["Amount"]=4;checkCatalog();
        base.u[3].bag={{6,0,0}};
        check(base.bonusFor(3,"Attack","Pierce")==4 && !base.bonusFor(3,"Attack","Pierce",false),"Custom passive amount and frequency");
        p["Frequency"]="Per hit";check(base.bonusFor(3,"Attack","Pierce",false)==4,"Per hit rule");
        p["Condition"]="Rear rank";check(!base.bonusFor(3,"Attack","Pierce"),"Rank condition");
        gear(6)=old;
    }
    for(auto source:{&defaults,&releaseCatalog}){
        dataSet=*source;
        checkCatalog();
        if(mode=="--verify-floors"){verifyFloors();testJourneyRules();log<<"PASS Journey rules and event replay"<<endl;}
        if(mode=="--verify-combat"){
            Game fight;
            fight.begin(31);fight.battle(true);fight.act({RollTurn});
            {
                auto g=fight;g.actor=3;g.round=1;
                for(int id:g.foes){g.u[id].hp=g.u[id].maximum=20;g.u[id].armor=0;}
                auto &guard=g.u[3];guard.owner=3;guard.cover=3;
                for(int pet:{0,1,2}){
                    guard.pet=pet;
                    auto hits=g.feedback.size();g.summonAction(3,false);
                    check(g.feedback.size()==hits+1,"Basic summon acts without a technique");
                }
                J t={{"Effects",J::array({J{{"Kind","Poison"},{"Target","Target"}}})}};
                check(g.actionTargets(t,t)==g.eligible(t),"Default NPC target order");
                g.u[5].hp=1;
                t["Behavior"]={{"Policy","Lowest HP"},{"Every",2},{"AvoidRepeat",true}};
                check(g.actionTargets(t,t)==VI{5},"Focus weakest eligible target");
                g.u[5].addStatus(statusId("Poison"),1);
                check(!has(g.actionTargets(t,t),5),"Avoid repeated status");
                g.round=2;check(g.actionTargets(t,t).empty(),"Alternate rounds");
                g.round=3;t["Behavior"]["MaxHP"]=25;guard.hp=guard.maximum;
                check(g.actionTargets(t,t).empty(),"Boss phase health threshold");
            }
            for(int k=0;k<dataSet.at("Monsters").size();++k){
                auto enemy=fight;
                enemy.phase=Enemy;enemy.actor=4;enemy.hero().kind=k;enemy.enemyCard=-1;
                enemy.dice=VI(monster(k).value("Dice",1),6);
                for(int q=0;q<20 && enemy.turn==fight.turn && enemy.phase==Enemy;++q)enemy.enemyTurn();
                require(enemy.turn!=fight.turn || enemy.phase!=Enemy,"Stalled turn for "+txt(monster(k)));
            }
        }
        log<<"PASS "<<mode<<(source==&defaults?" defaults":" release")<<" ("<<floorCount()<<" floors, "<<dataSet["Monsters"].size()<<" enemies)"<<endl;
    }
    if(fs::exists(savePath)){
        dataSet=readFile(savePath);
        checkCatalog();
        log<<"PASS personal Studio migration"<<endl;
    }
    log<<"OK"<<endl;
}
