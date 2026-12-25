#include "game.hpp"
#include "catalog_api.hpp"
void testInventory(function<void(bool,string)> check){
    Game trade;
    auto &pig = trade.u[3];
    pig.kit.choose(19);
    pig.kit.items = {25, 26};
    trade.begin(14);
    check(pig.size() == 4 && pig.bag[0].x == -1 && pig.bag[0].y == -1 && pig.fits({10, 3, 3}) &&
              has(cls(9)["Gear"], 25),
          "worn pack unlocks 16 cells");
    trade.shop();
    check(set<int>(trade.stock.begin(), trade.stock.end()).size() == dungeon()["EquipmentStock"].get<int>()+dungeon()["ConsumableStock"].get<int>() &&
              count_if(trade.stock.begin(), trade.stock.end(),
                       [](int id) { return !gear(id)["Use"].empty(); }) == dungeon()["ConsumableStock"],
          "merchant stock");
    trade.stock = {7, 8, 10, 11, 20, 2};

    require(!trade.act({Buy, 7, 3}), "underfunded purchase");
    require(pig.money(gear(7).value("Price",0)+gear(8).value("Price",0)), "fund shop");
    check(trade.act({Buy, 7, 3}) && !trade.act({Buy, 7, 2}) && trade.act({Buy, 8, 3}) && pig.maximum == 40 &&
              trade.act({Sell, 8, 3}) && pig.maximum == 20,
          "shared stock and passive gear");
    check(trade.act({Move, 7, 3, -1, 2, 3, 1}) && !trade.act({Sell, 25, 3}) &&
              !trade.act({Move, 7, 3, -1, 0, 0, 1}) && trade.act({Move, 7, 3, -1, 0, 2, 1}) &&
              trade.act({Sell, 25, 3}) && pig.size() == 3,
          "rotation, collision and safe pack shrink");
    trade.battle(true);
    require(trade.act({RollTurn}),"finish opening before bank use");
    int prior = pig.funds();
    check(pig.armor == 2 && trade.act({BreakBank, 26, 3}) && !trade.act({BreakBank, 26, 3}) &&
              pig.funds() == prior + 2,
          "battle armor and single bank payout");
    {
        Game stash;
        stash.phase=Camp;
        auto &a=stash.u[0]; auto &b=stash.u[1];
        a.hp=b.hp=10;
        a.refresh(); b.refresh();
        require(a.money(37),"add coins");
        check(a.bag.size()==2 && a.bag[0].stored==30 && a.bag[1].stored==7 &&
              stash.act({Give,coinBase,0,1,0,0,0,3}) && b.funds()==3 && a.funds()==34,
              "gold splits across packs");
        check(!stash.act({Give,coinBase,0,1,0,0,0,28}) && a.funds()==34 && b.funds()==3,
              "invalid split rolls back");
        check(stash.act({Give,coinBase,0,1,0,0,0,27}) && b.funds()==30 &&
              !stash.act({Give,coinBase+1,0,1,0,0,0,1}) && a.funds()==7,
              "stack merge limit");
        a.bag.push_back(*a.fit(2));
        a.hp=1;
        check(stash.act({CampUse,2,0,0}) && a.hp==9 && a.item(2)<0,"camp item use");
        a.bag.push_back(*a.fit(6));
        check(!stash.act({Give,6,0,1,0,0,0}) && a.item(6)>=0 &&
              stash.act({Give,6,0,1,1,0,0}) && b.item(6)>=0,"gear handoff and occupied cells");
        stash.phase=Won;
        stash.chest.money(12);
        check(stash.act({Give,coinBase,4,1,2,2,0,10}) && stash.chest.funds()==2 &&
              !stash.act({Give,coinBase,4,1,2,3,0,10}), "chest claim cannot duplicate loot");
        check(stash.act({Give,6,1,4,1,1,0}) && b.item(6)<0 && stash.chest.item(6)>=0 &&
              stash.act({Give,6,4,1,1,0,0}),"deposit and recover owned gear");
        stash.phase=Battle;
        auto freeCell=a.fit(6);
        check(freeCell && stash.act({Give,6,1,0,freeCell->x,freeCell->y,freeCell->r}),"combat handoffs");
        check(matches(3,"3-") && matches(1,"3-") && !matches(4,"3-"),"low dice");
        stash.foes={4,5,6,7};stash.spawnedCount=4;stash.majorFight=true;stash.floor=2;
        for(int i:stash.foes)stash.u[i].hp=i%2;
        check(!stash.result() && stash.foes==VI{5,7},"survivors close ranks");
        stash.u[5].hp=stash.u[7].hp=0;
        check(stash.result() && stash.foes.empty() && stash.reward==4*(dungeon()["MajorGold"].get<int>()+dungeon()["MajorGrowth"].get<int>()),"all original enemies pay out");
    }
}
