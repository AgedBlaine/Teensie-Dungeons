#include "game.hpp"

void Game::roll(bool again) {
    auto &h = hero();
    int best = -1;
    rollId++;
    int fixed=-1,face=0;
    if (!again) {
        int n = h.form>=0 ? petDef(h.form).value("Dice",1) : actor < 4 ? clamp(cls(h.kit.animal).value("Dice", 4) + h.sum("Dice"), 1, 10)
                          : monster(h.kind).value("Dice", 2);
        // Each combatant rolls once per round. Keep the opening die out of
        // the Empower status so it never consumes a stack or a gift marker.
        int golden=h.status[5]+triggerBonus(actor,"Roll","Golden die");
        n = n / (h.status[4] ? 2 : 1) + golden;
        face=triggerBonus(actor,"Roll","Fixed die");
        if(face) ++n;
        for (auto &[_, row] : h.locks)
            for (int v : row)
                n -= v > 0;
        for(auto &unit:u) for(auto &loan:unit.incoming) if(loan.lender==actor) --n;
        if(h.relics.rage) ++n;
        dice.assign(h.status[0] ? 0 : max(0, n), 1);
        rageIndex=h.relics.rage && !dice.empty()?0:-1;
        empoweredCount=min(int(dice.size())-(rageIndex>=0),golden);
        giftedRoll=min({empoweredCount,h.status[5],h.giftedEmpower});
        nativeDice=int(dice.size());
        if(face && nativeDice>0) fixed=int(rageIndex==0 && nativeDice>1);
        loans.clear();
        loans.swap(h.incoming);
        if(!h.status[0]) for(auto &loan:loans) dice.push_back(loan.value);
        frozen.assign(dice.size(),0);
        burnRanks.resize(dice.size());
        iota(burnRanks.begin(),burnRanks.end(),0);
        auto burnRng=rng;
        burnRng.discard(32);
        shuffle(burnRanks.begin(),burnRanks.end(),burnRng);
    }
    frozen.resize(dice.size());
    seeds.resize(dice.size());
    VI active;
    for (int i=0; i<dice.size(); ++i)
        if (loose(i) && (again || !borrowed(i))) {
            frozen[i]=0;
            seeds[i]=rng();
            active.push_back(i);
        }
    replay=rigid::simulate(seeds,false,active);
    if(!again && !h.shame && !active.empty())if(auto p=ruleFor(actor,"Starting dice","Reroll dice")){
        int parity=p->at("Condition")=="All odd";
        if(all_of(active.begin(),active.end(),[&](int i){return (i==fixed?face:replay[i].face)%2==parity;}) &&
           all_of(loans.begin(),loans.end(),[&](auto &loan){return loan.value%2==parity;})){
            activate(actor,*p);
            for(int i:active) seeds[i]=rng();
            replay=rigid::simulate(seeds,false,active);
        }else if(tracePassives)passiveLogMessage("Starting dice skipped, needs "+txt(*p,"Condition"));
    }
    for (int i : active) {
            dice[i] = i==fixed ? face : replay[i].face;
            if (best < 0 || dice[i] > dice[best])
                best = i;
        }
    if(h.shame && !again){
        for(int i:active) dice[i]=1;
        h.shame=false;
    }
    if(best>=0 && h.status[1]) frozen[best]=1;
    if (best >= 0)
        dice[best] = max(1, dice[best] - h.status[1]);
}

void Game::nextTurn() {
    if (result())
        return;
    erase_if(queue, [&](int i) { return !u[i].hp; });
    newRound=queue.empty();
    if (newRound) {
        round++;
        queue = living(party);
        for (int i : living(foes))
            queue.push_back(i);
        for (int i : queue){
            initiativeRolls[i]=make_shared<const Toss>(rng());
            u[i].init = initiativeRolls[i]->face + triggerBonus(i,"Initiative","Initiative");
        }
        stable_sort(queue.begin(), queue.end(), [&](int a, int b) { return u[a].init > u[b].init; });
    }
    actor = queue.front();
    // Expire on the wearer's turn, even if initiative changed or the roll is stunned.
    if(hero().revertNextTurn)hero().revert();
    for(auto &unit:u)unit.expireWard(actor);
    queue.erase(queue.begin());
    turn++;
    traits={};
    for(auto &unit:u)erase_if(unit.relics.charges,[](auto &entry){return entry.second.rule.at("Reset")=="Turn";});
    rageIndex=-1;
    phase = actor < 4 ? Battle : Enemy;
    target = first = enemyCard = -1;
    slots.clear();
    used.clear();
    loans.clear();
    burnRanks.clear();
    for (auto &a : u){
        a.attacked = false;

    }
    auto &h = hero();
    if(actor<4)grantPassives(actor,"Turn start");
    rerolls = h.extra + h.sum("Rerolls");
    h.extra = 0;
    h.hidden=false;h.quills=0;
    dice.clear();
    replay.clear();
    awaitingRoll=true;
}

void Game::rollTurn() {
    awaitingRoll=false;
    roll();
    auto team=actor<4?party:foes;
    for(int i:team) if(summonAction(i,true))return;
}

bool Game::summonAction(int i,bool resolve) {
        auto &guard=u[i];
        if(!guard.hp || !guard.cover || guard.owner!=actor) return false;
        auto &pet=petDef(guard.pet);
        if(pet.value("Decoy",false))return false;
        if(!pet.contains("Techniques")){
            int victim=pick(eligible(J{{"Effects",J::array({J{{"Target","Target"}}})}}));
            if(victim<0) return false;
            int before=u[victim].hp;
            hitUnit(u[victim],pet.value("Power",1));
            combatAudio.push_back("Hit");
            feedback.push_back({victim,indexOf(foes,victim),u[victim].hp-before,1});
            flash(i,victim,before);
            return resolve && result();
        }
        VI rolls(clamp(pet.value("Dice",1),1,10));
        for(auto &v:rolls) v=Toss(rng()).face;
        for(auto &t:pet["Techniques"]){
            auto options=eligible(t);
            if(options.empty()) continue;
            auto ruleset=split(txt(t,"Rule"),'&');
            int left=t.value("Uses",1);
            for(int count=0; !left || count<left; ++count){
                auto picks=payment(rolls,ruleset,false);
                if(picks.empty() || options.empty()) break;
                int total=0;
                for(int j:picks) total+=exchange(rolls[j],0);
                apply(t["Effects"],pick(options),total,0,-1,-1,&t);
                if(resolve && result()) return true;
                options=eligible(t);
            }
        }
        return false;
}

void Unit::finishStatuses(mt19937 &rng){
    for(int i=0;i<status.size();++i)if(status[i]){
        auto &rule=statusRule(i);
        auto &recovery=rule.at("Recovery");
        if(recovery=="Clear" || (recovery=="Roll" && Toss(rng()).face>=status[i]))status[i]=0;
        if(recovery=="Decay" && hp)status[i]=max(0,status[i]-rule.at("Decay").get<int>());
    }
}
