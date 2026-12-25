#include "game.hpp"

void Game::hitUnit(Unit &target,int amount,bool piercing,int bonusPierce) {
    int cover=target.cover;
    target.damage(amount,piercing,trace());
    // The piercing portion belongs to this hit, so Quills retaliates only once.
    if(bonusPierce && target.hp>0)target.damage(bonusPierce,true,trace());
    // Only direct hits retaliate. Never recurse from a reflected hit.
    int retaliation=target.power(StatusOp::Retaliate);
    if(amount>0 && retaliation>0 && (target.kind<0)!=(actor<4) && hero().hp)
        hero().damage(retaliation,true,trace());
    if(cover && !target.cover && valid(party,target.owner))if(auto p=ruleFor(target.owner,"Summon falls","Ward")){
        auto &recipient=p->at("Target")=="Wearer"?u[target.owner]:target;
        int n=activate(target.owner,*p);
        recipient.grantWard(target.owner,n*(p->at("Source")=="Summon dice"?petDef(target.pet).value("Dice",1):1));
    }
}

void Game::apply(const J &effectsList, int victim, int sum, int bonus, int key, int other,
               const J *tech, bool consumable) {
    bool attacked = false, blocked = false, broken = false, healed = false, pierced = false;
    auto &caster=hero();
    auto &relics=caster.relics;
    bool personal=actor<4 && (key>=0 || !tech); // summoned attacks use their own rules
    // All strikes and targets in one technique share its opening attack.
    bool opening=false,firstStrike=true;

    const auto *card=sourceCard(key);
    bool spell=card && card->value("Spell",false);
    auto strip=[&](Unit &unit,int n,bool wardFirst){
        int old=unit.armor;
        broken |= (wardFirst?unit.defense():old)>0 && n>0;
        if(wardFirst) unit.breakDefense(n);
        else unit.armor=max(0,old-n);
        if(personal && unit.kind>=0 && old && !unit.armor)
            traits.brokeLast=true;
    };
    array<int,8> blows{};
    array<bool,8> accents{};
    auto strike = [&](Unit &target, int amount, bool pierce = false) {
        auto &hits=blows[&target-u.data()];
        bool weapon=actor<4 && key>=0 && target.kind>=0 && amount>0;
        int blade=weapon?triggerBonus(actor,"Attack","Pierce",!hits):0;
        if(weapon)amount+=triggerBonus(actor,"Attack","Damage",!hits);
        if(amount>0) ++hits;
        int extra=0,armorBreak=0;
        if(personal && target.kind>=0){
            if(firstStrike){
                opening=triggerBonus(actor,"First attack","Bypass defense")>0;
                relics.fired=true;
                firstStrike=false;
            }
            pierce|=opening;
            spendCharges(spell,amount,armorBreak,extra);
            if(armorBreak)strip(target,armorBreak,false);
        }
        if (amount > 0) {
            int exposed = amount - target.cover;
            blocked |= !pierce && exposed > 0 && target.defense() > 0;
            attacked |= blade || pierce || exposed <= 0 || exposed > target.defense();
            pierced |= blade || pierce;
        }
        hitUnit(target,amount,pierce,blade);
        if(extra && target.hp){hitUnit(target,extra,true);pierced=true;}
    };
    auto allies = actor < 4 ? party : foes, enemies = actor < 4 ? foes : party;
    auto standing=living(allies);
    bool frontRank=!standing.empty() && standing.front()==actor;
    VI meleeRange=living(enemies);
    if(meleeRange.size()>2) meleeRange.resize(2);
    int immediateSummon=-1;
    int rankBefore=indexOf(party,actor);
    auto prior = u;
    int before = u[victim].hp;
    for (auto &e : effectsList) {
        const auto &base=definition(e);
        bool comboEffect=base.at("Op")=="Combo";
        const auto &spec=comboEffect?effectRule(e.value("BonusKind","Damage")):base;
        string kind=txt(spec,"Op"),dest=txt(e,"Target");
        string when=e.value("When",spec.value("When","Always"));
        int n = e.value("Amount", 0) + bonus + (e.value("Dice", false) ? sum : 0);
        bonus = 0;
        if((comboEffect || when=="Combo") && (key<0 || !combo(key)))continue;
        if(when=="Front rank" || when=="Rear rank"){
            if((when=="Front rank")!=frontRank)continue;
        }
        if(kind=="Lend")accents[victim]=true;
        if(kind=="Gold" || kind=="Refund")accents[actor]=true;
        if(consumable && kind=="Golden Six"){
            int count=clamp(n,1,6);
            dice.insert(dice.end(),count,6);
            traits.goldenSixes+=count;
            frozen.resize(dice.size());
            accents[actor]=true;
            continue;
        }
        if(consumable && kind=="Midas"){
            int gold=0;
            for(int &v:dice)if(v>0){gold+=clamp(n,1,99);v=0;}
            slots.clear();
            if(!hero().money(gold))unbaggedGold+=gold;
            accents[actor]=true;
            continue;
        }
        if (kind == "Gold") {
            if(actor<4) hero().money(n);
            continue;
        }
        if (kind == "Swap" || kind == "Swap Allies") {
            int a = kind == "Swap" ? actor : other;
            if (a >= 0 && a!=victim && has(allies, victim) && has(allies, a)){
                accents[a]=accents[victim]=true;
                shift(a, indexOf(allies, victim) - indexOf(allies, a), true);
                if(int n=personal?triggerBonus(actor,"Swap allies","Quills"):0){
                    int id=linkedStatus("Quills");u[a].addStatus(id,n);u[victim].addStatus(id,n);
                }
                if(int n=personal?triggerBonus(actor,"Swap allies","Ward"):0){
                    u[a].grantWard(actor,n);u[victim].grantWard(actor,n);
                }
            }
            continue;
        }
        VI group = dest == "Self"                          ? VI{actor}
                   : dest == "Allies"                      ? allies
                   : dest == "Enemies" || dest == "Others" ? enemies
                                                           : VI{victim};
        for (int id : group) {
            if(tech && tech->value("Melee",false) && has(enemies,id) &&
               !has(meleeRange,id)) continue;
            auto &h = u[id];
            if (!h.hp || (h.hidden() && has(enemies,id)) || (dest == "Others" && id == victim))
                continue;
            // Evaluate target conditions against the pre-cast snapshot. An earlier
            // hit of this same technique must not enable its own sneak bonus.
            if((when=="Previously attacked" && !prior[id].attacked) ||
               (when=="Wounded" && prior[id].hp>=prior[id].maximum) ||
               (when=="Has defense" && !prior[id].defense()))continue;
            if(kind=="Move" || kind=="Give Reroll" || kind=="Unlock" || kind=="Switch Ranks")accents[id]=true;
            if(kind=="Status"){
                int idStatus=statusId(txt(spec,"Status"));
                int amount=spec.value("Fixed",n);
                if(personal && idStatus==linkedStatus("Apply poison") && id>=4 && amount>0)
                    amount+=triggerBonus(actor,"Apply poison","Poison");
                h.addStatus(idStatus,amount,id!=actor);
            } else if(kind=="Strike"){
                int hits=spec.contains("Hits")?e.value("Hits",spec.value("Hits",2)):1;
                for(int j=0;j<hits && h.hp;j++)strike(h,max(0,n),spec.value("Pierce",false));
            } else if (kind == "Heal") {
                int oldHp = h.hp;
                h.heal(max(0,n));
                healed |= h.hp > oldHp;
            } else if (kind == "Armor"){
                h.armor += n;
                if(consumable && h.form>=0)h.baseArmor+=n;
            } else if (kind == "Break Defense") {
                strip(h,n,true);
            } else if (kind == "Lose Health")
                h.hp = max(0, h.hp - n);
            else if (kind == "Purge") {
                h.purge(n);
                if(personal && id<4)h.grantWard(actor,triggerBonus(actor,"Purge ally","Ward"));
            } else if (kind == "Give Reroll") {
                (id==actor?rerolls:h.extra)+=e.value("Count",spec.value("Count",1));
            } else if (kind == "Unlock" && (tech || consumable) && !h.locks.empty()) {
                combatAudio.push_back("Unlock");
                auto &row = h.locks.begin()->second;
                for (auto &v : row)
                    if (v) {
                        v = 0;
                        if(int amount=triggerBonus(actor,"Unlock die","Purge"))h.purge(amount);
                        break;
                    }
                if (accumulate(row.begin(), row.end(), 0) == 0)
                    h.locks.erase(h.locks.begin());
            } else if(kind=="Ward"){h.grantWard(actor,n);}
            else if(kind=="Switch Ranks"){
                auto candidates=living(enemies);erase(candidates,id);
                if(!candidates.empty()){
                    auto &side=id<4?party:foes;
                    shift(id,indexOf(side,pick(candidates))-indexOf(side,id),true);
                }
            } else if(kind=="Revert") h.revert();
            else if (kind == "Summon") {
                int pet=e.value("Creature",0);
                auto &creature=petDef(pet);
                if(creature.value("Form",false)){
                    if(id>=4 || h.form>=0) continue;
                    h.baseHp=h.hp;h.baseMax=h.maximum;h.baseArmor=h.armor;
                    auto duration=card?card->value("FormDuration","Until reverted"):"Until reverted";
                    h.revertNextTurn=e.value("Duration",duration)=="Next turn";
                    h.form=pet;h.hp=h.maximum=creature["Health"];h.armor=creature.value("Armor",0);h.clearWard();h.expireStatuses("Transform");
                    if(auto p=ruleFor(id,"Transform","",pet)){
                        int value=activate(id,*p);
                        if(p->at("Effect")=="Ward")h.grantWard(actor,value);
                        if(p->at("Effect")=="Armor")h.armor+=value;
                        if(p->at("Effect")=="Reroll")(id==actor?rerolls:h.extra)+=value;
                    }
                    continue;
                }
                // Defer until the current effects finish. Summoned actions cannot trigger deployment again.
                if(personal && !creature.value("Decoy",false) && triggerBonus(actor,"Deploy summon","Act immediately"))
                    immediateSummon=id;
                h.owner = actor;
                h.pet = e.value("Creature", 0);
                h.cover = dataSet["Summons"][h.pet]["Health"];
            } else if(kind=="Move"){
                int delta=spec.value("Direction",1)*n;
                if(!spec.at("Hostile").get<bool>()){shift(id,delta,true);continue;}
                bool pull=spec.at("Direction")==-1;
                auto reward=personal && pull && id>=4 && indexOf(foes,id)>0 ? ruleFor(actor,"Pull to front","Gold"):nullptr;
                int previousRank=indexOf(foes,id);
                shift(id,delta);
                if(personal && pull && id>=4 && indexOf(foes,id)<previousRank)
                    caster.grantWard(actor,triggerBonus(actor,"Pull closer","Ward"));
                if(reward && foes.front()==id){
                    int loot=activate(actor,*reward);
                    if(!caster.money(loot)) unbaggedGold+=loot;
                }
                if(personal && id>=4 && n>0)if(int amount=triggerBonus(actor,"Push or pull","Break armor"))strip(h,amount,false);
            }
        }
    }
    if(immediateSummon>=0) summonAction(immediateSummon,false);
    if(personal && indexOf(party,actor)<rankBefore)gainCharge(actor,"Advance");
    // One cue per outcome per cast, including area attacks and repeated hits.
    string choice = tech ? tech->value("Sound", "") : "";
    if (choice != "Silent") {
        VS cues;
        if (!choice.empty())
            cues.push_back(choice);
        else {
            if (attacked)
                cues.push_back(tech ? attackSound(*tech) : pierced ? "Pierce" : "Hit");
            if (broken)
                cues.push_back("Armor break");
            if (blocked)
                cues.push_back("Armor block");
            if (healed)
                cues.push_back("Heal");
        }
        combatAudio.insert(combatAudio.end(), cues.begin(), cues.end());
    }
    if(personal && key>=0){
        // An explicit upgrade event replaces the parent. An absent one inherits it.
        auto &eventSource=tech && tech->contains("PassiveEvent")?*tech:technique(key);
        if(eventSource.contains("PassiveEvent") && eventSource.at("PassiveEvent")!="")
            grantPassives(actor,txt(eventSource,"PassiveEvent"));
    }
    for(int id=0;id<8;++id){
        auto &a=prior[id], &b=u[id];
        int rank=indexOf(id<4?party:foes,id);
        if(rank<0)continue;
        bool changedForm=a.form!=b.form;
        Feedback f{id,rank,changedForm?0:b.hp-a.hp,blows[id],changedForm?0:b.armor-a.armor,
                   b.ward-a.ward,b.cover-a.cover};
        f.special=accents[id] || changedForm || b.extra>a.extra;
        if(a.status!=b.status){
            f.status.resize(conditions.size());
            for(int j=0;j<conditions.size();++j){
                int delta=b.level(j)-a.level(j);
                if(statusCatalog.entries[j].display=="Counter")f.status[j]=delta;
                else if(delta)f.special=true;
            }
        }
        if(f.hp || f.blows || f.armor || f.ward || f.cover || f.special || a.status!=b.status)
            feedback.push_back(f);
    }
    if(prior[victim].form!=u[victim].form) {
        ++impact;
        source=victim;
        hit=-1;
        delta=0;
    } else flash(actor, victim, before);
}
