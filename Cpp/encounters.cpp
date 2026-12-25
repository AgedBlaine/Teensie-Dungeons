#include "game.hpp"

void Game::route() {
    phase = Path;
    actor = 3;
    foes.clear();
    slots.clear();
    target = first = -1;
    dice.clear();
    votes.fill(-1);
    paths.clear();
    pathSeeds.clear();
    int count = dungeon().at("PathDice");
    for (int i : party)
        count += u[i].sum("PathDice");
    for (int i = 0; i < clamp(count, 1, 6); i++) {
        pathSeeds.push_back(rng());
    }
    VI ids(pathSeeds.size());
    iota(ids.begin(),ids.end(),0);
    replay=rigid::simulate(pathSeeds,false,ids,true);
    // Keep each choice near its landing point as the dice fan out.
    stable_sort(replay.begin(), replay.end(), [](const Toss &a,const Toss &b) {
        return a.centers.back().x < b.centers.back().x;
    });
    for(const auto &t:replay) paths.push_back(t.face);
}

void Game::begin(unsigned seed) {
    rng.seed(seed);
    runes={};forged={};

    for (int i : party) {
        auto &h = u[i];
        for (int id : h.kit.items)
            h.bag.push_back(h.fit(id).value());
        h.refresh();
        h.hp = h.maximum;
    }
    route();
}

void Game::advance() {
    if (++leg > bossLeg()) {
        leg = 0;
        floor++;
        for (int i : party)
            u[i].heal(dungeon()["FloorHeal"]);
    }
    if (leg == bossLeg()){resting.fill(false);phase=Camp;}
    else
        route();
}

void Game::shop() {
    phase = Shop;
    firstPurchase=true;
    stock.clear();
    VI equipment, food;
    for (int i = 1; i < dataSet["Gear"].size(); ++i)
        if (gear(i).value("InShop",i!=4) && i != retiredSword && !gear(i).value("LargerPack", false) && !gear(i).value("EmptyFlask",false))
            (gear(i)["Use"].empty() ? equipment : food).push_back(i);
    shuffle(equipment.begin(), equipment.end(), rng);
    shuffle(food.begin(), food.end(), rng);
    for (int i = 0; i < dungeon().at("EquipmentStock") && i < equipment.size(); i++)
        stock.push_back(equipment[i]);
    for (int i = 0; i < dungeon().at("ConsumableStock") && i < food.size(); i++)
        stock.push_back(food[i]);
}

void Game::battle(bool major,VI formation) {
    feedback.clear();
    foes.clear();
    queue.clear();
    round = 0;
    unbaggedGold=0;
    majorFight=major || leg==bossLeg();
    int count=leg==bossLeg()?3:major?dungeon().at("MajorEnemies").get<int>():1+rng()%dungeon().at("MinorMax").get<int>();
    if(!formation.empty())count=int(formation.size());
    if(formation.empty() && leg!=5 && dungeon().contains("Encounters")){
        vector<VI> options;
        for(auto &e:dungeon()["Encounters"])
            if(e["Floor"]==floor && e["Major"]==major && !e["Units"].empty()) options.push_back(e["Units"].get<VI>());
        if(!options.empty()){formation=options[rng()%options.size()];count=int(formation.size());}
    }
    const auto &level=floorDef(floor);
    int boss=level.at("Boss");
    VI pool=level.at("Roster");
    if(leg==bossLeg())erase(pool,boss);
    int extraHealth=max(0,floor-dungeon().at("ScalingStarts").get<int>()+1)*dungeon().value("FloorHealth",4);
    spawnedCount=count;
    shuffle(pool.begin(),pool.end(),rng);
    for (int j = 0; j < count; j++) {
        int i = 4 + j;
        foes.push_back(i);
        auto &f = u[i];
        f = Unit{};
        f.kind=formation.empty()?pool[j%pool.size()]:formation[j];
        if(leg==bossLeg() && j==1) f.kind=boss;
        auto &m = monster(f.kind);
        f.hp = f.maximum =
            m.value("Health", 1) + extraHealth + dungeon().at("MajorHealth").get<int>() * major;
        f.armor = m.value("Armor", 0) + major*dungeon().at("MajorArmor").get<int>();
    }
    for (int i : party) {
        auto &h = u[i];
        h.relics={};
        h.clearWard();h.expireStatuses("Battle start");
        h.armor = h.sum("Armor");
        h.cover = 0;
        grantPassives(i,"Battle start");
        for (auto &p : h.bag)
            if (gear(p.id).value("Bank", false))
                p.stored += 2;
    }
    nextTurn();
}

bool Game::result() {
    // Resolve after the whole action so area hits cannot pass spores to another casualty.
    int transfer=linkedStatus("Transfer poison");
    for(int id:foes) if(!u[id].hp && u[id].level(transfer)>0){
        int poison=u[id].level(transfer);u[id].setStatus(transfer,0);
        auto survivors=living(foes);
        if(!survivors.empty()) for(int i:party)
            if(int limit=poison && u[i].hp?triggerBonus(i,"Poisoned foe falls","Transfer poison"):0){
                int moved=min(poison,limit);
                u[pick(survivors)].addStatus(transfer,moved);
                poison-=moved;
            }
    }
    for(int i:party) if(!u[i].hp){
        u[i].revert();
        if(!u[i].hp) u[i].incoming.clear();
    }
    // A fallen caster will not receive another turn.
    for(int id=0;id<u.size();++id)if(!u[id].hp && (has(party,id)||has(foes,id)))
        for(auto &unit:u)unit.expireWard(id);
    foes=living(foes);
    bool lost = living(party).empty();
    if (!lost && !living(foes).empty())
        return false;
    awaitingRoll=false;
    loans.clear();
    phase = lost ? Lost : Won;
    if (!lost) {
        reward=0;
        auto &d=dungeon();
        int base=d.at(majorFight?"MajorGold":"MinorGold");
        int growth=d.at(majorFight?"MajorGrowth":"MinorGrowth");
        for(int n=0;n<spawnedCount;++n)
            reward+=base+growth*(floor-1)+(majorFight?0:int(rng()%(1+d.at("MinorVariance").get<int>())));
        chest=Unit{}; chest.stash=true;
        chest.money(clamp(reward,0,200)+unbaggedGold);
        VI loot;
        for(int i=1;i<dataSet["Gear"].size();++i)
            if(gear(i).value("InLoot",true) && i!=retiredSword && !gear(i).value("LargerPack",false) && !gear(i).value("EmptyFlask",false)) loot.push_back(i);
        shuffle(loot.begin(),loot.end(),rng);
        int remaining=d.at(leg==bossLeg()?"BossLoot":"Loot");
        if(!remaining)loot.clear();
        for(int id:loot) if(auto p=chest.fit(id)) {
            chest.bag.push_back(*p);
            if(!--remaining) break;
        }
    }
    for (auto &h : u) {
        h.relics={};
        h.incoming.clear(); h.revert();h.clearWard();h.expireStatuses("Battle end");h.cover=h.armor=0;
    }
    target = -1;
    return true;
}
