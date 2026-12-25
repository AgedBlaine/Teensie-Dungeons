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
    int count = floorRule(floor,"PathDice");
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
    runes={};forged={};visitedEvents.clear();mystery=nullptr;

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
    if (++leg > bossLeg(floor)) {
        for (int i : party)u[i].heal(floorRule(floor,"FloorHeal"));
        if(floor>=floorCount() && dungeon().at("EndAfterFinal").get<bool>()){
            phase=Cleared;
            return;
        }
        leg = 0;
        floor++;
    }
    if (leg == bossLeg(floor)){
        resting.fill(false);
        if(beforeBossCamp(floor))phase=Camp;else battle(false);
    }
    else
        route();
}

namespace {
// Sample without replacement. Equal weights retain the original shuffle and RNG stream.
void orderPool(VI &pool,mt19937 &rng,const string &key){
    VI weights;
    for(int id:pool)weights.push_back(gear(id).value(key,1));
    if(adjacent_find(weights.begin(),weights.end(),not_equal_to<int>())==weights.end()){
        shuffle(pool.begin(),pool.end(),rng);
        return;
    }
    int total=accumulate(weights.begin(),weights.end(),0);
    for(int i=0;i+1<pool.size();++i){
        int draw=uniform_int_distribution<int>(0,total-1)(rng),j=i;
        while(draw>=weights[j])draw-=weights[j++];
        swap(pool[i],pool[j]);swap(weights[i],weights[j]);
        total-=weights[i];
    }
}
bool inPool(int id,int floor,bool shop,bool boss=false){
    auto &g=gear(id);
    if(id==retiredSword || g.value("LargerPack",false) || g.value("EmptyFlask",false))return false;
    if(!g.value(shop?"InShop":"InLoot",true) || (!shop && !boss && g.value("BossOnly",false)))return false;
    int last=g.value(shop?"ShopEnd":"LootEnd",0);
    return floor>=g.value(shop?"ShopStart":"LootStart",1) && (!last || floor<=last);
}
}
void Game::shop() {
    phase = Shop;
    firstPurchase=true;
    stock.clear();
    VI equipment, food;
    for (int i = 1; i < dataSet["Gear"].size(); ++i)
        if(inPool(i,floor,true))
            (gear(i)["Use"].empty() ? equipment : food).push_back(i);
    orderPool(equipment,rng,"ShopWeight");
    orderPool(food,rng,"ShopWeight");
    for (int i = 0; i < floorRule(floor,"EquipmentStock") && i < equipment.size(); i++)
        stock.push_back(equipment[i]);
    for (int i = 0; i < floorRule(floor,"ConsumableStock") && i < food.size(); i++)
        stock.push_back(food[i]);
}

void Game::battle(bool major,VI formation) {
    feedback.clear();
    foes.clear();
    queue.clear();
    round = 0;
    unbaggedGold=0;
    const auto &level=floorDef(floor);
    const bool finale=leg==bossLeg(floor);
    majorFight=major || finale;
    int count=finale?floorRule(floor,"BossCount"):major?floorRule(floor,"MajorEnemies"):1+rng()%floorRule(floor,"MinorMax");
    int boss=level.at("Boss"),bonusHP=0,bonusArmor=0;
    if(formation.empty() && dungeon().contains("Encounters")){
        vector<const J*> options;
        unsigned total=0;
        for(const auto &e:dungeon().at("Encounters")){
            if(e.at("Floor")!=floor || e.value("BossFight",false)!=finale ||
                (!finale && (e.at("Major")!=major || leg+1<e.value("FirstPath",1) || leg+1>e.value("LastPath",7))))continue;
            total+=e.value("Weight",1);
            options.push_back(&e);
        }
        if(total){
            auto roll=rng()%total;
            for(auto e:options){
                unsigned weight=e->value("Weight",1);
                if(roll>=weight){roll-=weight;continue;}
                formation=e->at("Units").get<VI>();
                bonusHP=e->value("ExtraHP",0);
                bonusArmor=e->value("ExtraArmor",0);
                break;
            }
        }
    }
    if(!formation.empty())count=int(formation.size());
    VI pool=level.at("Roster");
    if(finale)erase(pool,boss);
    int extraHealth=bonusHP+max(0,floor-floorRule(floor,"ScalingStarts")+1)*floorRule(floor,"FloorHealth");
    spawnedCount=count;
    shuffle(pool.begin(),pool.end(),rng);
    for (int j = 0; j < count; j++) {
        int i = 4 + j;
        foes.push_back(i);
        auto &f = u[i];
        f = Unit{};
        f.kind=formation.empty()?pool[j%pool.size()]:formation[j];
        if(finale && formation.empty() && j+1==floorRule(floor,"BossRank")) f.kind=boss;
        auto &m = monster(f.kind);
        f.hp = f.maximum =
            m.value("Health", 1) + extraHealth + floorRule(floor,"MajorHealth") * major;
        f.armor = m.value("Armor", 0) + bonusArmor + major*floorRule(floor,"MajorArmor");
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
                p.stored += dungeon().at("BankGold").get<int>();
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
        int base=floorRule(floor,majorFight?"MajorGold":"MinorGold");
        int growth=floorRule(floor,majorFight?"MajorGrowth":"MinorGrowth");
        for(int n=0;n<spawnedCount;++n)
            reward+=base+growth*(floor-1)+(majorFight?0:int(rng()%(1+floorRule(floor,"MinorVariance"))));
        chest=Unit{}; chest.stash=true;
        int payout=clamp(reward,0,floorRule(floor,"GoldCap"))+unbaggedGold;
        if(leg==bossLeg(floor))payout+=floorRule(floor,"FloorGold");
        chest.money(min(25*goldStackLimit(),payout));
        VI loot;
        for(int i=1;i<dataSet["Gear"].size();++i)
            if(inPool(i,floor,false,leg==bossLeg(floor)))loot.push_back(i);
        orderPool(loot,rng,"LootWeight");
        int remaining=floorRule(floor,leg==bossLeg(floor)?"BossLoot":"Loot");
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
