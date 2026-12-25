#include "game.hpp"

void Game::enemyTurn() {
    auto &h = hero();
    auto &m = monster(h.kind);
    auto &list = m["Techniques"];
    if (valid(list, enemyCard)) {
        int limit = list[enemyCard].value("Uses", 1);
        if (!limit || casts(enemyCard) < limit)
            --enemyCard;
    }
    while (h.hp && ++enemyCard < list.size()) {
        auto &t = list[enemyCard];
        auto options=actionTargets(t,t);
        if(options.empty()) continue;
        auto ruleset = split(txt(t, "Rule"), '&');
        auto picks=payment(dice,ruleset,true);
        if (picks.empty())
            continue;
        for (int i : slots[enemyCard])
            dice[i] = 0;
        slots[enemyCard] = picks;
        used.push_back(enemyCard);
        if (int mask = t.value("LockMask", 0)) {
            VI held(picks.size());
            for (int j = 0; j < picks.size(); ++j)
                if (mask & (1 << j)) held[j] = dice[picks[j]];
            bindDice(enemyCard, held);
        }
        int total = 0;
        for (int i : picks)
            total += dice[i];
        int id=pick(options);
        payBurn(picks);
        int bonus = enemyFront(actor,t);
        apply(t["Effects"], id, total, bonus, -1, -1, &t);
        if (h.hp && !friendly(t) && !m["Effects"].empty())
            apply(m["Effects"], id);
        result();
        return;
    }
    h.finish(rng);
    nextTurn();
}

bool Game::slotOK(int i, int k, int pos) const {
    if (phase != Battle || target != -1 || !loose(i) || !canUse(k))
        return false;
    if((borrowed(i) || temporaryDie(i)) && (givesDie(activeTech(k)) || (pos>=0 && pos<2 && (activeTech(k).value("LockMask",0)&(1<<pos))))) return false;
    auto r = split(txt(activeTech(k), "Rule"), '&');
    if (!valid(r, pos) || !matches(dice[i], r[pos]))
        return false;
    if (slots.count(k)) {
        auto &row = slots.at(k);
        if (!valid(row, pos) || row[pos] >= 0)
            return false;
        for (int n : row)
            if (r[pos] == "Double" && n >= 0 && dice[n] != dice[i])
                return false;
    }
    return true;
}

bool Game::needsStew() const {
    for (int i : party)
        if (u[i].hp < u[i].maximum && !u[i].cannotHeal())
            return true;
    return false;
}

bool Game::transfer(Cmd c) {
    if((!valid(party,c.j) && !(phase==Won && c.j==4)) || !(valid(party,c.k) || (phase==Won && c.k==4))) return false;
    if(phase==Draft || phase==Path)return false;
    auto &src=c.k==4 ? chest : u[c.k];
    auto &dst=c.j==4 ? chest : u[c.j];
    int idx=src.item(c.i);
    if(idx<0 || c.r<0 || c.r>3) return false;
    Piece p=src.bag[idx];
    if(p.worn()) return false;
    auto backup=src.bag;
    int amount=coin(p.id) ? c.amount : 0;
    if(coin(p.id) && (amount<1 || amount>p.stored)) return false;
    if(coin(p.id) && amount<p.stored) src.bag[idx].stored-=amount;
    else src.bag.erase(src.bag.begin()+idx);
    p.r=c.r;
    if(coin(p.id)) {
        for(auto &q:dst.bag) if(coin(q.id)&&q.x==c.x&&q.y==c.y) {
            if(q.stored+amount>goldStackLimit()) {src.bag=backup;return false;}
            q.stored+=amount;
            return true;
        }
        p.id=dst.newPile();
        p.stored=amount;
    }
    if(!coin(p.id)){
        p.id=gearId(p.id);
        if(gear(p.id).value("EmptyFlask",false) && dst.item(p.id)>=0){
            auto &stack=dst.bag[dst.item(p.id)];
            if(stack.x!=c.x || stack.y!=c.y){src.bag=backup;return false;}
            stack.stored+=p.stored;
            return true;
        }
        if(c.j==4 && dst.item(p.id)>=0){
            p.id+=chestBase;
            while(dst.item(p.id)>=0) p.id+=coinBase;
        }
    }
    if(p.id<0 || dst.item(p.id)>=0) {src.bag=backup; return false;}
    p.x=c.x;p.y=c.y;
    if(!dst.fits(p)) {src.bag=backup;return false;}
    dst.bag.push_back(p);
    if(c.k!=4) src.refresh();
    if(c.j!=4) dst.refresh();
    return true;
}

void Game::refund(int d,int value) {
    dice[d]=value;
    traits.spentValues[d]=0;
    if(valid(frozen,d)) frozen[d]=0;
}

void Game::refundSpent(const string &event,const VI &row){
    auto p=ruleFor(actor,event,"Refund die");
    if(!p)return;
    int chosen=-1;
    for(int d:row){
        if(!valid(dice,d) || dice[d] || !valid(traits.spentValues,d) || !traits.spentValues[d])continue;
        if(chosen<0 || traits.spentValues[d]<traits.spentValues[chosen])chosen=d;
        if(p->at("Target")=="First spent")break;
    }
    if(chosen>=0)refund(chosen,activate(actor,*p));
    else if(tracePassives)passiveLogMessage("No spent die to refund for "+event);
}
void Game::refundArmorBreak(){
    if(!exchange(traits.brokeLast,false))return;
    VI row(dice.size());iota(row.begin(),row.end(),0);
    refundSpent("Break last armor",row);
}

bool Game::act(Cmd c) {
    if(!command(c)) return false;
    for(int i:party) u[i].packFlasks();
    return true;
}

bool Game::command(Cmd c) {
    if(phase==Cleared)return false;
    if(phase==Path && c.op!=PickPath && c.op!=Vote) return false;
    if(awaitingRoll){
        if(c.op!=RollTurn || (phase!=Enemy && phase!=Battle)) return false;
        rollTurn();
        return true;
    }
    if(c.op==RollTurn) return false;
    int i = c.i, k = c.k, j = c.j;
    if(c.op==Engrave && phase==Forge){
        if(!valid(forged,k) || forged[k])return false;
        if(i==-1){forged[k]=true;return true;}
        if(!valid(party,c.j) || !has(innates(c.j),i) || runes[c.j].count(i))return false;
        runes[c.j][i]=runeVersion(technique(i));forged[k]=true;
        return true;
    }
    if (c.op == PickPath && phase == Path && pathChoice(i)) {
        resting.fill(false);
        if(i==merchantRoute)shop();
        else if(i==forgeRoute){phase=Forge;forged.fill(false);}
        else if(i==campRoute)phase=Camp;
        else{
            int kind=RouteRules(routeData(floor)).kind(paths[i]);
            if(kind==2)enterMystery();else battle(kind==1);
        }
        return true;
    }
    if (c.op == Vote && phase == Path && valid(votes, k) && pathChoice(i)) {
        votes[k] = votes[k] == i ? -1 : i;
        return true;
    }
    if (c.op == Next && (phase == Won || phase == Camp || phase == Shop || phase == Mystery || phase==Forge)) {
        if(phase==Mystery && !mystery.is_null() && i!=-1)return resolveChoice(i,true);
        if (phase == Camp)
            for (int id : party) {
                u[id].locks.clear();
                u[id].heal((u[id].maximum * floorRule(floor,"CampHeal") + 99) / 100);
            }
        if(phase==Camp && leg==bossLeg(floor))battle(false);else advance();
        return true;
    }
    if(c.op==RestVote && phase==Camp && valid(party,k)) {
        resting[k]=!resting[k]; return true;
    }
    if(c.op==CampUse && phase==Camp && valid(party,k) && valid(party,c.j) && u[k].item(i)>=0) {
        auto &effects=gear(i)["Use"];
        if(effects.empty()) return false;
        for(auto &e:effects) if(operation(e)!="Heal") return false;
        auto &patient=u[c.j];
        if(patient.hp>=patient.maximum || patient.cannotHeal()) return false;
        for(auto &e:effects) patient.heal(e.value("Amount",0));
        u[k].bag.erase(u[k].bag.begin()+u[k].item(i));
        drank(i);
        return true;
    }
    if(c.op==Give) return transfer(c);
    if (c.op == Stew && phase == Shop && valid(party,k) && needsStew() && pay(shopCost(dungeon().value("StewCost", 15)))) {
        firstPurchase=false;
        for (int id : party)
            u[id].heal(dungeon()["StewHeal"]);
        return true;
    }
    if (c.op == Buy || c.op == Sell || c.op == Move || c.op == BreakBank) {
        if (phase == Draft || !valid(party, k) || (!valid(dataSet["Gear"], i) && !(c.op==Move && coin(i))))
            return false;
        auto &h = u[k];
        int pos = h.item(i);
        int price = gear(i)["Price"];
        if (c.op == Buy) {
            if(phase!=Shop || !has(stock,i)) return false;
            auto prior=u;
            if(!pay(shopCost(price))) return false;
            auto p=h.fit(i);
            if(c.j==1){
                Piece placed{i,c.x,c.y,c.r};
                if(h.item(i)>=0 || !h.fits(placed)){u=move(prior);return false;}
                p=placed;
            }
            if(!p){u=move(prior);return false;}
            firstPurchase=false;
            stock[indexOf(stock,i)]=-1;
            h.bag.push_back(*p);
        } else {
            if (pos < 0)
                return false;
            auto p = h.bag[pos];
            if (c.op == Move) {
                p.x = c.x;
                p.y = c.y;
                p.r = c.r;
                if (p.worn() || !h.fits(p))
                    return false;
                h.bag[pos] = p;
                return true;
            }
            if (c.op == Sell) {
                if (phase != Shop)
                    return false;
                if (p.worn() &&
                    count_if(h.bag.begin(), h.bag.end(), [](auto a) { return a.worn(); }) == 1)
                    for (auto a : h.bag)
                        if (!a.worn() && !h.fits(a, 3))
                            return false;

            } else {
                if (!gear(i).value("Bank", false))
                    return false;

            }
            auto before=h.bag;
            if(gear(i).value("EmptyFlask",false) && p.stored>1) h.bag[pos].stored--;
            else h.bag.erase(h.bag.begin() + pos);
            if(!h.money(c.op==Sell ? salePrice(price) : p.stored)) {h.bag=before; return false;}
        }
        h.refresh();
        return true;
    }
    if (phase == Enemy && c.op == EnemyTick) {
        enemyTurn();
        return true;
    }
    if (phase != Battle)
        return false;
    auto &h = hero();
    if (c.op == End) {
        int before=h.hp;
        h.finish(rng);
        if(h.hp<before) feedback.push_back({actor,indexOf(party,actor),h.hp-before,0});
        nextTurn();
        return true;
    }
    if (h.stunned())
        return false;
    if (c.op == Reroll && rerolls > 0 && target < 0) {
        for (int d = 0; d < dice.size(); d++)
            if (loose(d)) {
                --rerolls;
                roll(true);
                return true;
            }
    }
    if (c.op == Use && target < 0 && h.item(i) >= 0 && !gear(i)["Use"].empty()) {
        int victim=c.j<0 ? actor : c.j;
        if(!validItemTarget(i,victim)) return false;
        auto &es = gear(i)["Use"];
        if(es.size()==1 && operation(es[0])=="Midas" && none_of(dice.begin(),dice.end(),[](int d){return d>0;}))return false;
        if (es.size() == 1 && operation(es[0]) == "Heal" && es[0]["Target"] == "Self" &&
            (h.hp == h.maximum || h.cannotHeal()))
            return false;
        h.bag.erase(h.bag.begin() + h.item(i));
        drank(i);
        apply(es,victim,0,0,-1,-1,nullptr,true);
        refundArmorBreak();
        if (!result() && !h.hp)
            nextTurn();
        return true;
    }
    if (c.op == Undo && i >= 0 && assigned(i)) {
        for (auto &[key, row] : slots)
            for (int &d : row)
                if (d == i)
                    d = -1;
        first = target = -1;
        return true;
    }
    if (c.op == Slot && slotOK(i, k, j)) {
        auto &row = slots[k];
        row.resize(split(txt(activeTech(k), "Rule"), '&').size(), -1);
        row[j] = i;
        if (!has(row, -1))
            target = k;
        return true;
    }
    if (c.op != Cast || target < 0 || !canUse(target))
        return false;
    k = target;
    auto &t = activeTech(k);
    if (!validTarget(i))
        return false;
    if (hasOperation(t, "Swap") && i == actor)
        return false;
    if (hasOperation(t, "Swap Allies")) {
        if (first < 0) {
            first = i;
            return true;
        }
        if (i == first)
            return false;
        swap(i, first);
    }
    auto &row = slots.at(k);
    int total = 0, mask = t.value("LockMask", 0);
    VI held;
    for (int d = 0; d < row.size(); d++) {
        int v = dice.at(row[d]);
        total += v;
        held.push_back(mask & (1 << d) ? v : 0);
    }
    if(givesDie(t)){
        if(mask || i==actor || i>=4) return false;
        for(int d:row) if(borrowed(d)) return false;
        bool reroll=any_of(t.at("Effects").begin(),t.at("Effects").end(),[](auto &e){return operation(e)=="Lend" && definition(e).value("Reroll",false);});
        for(int d:row) u[i].incoming.push_back({reroll?Toss(rng()).face:dice[d],actor,h.kit.animal,h.form});
    }
    payBurn(row);
    for(int d:row) if(borrowed(d)){
        int owner=loans[d-nativeDice].lender;
        if(int n=triggerBonus(owner,"Ally spends loan","Ward"))h.grantWard(owner,n);
    }
    if(mask){
        bindDice(k,held);
        if(int face=triggerBonus(actor,"Lock die","Set dice")){
            for(int j=0;j<dice.size();++j) if(loose(j)){
                dice[j]=face;
                if(valid(frozen,j))frozen[j]=0;
            }
        }
        if(int burn=triggerBonus(actor,"Lock die","Burn all")){
            for(int id:living(foes)) u[id].addStatus(linkedStatus("Burn all"),burn);
        }
    }
    traits.brokeLast=false;
    apply(t["Effects"], i, total, front(k), k, first, &t);
    if(any_of(t["Effects"].begin(),t["Effects"].end(),[&](auto &e){
        return operation(e)=="Lose Health" && (e["Target"]=="Self" || (e["Target"]=="Target" && i==actor))
               && (e.value("Amount",0)>0 || e.value("Dice",false));
    })) gainCharge(actor,"Health cost");
    traits.spentValues.resize(dice.size());
    bool doubles=row.size()==2 && dice[row[0]]==dice[row[1]];
    for (int d = 0; d < row.size(); d++) {
        auto &v = dice[row[d]];
        int old = v;
        if(old==6) h.grantWard(actor,triggerBonus(actor,"Spend a six","Ward"));
        v = 0;
        if (held[d] || givesDie(t))
            continue;
        for (auto &e : t["Effects"]) {
            auto &spec=definition(e);
            if(spec.at("Op")!="Refund")continue;
            auto &mode=spec.at("Mode");
            if(mode=="Flip"){
                v=old=7-old;
                rerolls+=triggerBonus(actor,"Flip refund","Reroll");
            }
            if(mode=="Mirror"){
                v=old;
                int lowest=-1;
                for(int j=0;j<dice.size();++j)
                    if(loose(j) && dice[j]<old && (lowest<0 || dice[j]<dice[lowest])) lowest=j;
                if(lowest>=0) dice[lowest]=old;
            }
            if(mode=="Adjust")v=old=clamp(old+e.value("Step",spec.value("Step",1)),1,6);
            if(mode=="Reroll"){
                if(valid(frozen,row[d])) frozen[row[d]]=0;
                v = old = Toss(rng()).face;
            }
        }
        if(!v) traits.spentValues[row[d]]=old;
    }
    if(doubles){
        if(auto p=ruleFor(actor,"Spend doubles","Decoy")){
            int ally=-1;
            for(int j:party)if(u[j].hp && !u[j].cover && (p->at("Target")!="Wearer" || j==actor) &&
                              (ally<0 || u[j].hp<u[ally].hp))ally=j;
            if(ally>=0){
                for(int j=0;j<dataSet["Summons"].size();++j)if(petDef(j).value("Decoy",false)){
                    u[ally].pet=j;u[ally].owner=actor;u[ally].cover=activate(actor,*p);
                    break;
                }
            }else if(tracePassives)passiveLogMessage("No uncovered ally for Decoy");
        }
        refundSpent("Spend doubles",row);
    }
    refundArmorBreak();
    used.push_back(k);
    slots.erase(k);
    first = target = -1;
    if (!result() && !h.hp)
        nextTurn();
    return true;
}
