#pragma once
Game combatTests(function<void(bool,string)> check){
    using namespace fx;
    Game fight;
    fight.begin(31);
    fight.battle(true);
    fight.act({RollTurn});
    for(int j=0;j<3;++j) fight.u[4+j].kind=j;
    fight.phase = Battle;
    fight.actor = 3;
    fight.dice = {3, 2, 5};
    fight.rerolls = 0;
    testClassGear(check,fight);
    {
        Game duel=fight;
        duel.hero().kit.skills={46,1};
        duel.hero().bag.clear();
        duel.u[4].armor=2;
        duel.u[4].hp=duel.u[4].maximum=30;
        duel.dice={2,5};
        duel.nativeDice=2;
        require(has(cls(0)["Innates"],46) && txt(skill(46))=="Bladework","Knight Bladework option");
        check(duel.act({Slot,0,92,0}) && duel.act({Cast,4}) && duel.dice[0]==5 && !duel.u[4].armor,
              "Bladework Feint breaks defense and flips the die");
        check(duel.act({Slot,0,93,0}) && duel.act({Cast,4}) && duel.u[4].hp==23,
              "Bladework Finishing Cut spends the flipped die and triggers Combo");
    }
    for(int i=0;i<5;++i){
        auto g=fight;
        auto &h=g.hero();
        h.kit.choose(20+i);h.kit.items[1]=48+i;
        require(h.kit.ok(),"recruit gear choice");
        h.bag.clear();h.bag.push_back(h.fit(48+i).value());
        g.nativeDice=3;g.foes={4,5,6};
        for(int j:g.foes){g.u[j].hp=g.u[j].maximum=30;g.u[j].armor=0;}
        auto cast=[&](int k,int d,int target){
            require(g.act({Slot,d,k,0}) && g.act({Cast,target}),"recruit gear cast "+str(k));
        };
        if(i==0){
            cast(72,1,1);
            g.apply(skill(36)["First"]["Effects"],2);
            require(g.u[4].hp+g.u[5].hp+g.u[6].hp==88,"one immediate attack");
            g.rollTurn();
            require(g.u[4].hp+g.u[5].hp+g.u[6].hp==84,"both turrets act normally");
        }else if(i==1){
            cast(75,0,4);
            require(g.dice==VI{0,6,6} && h.locks[75]==VI{3},"turn only loose dice");
        }else if(i==2){
            cast(77,1,1);
            g.apply(skill(38)["Second"]["Effects"],2);
            require(h.quills==2 && g.u[1].quills==2 && !g.u[2].quills,"briar once");
        }else if(i==3){
            h.kit.skills[1]=8;g.dice={5,5,1};
            g.u[1].hp=1;g.u[1].cover=2;g.u[2].hp=2;
            require(g.act({Slot,0,17,0}) && g.act({Slot,1,17,1}) && g.act({Cast,4}) &&
                g.u[2].cover==4 && petDef(g.u[2].pet).value("Decoy",false) && g.u[1].cover==2,"inkpot");
        }else{
            cast(80,0,6);
            g.apply(skill(40)["First"]["Effects"],5);
            require(h.funds()==2,"first pull only");
        }
        check(true,txt(gear(48+i),"name")+" passive");
    }
    for(int id=20;id<30;++id){
        Game g=fight;
        g.hero().kit.choose(id);
        g.hero().bag.clear();
        g.nativeDice=3;
        g.foes={4,5,6};
        for(int foe:g.foes){g.u[foe].hp=g.u[foe].maximum=20;g.u[foe].armor=0;}
        Packet packet{.type=Launch};packet.builds[3].pack(g.hero().kit);
        auto bytes=wire::encode(packet); Packet decoded{};
        require(wire::decode(bytes.data(),bytes.size(),decoded) && decoded.builds[3].kit().ok() &&
                decoded.builds[3].animal==id,"new hero wire round trip");
        auto cast=[&](int n,int die,int victim){
            int k=g.hero().kit.skills[0]*2+n;
            require(g.act({Slot,die,k,0}) && g.act({Cast,victim}),"new technique "+txt(technique(k)));
        };
        if(id==20){
            cast(0,1,2);
            g.u[4].armor=1;
            cast(1,0,4);
            require(g.u[2].cover==5 && g.u[4].hp==17,"wind up and strip");
            g.rollTurn();
            require(g.u[4].hp+g.u[5].hp+g.u[6].hp==55,"turret fires on owner turn");
        }else if(id==21){
            cast(0,1,3);cast(1,0,4);
            require(g.dice[1]==5 && g.u[4].shame && !g.hero().locks.empty(),"oracle");
            g.actor=4;g.roll();
            require(all_of(g.dice.begin(),g.dice.end(),[](int d){return d==1;}),"ill omen");
        }else if(id==22){
            cast(0,0,3);cast(1,1,1);
            require(g.party[0]==1 && g.u[1].ward==2,"intercept");
            g.actor=4;g.hitUnit(g.u[3],1);
            require(g.hero().hp==18,"quills retaliate against a blocked hit");
        }else if(id==23){
            cast(0,2,3);cast(1,0,4);
            require(g.dice==VI{0,5,5} && g.foes.front()!=4 && g.u[4].status[4],"mirrorcraft");
            g.dice[1]=4;
            require(g.act({Slot,1,thirdBase+39,0}) && g.act({Cast,1}) && g.u[1].cover==4,"body double");
            g.rollTurn();
            require(g.u[4].hp+g.u[5].hp+g.u[6].hp==60,"decoys do not attack");
            int hp=g.u[1].hp;g.hitUnit(g.u[1],3);
            require(g.u[1].hp==hp && g.u[1].cover==1,"decoy takes damage");
        }else if(id>=25){
            auto &h=g.hero();
            h.bag.push_back(h.fit(h.kit.items.front()).value());
            h.ward=0;
            if(id==25){
                cast(0,0,3);
                require(g.dice[0]>0,"gambler reroll");
                g.dice[2]=6;cast(1,2,4);
                require(h.ward==2 && g.u[4].hp==12,"clover chip");
            }else if(id==26){
                cast(0,0,4);cast(1,1,2);
                require(g.u[4].status[2]==3 && g.u[2].extra==1,"atomizer and salts");
            }else if(id==27){
                cast(0,0,6);cast(1,1,6);
                require(h.ward==2 && g.u[6].hp==14 && g.foes[1]==6,"champion belt");
            }else if(id==28){
                cast(0,0,3);cast(1,2,4);
                require(g.dice[0]==4 && g.rerolls==1 && g.u[4].status[1]==2,"violet watch");
            }else{
                h.status[2]=2;
                g.u[6].armor=1;
                cast(0,1,3);cast(1,0,4);
                require(!h.status[2] && h.ward==1 && g.u[6].hp==18,"echo conch");
            }
        }else{
            cast(0,0,6);cast(1,1,6);
            require(g.foes[0]==6 && g.u[6].hp==16 && g.u[4].hp==19 && g.u[5].hp==19,"privateering");
        }
        check(true,txt(cls(id))+" starting kit and signature techniques");
    }
    {
        auto saved=game;game=fight;
        Lobby peer;peer.id=1;peer.host=peer.self=peer.members[3]=10;
        Packet sent{};int sends=0;
        peer.testSend=[&](const Packet &p){sent=p;++sends;return true;};
        auto remote=game;
        int key=game.cards(3).front();
        int die=0;while(die<3 && !game.slotOK(die,key,0))++die;
        check(die<3 && peer.action({Slot,die,key,0}) && peer.action({Undo,die}) &&
              peer.action({Slot,die,key,0}) && !sends,"local slot and undo use no packets");
        int victim=0;while(victim<8 && !game.validTarget(victim))++victim;
        check(victim<8 && peer.action({Cast,victim}) && sends==1 &&
              Lobby::replay(remote,sent) && remote.dice==game.dice && remote.used==game.used,
              "single cast packet replays on unprepared peer");
        auto bytes=wire::encode(sent);
        Packet decoded{};
        for(int i=0;i<int(bytes.size());i++)require(!wire::decode(bytes.data(),i,decoded),"short packet accepted");
        check(bytes.size()<40 && wire::encode(Packet{.type=Commit,.cmd={End}}).size()==26,
              "compact commands and truncated packet checks");
        game=move(saved);
    }
    {
        Game guard = fight;
        guard.actor = 4;
        guard.phase = Enemy;
        guard.dice = {3, 2};
        guard.u[4].kind=0;guard.party={3};auto &target=guard.u[3];
        target.armor = 0;
        int hp = target.hp;
        guard.enemyTurn();
        check(guard.enemyCard == 0 && guard.slots.at(0) == VI{1} && target.hp == hp-2,
              "leftmost legal card uses rolled damage without major enemy bonus");
        guard.enemyTurn();
        check(guard.enemyCard == 1 && guard.slots.at(1) == VI{0} && target.hp == hp-5,
              "next card uses remaining die");
        guard.slots.clear();
        guard.used.clear();
        guard.enemyCard = -1;
        guard.dice = {3};
        guard.enemyTurn();
        check(guard.enemyCard == 1 && !guard.slots.count(0), "skip an unaffordable enemy card");
    }
    {
        auto &t=technique(1);
        auto old=t;
        t["Friendly"]=false;
        t["Melee"]=true;
        fight.target=1;
        check(fight.validTarget(4)&&fight.validTarget(5)&&!fight.validTarget(6),"melee front two");
        fight.actor=6;
        check(fight.eligible(t)==VI{fight.party[0],fight.party[1]},"enemy melee targeting");
        fight.actor=3;fight.target=-1;
        t=old;
        auto originalScroll=gear(3);
        gear(3)["Use"][0]["Target"]="Target";
        gear(3)["Melee"]=true;
        check(!fight.validItemTarget(3,6) && fight.validItemTarget(3,4) && !fight.validItemTarget(3,0),
              "targeted item validation");
        gear(3)=originalScroll;
    }
    {
        Game probe=fight;
        probe.phase=Enemy;probe.actor=4;probe.hero().kind=8;probe.hero().armor=20;
        probe.dice={1};probe.enemyTurn();
        check(probe.hero().armor==0 && probe.enemyCard==0,"mandatory shield drop on one");
        auto &far=monster(7)["Techniques"][0];
        check(probe.eligible(far)==VI{1,0},"long range uses rear ranks only");
        set<int> hit;
        for(int n=0;n<100;n++)hit.insert(probe.pick(probe.eligible(far)));
        check(hit==set<int>{0,1},"both rear targets reachable");
        for(int k=4;k<dataSet["Monsters"].size();++k){
            auto enemy=fight;enemy.phase=Enemy;enemy.actor=4;enemy.hero().kind=k;
            enemy.dice=VI(monster(k).value("Dice",1),6);
            for(int q=0;q<10 && enemy.turn==fight.turn && enemy.phase==Enemy;q++) enemy.enemyTurn();
            require(enemy.turn!=fight.turn || enemy.phase!=Enemy,"enemy turn must finish");
        }
        check(true,"creature turns including the Rimevault");
        verifyFloors();
        check(true,"floor specific encounters");
        probe=fight;
        probe.floor=3;probe.leg=bossLeg();probe.phase=Won;
        check(probe.act({Next}) && probe.floor==4 && probe.leg==0,"descend into the Rimevault");
        int frostCount=0,coldCount=0;
        for(int id:floorDef(4)["Roster"]){
            auto &m=monster(id);
            ++frostCount;
            for(auto &t:m["Techniques"])if(hasEffect(t,"Chilly")){++coldCount;break;}
        }
        check(frostCount>=5 && coldCount*2>=frostCount,"Chilly on half the regular frost enemies");
        probe.leg=bossLeg();probe.battle(false);
        probe.phase=Enemy;probe.actor=5;probe.dice={2,2,3,4};probe.enemyCard=-1;
        probe.enemyTurn();
        for(int id:probe.party)if(probe.u[id].hp)require(probe.u[id].status[1]>0,"Whiteout chills the party");
        check(probe.u[5].kind==floorDef(4)["Boss"],"Frozen Death Knight");
        probe=fight;
        probe.u[3].shame=true;probe.roll();
        check(!probe.hero().shame && all_of(probe.dice.begin(),probe.dice.end(),[](int v){return v==1;}),"Shame forces ones");
        auto &lone=monster(26)["Techniques"];
        check(lone[0]["Rule"]=="Even" && lone[1]["Rule"]=="Odd","Lonesome split");
        probe.u[4].hidden=true;probe.target=1;
        check(!probe.validTarget(4),"hidden enemy untargetable");
        probe=fight;probe.u[3].cover=12;probe.u[3].owner=3;probe.u[3].pet=3;
        probe.queue={3};int flashes=probe.impact;
        probe.nextTurn();probe.act({RollTurn});
        check(probe.impact==flashes+2,"Imp rolls for Charm and Knife Throw");
        probe=fight;
        int hp=probe.hero().hp;
        for(int id:{5,7,6}){
            auto e=skill(19)["Second"]["Effects"][0];
            e["Kind"]="Damage";e["Target"]="Target";e["Dice"]=true;
            selectForm(e,id);
            auto saved=J::parse(e.dump());
            auto shaped=fight;
            shaped.apply(J::array({saved}),3);
            check(fxForm(saved)==id && saved["Target"]=="Self" && !saved.value("Dice",true) &&
                  shaped.hero().form==id && shaped.hero().maximum==petDef(id)["Health"],
                  "Studio FX "+txt(petDef(id))+" Form selection and cast");
            shaped.apply(technique(formBase+id*2)["Effects"],3);
            check(shaped.hero().form<0 && shaped.hero().hp==hp,"Studio FX manual Revert");
            // Exercise all three Wildshaping slots, including the Studio third slot.
            auto timed=fight;
            auto &druid=timed.hero();
            druid.kit.choose(8);
            druid.kit.skills={wildshapingSkill,18};
            druid.bag.clear();
            druid.hp=9;druid.maximum=22;druid.armor=4;
            int key=id==6?thirdBase+wildshapingSkill:2*wildshapingSkill+(id==7);
            auto originalCard=skill(wildshapingSkill);
            setTriple(skill(wildshapingSkill),true);
            auto &cast=technique(key);
            cast["Effects"]=J::array({saved});
            cast["Rule"]="Any";cast["LockMask"]=0;
            require(timed.act({Slot,0,key,0}) && timed.act({Cast,3}),"cast Wildshaping technique");
            skill(wildshapingSkill)=originalCard;
            require(druid.form==id && druid.revertNextTurn,"Wildshaping schedules reversion");
            auto early=timed;
            early.hero().hp=0;
            early.result();
            require(early.hero().hp==9 && !early.hero().revertNextTurn,"depleted form clears pending reversion");
            druid.hp=1;druid.armor=0;
            timed.queue={4,3};
            timed.nextTurn();
            require(timed.actor==4 && druid.form==id,"form persists through enemy turn");
            timed.nextTurn();
            require(timed.actor==3 && timed.awaitingRoll && druid.form<0 && !druid.revertNextTurn &&
                    druid.hp==9 && druid.maximum==22 && druid.armor==4 &&
                    timed.cards(3)==VI{2*wildshapingSkill,36},"restore Druid before rolling");
            check(timed.act({RollTurn}) && timed.nativeDice==cls(8)["Dice"].get<int>(),
                  "Wildshaping "+txt(petDef(id))+" reverts before next turn's dice");
        }
        probe.apply(skill(19)["Second"]["Effects"],3);
        check(probe.delta==0 && probe.hit==-1 && probe.hero().form==5 && probe.hero().hp==12 && probe.cards(3)==VI{formBase+10},"bear form");
        probe.apply(technique(formBase+10)["Effects"],3);
        check(probe.delta==0 && probe.hit==-1 && probe.hero().form<0 && probe.hero().hp==hp,"manual revert");
    }
    auto &foe = fight.u[4];
    foe.hp = 26;
    foe.armor = 3;
    {
        Game guard=fight;
        guard.actor=4;guard.phase=Enemy;
        auto &g=guard.hero();g.kind=0;g.hp=3;g.status[7]=1;
        guard.dice={2,4};guard.burnRanks={0,1};
        guard.enemyTurn();
        check(guard.slots.at(0)==VI{1} && g.hp==3,"enemy prefers safe payment");
        guard.enemyTurn();
        check(g.hp==1 && guard.slots.at(1)==VI{0},"enemy spends nonlethal burning die");
        guard.slots.clear();
        guard.dice={3,3,5,5};guard.burnRanks={0,1,2,3};g.hp=5;g.status[7]=2;
        const VS pairRules={"Double","Double"};
        check(guard.payment(guard.dice,pairRules,true)==VI{2,3},"safe doubles preferred");
        guard.dice={3,3};g.hp=4;
        check(guard.payment(guard.dice,pairRules,true).empty(),"lethal doubles skipped");
        g.hp=2;guard.dice={4};guard.enemyCard=-1;guard.used.clear();
        guard.enemyTurn();
        check(g.hp==2 && !g.status[7] && guard.actor!=4,"enemy declines lethal burn and takes no end damage");
    }
    {
        Game hot=fight;
        auto &h=hot.hero();
        h.status[7]=6; h.armor=9; h.ward=7; h.cover=6;
        hot.roll();
        require(hot.burnCost({0,1})==4,"Burn 6 covers available dice");
        auto ranks=hot.burnRanks;
        hot.roll(true);
        require(ranks==hot.burnRanks,"burn sticks on reroll");
        auto old=technique(0);
        technique(0)["Rule"]="Any&Any";
        int hp=h.hp;
        require(hot.act({Slot,0,0,0}) && hot.act({Slot,1,0,1}) && hot.act({Undo,1}) && h.hp==hp,"no burn until committed");
        check(hot.act({Slot,1,0,1}) && hot.act({Cast,2}) && h.hp==hp-4 && h.armor==9 && h.cover==6 && h.ward==7,"two burning dice bypass defense");
        technique(0)=old;
        h.finish(hot.rng);
        check(!h.status[7] && h.hp==hp-4,"no passive burn damage");
    }
    auto effect = [](string k, int n, string dest = "Target") {
        return J{{"Kind", k}, {"Amount", n}, {"Target", dest}, {"Hits", 3}};
    };
    {
        Game guard=fight;
        auto &unit=guard.u[4];
        unit.hp=unit.maximum=40;
        unit.armor=2;
        guard.apply(J::array({effect("Ward",2),effect("Ward",1)}),4);
        unit.damage(6); unit.damage(5); unit.damage(4,true);
        check(unit.hp==35 && unit.armor==2 && unit.ward==3,"Ward stacks separately and Pierce bypasses both defenses");
        guard.apply(J::array({effect("Break Defense",2)}),4);
        check(unit.armor==2 && unit.ward==1,"Break removes Ward first");
        guard.apply(J::array({effect("Break Defense",2)}),4);
        check(unit.armor==1 && !unit.ward,"remaining Break reaches Armor");
        guard.actor=3;
        guard.apply(J::array({effect("Ward",4)}),1);
        guard.hero().grantWard(3,2);
        guard.queue={1,2,3,2};
        guard.nextTurn();
        require(guard.hero().ward==4,"Ward survives recipient turn start");
        guard.nextTurn();
        guard.apply(J::array({effect("Ward",3)}),1);
        guard.u[1].breakDefense(2);
        require(guard.u[1].ward==5,"Break spends oldest Ward first");
        guard.nextTurn();
        check(guard.u[1].ward==3 && !guard.hero().ward,"Caster turn expires only its own Ward grants including self");
        guard.nextTurn();
        check(!guard.u[1].ward && unit.armor==1,"Second caster expires remaining Ward independently");
        check(hasEffect(skill(1)["Second"],"Armor") && hasEffect(skill(6)["Second"],"Ward"),"Armor Mastery retains battle armor");
    }
    {
        Game probe = fight;
        auto &target = probe.u[4];
        target.hp = target.maximum = 100;
        target.armor = 5;
        auto cue = [&](string kind, int n, J technique) {
            probe.combatAudio.clear();
            technique["Effects"] = J::array({effect(kind, n)});
            probe.apply(technique["Effects"], 4, 0, 0, -1, -1, &technique);
            return probe.combatAudio;
        };
        J sword = {{"Name", "Slash"}};
        check(cue("Damage", 4, sword) == VS{"Armor block"} &&
                  cue("Pierce", 3, {{"Name", "Stab"}}) == VS{"Pierce"} &&
                  cue("Break Defense", 5, sword) == VS{"Armor break"} &&
                  cue("Break Defense", 5, sword).empty(),
              "armor sound outcomes");
        check(cue("Multi Hit", 2, sword) == VS{"Slash"} &&
                  cue("Damage", 2, {{"Name", "Bash"}}) == VS{"Bludgeon"} &&
                  cue("Heal", 100, sword) == VS{"Heal"} && cue("Heal", 2, sword).empty(),
              "automatic technique cues");
        sword["Sound"] = "Pierce";
        check(cue("Multi Hit", 1, sword) == VS{"Pierce"}, "one assigned cue per cast");
        sword["Sound"] = "Silent";
        check(cue("Damage", 1, sword).empty(), "silent override");
    }
    fight.apply(J::array({effect("Push", 2)}), 4);
    require(fight.foes.back() == 4, "push");
    fight.apply(J::array({effect("Pull", 2)}), 4);
    fight.apply(J::array({effect("Break Defense", 2), effect("Multi Hit", 2), effect("Sneak Attack", 5)}), 4);
    check(fight.foes.front() == 4 && foe.hp == 23 && foe.armor == 1,
          "push, pull, armor, multi-hit, no same-action sneak");
    fight.apply(J::array({effect("Sneak Attack", 5)}), 4);
    check(foe.hp == 19 && !fight.act({Reroll}), "prior sneak and no free reroll");
    {
        Game hot=fight;
        hot.hero().status[7]=1;hot.roll();
        int count=0;
        for(int i=0;i<hot.dice.size();i++) count+=hot.burning(i);
        hot.apply(J::array({effect("Purge",1)}),hot.actor);
        check(count==1 && !hot.burnCost({0,1,2,3}),"Burn 1 marks one die and Purge removes it");
    }
    {
        Unit afflicted;
        afflicted.status={1,2,3,4,5,6,6,4};
        afflicted.purge(2);
        check(afflicted.status==array<int,8>{0,0,1,2,3,6,4,2},"Purge reduces all afflictions independently and preserves Empower");
    }
    auto &ally = fight.u[2];
    ally.locks[0] = {4, 2};
    ally.status[3] = 2;
    ally.status[2] = 4;
    fight.apply(
        J::array({effect("Purge", 2), effect("Unlock", 0), effect("Give Reroll", 1), effect("Summon", 0)}),
        2, 0, 0, -1, -1, &technique(0));
    ally.damage(2);
    check(ally.locks[0] == VI{0, 2} && !ally.status[3] && ally.status[2] == 2 && ally.extra == 1 &&
              ally.cover == 6,
          "purge, unlock, reroll and summon cover");
    fight.apply(J::array({effect("Swap", 0)}), 0);
    require(fight.party[0] == 0, "swap");
    fight.apply(J::array({effect("Swap Allies", 0)}), 1, 0, 0, -1, 2);
    check(fight.party == VI{0, 1, 2, 3}, "two ally swap");
    for (auto &h : fight.u)
        h.hp = 5;
    fight.apply(J::array({effect("Heal", 2, "Allies"), effect("Pierce", 2, "Enemies")}), 4);
    check(all_of(fight.u.begin(), fight.u.begin() + 4, [](auto &h) { return h.hp == 7; }) &&
              all_of(fight.foes.begin(), fight.foes.end(), [&](int id) { return fight.u[id].hp == 3; }),
          "group targets");
    {
        Game copy=fight;
        copy.u[2].maximum=20;
        copy.u[2].hp=3;
        J heal=J::array({effect("Heal",6)});
        copy.apply(heal,2,0,0,0,-1,&technique(0));
        copy.apply(heal,2,0,0,0,-1,&technique(0));
        require(copy.u[2].hp==15,"full repeated healing");
        copy.nextTurn();
        copy.apply(heal,2,0,0,0,-1,&technique(0));
        check(copy.u[2].hp==20,"healing respects maximum HP");
    }
    auto &tech = technique(0);
    auto old = tech;
    {
        auto saved=game;
        for(string group:{"Self","Allies","Enemies"}){
            game=fight;
            tech["Effects"]=J::array({effect(group=="Enemies"?"Pierce":"Ward",1,group)});
            auto remote=game;
            Lobby peer;peer.id=1;peer.host=peer.self=peer.members[3]=10;
            int packets=0;Packet sent{};
            peer.testSend=[&](const Packet &p){++packets;sent=p;return true;};
            check(peer.action({Slot,0,0,0}) && game.target<0 && game.casts(0)>fight.casts(0)
                && packets==1 && sent.cmd.op==Cast && Lobby::replay(remote,sent)
                && remote.dice==game.dice,"automatic "+group+" cast and replay");
        }
        tech=old;game=move(saved);
        pointers::Peer peer;
        pointers::Sample sample{};
        sample.seq=15;sample.x=300;sample.y=450;sample.placed[0]={0,1,0};
        int n=pointers::header+sizeof(pointers::Placement);
        check(pointers::accept(peer,42,&sample,n) && peer.count==1 && peer.pos.x==300 &&
            !pointers::accept(peer,42,&sample,n),"accept one cursor snapshot and reject duplicates");
        sample.seq=14;
        check(!pointers::accept(peer,42,&sample,n) && !pointers::accept(peer,42,&sample,n-1),
            "reject old and truncated cursor messages");
    }
    for(string kind:{"Give","Reroll and Give","Refund and Reroll"}){
        Game loan=fight;
        bool give=kind!="Refund and Reroll";
        tech["Effects"]=J::array({effect(kind,1,give?"Target":"Self")});
        int lender=loan.actor, recipient=2;
        require(loan.act({Slot,0,0,0}),"slot for loan");
        require(loan.validTarget(lender)!=give && loan.act({Cast,give?recipient:lender}),"loan target");
        if(!give) require(loan.dice[0]>=1 && loan.dice[0]<=6,"refund returns D6");
        else {
            require(!loan.dice[0] && loan.u[recipient].incoming.size()==1,"one die lent");
            loan.roll();
            int reduced=int(loan.dice.size());
            loan.actor=recipient;
            loan.roll();
            require(loan.borrowed(loan.dice.size()-1) && loan.loans[0].lender==lender && (kind!="Give" || loan.dice.back()==3),"borrowed value and source");
            loan.actor=lender;
            loan.roll();
            require(loan.loans.empty() && loan.dice.size()==reduced+1,"loan returns to lender after one turn");
        }
    }
    tech=old;
    check(true,"loan, reroll and give, self refund");
    tech["Rule"] = "Double&Double";
    tech["LockMask"] = 2;
    tech["Effects"].push_back(effect("Increment Refund", 0));
    check(fight.act({Slot, 0, 0, 0}) && !fight.act({Slot, 1, 0, 1}) && fight.act({Undo, 0}),
          "doubles, validation and undo");
    fight.dice[1] = 3;
    check(fight.act({Slot, 0, 0, 0}) && fight.act({Slot, 1, 0, 1}) && fight.act({Cast, 3}) &&
              fight.hero().locks[0] == VI{0, 3} && fight.dice[0] == 4 && !fight.dice[1] &&
              fight.act({Reroll}) && !fight.act({Reroll}),
          "two-slot cast, individual lock, refund and reroll");
    check(fight.bindings.size() == 1 && fight.bindings.front().values == VI{0,3}, "one binding cue on cast for locked slots only");
    check(!fight.act({ReservedUnlock, -1, 0}) && fight.hero().locks.at(0) == VI{0,3}, "manual unlock rejected");
    check(!fight.canUse(0), "default one cast");
    tech["Uses"] = 2;
    fight.dice = {3,3};
    check(fight.canUse(0) && fight.act({Slot,0,0,0}) && fight.act({Slot,1,0,1}) &&
          fight.act({Cast,3}) && !fight.canUse(0) && fight.hero().locks[0] == VI{0,3,0,3}, "two casts stack locks");
    tech["Uses"] = 0;
    check(fight.canUse(0), "unlimited casts");
    gear(8)["Armor"] = 2;
    Unit wearer;
    wearer.bag.push_back({8});
    check(wearer.sum("Armor") == 2 && wearer.sum("Health") == 20 && bonuses(gear(8)).find("Armor") != string::npos,
          "stacked equipment effects");
    gear(8)["Armor"] = 0;
    {
        J shield=defaults.at("Gear").at(7);
        shield["Armor"]=0;
        shield["BattleArmor"]=0;
        shield["desc"]="+2 armor at battle start.";
        shield["Skill"]["Effects"]=J::array({effect("Ward",2,"Self")});
        migrateGearArmor(shield);
        require(desc(shield)=="Self: 2 Ward.","shield description follows edited technique");
        J old={{"BattleArmor",2},{"Armor",1},{"desc","A custom shield."}};
        migrateGearArmor(old);
        migrateGearArmor(old);
        require(old["Armor"]==3 && !old.contains("BattleArmor") && desc(old)=="A custom shield.","legacy Armor migration");
        Game guard=fight;
        guard.u[1].bag={{9}};
        guard.u[1].armor=guard.u[1].sum("Armor");
        require(guard.u[1].armor==1,"Leather Armor grants one Armor");
        guard.u[1].breakDefense(1);
        guard.queue={1,1};
        guard.nextTurn();
        guard.nextTurn();
        check(guard.actor==1 && guard.hero().armor==0,"broken gear Armor stays broken across turns");
    }
    {
        J card=defaults.at("Gear").at(3);
        card["desc"]=" \t\n";
        require(desc(card)=="ALL enemies: 3 Damage.","automatic consumable description");
        card["Use"][0]["Amount"]=7;
        require(desc(card)=="ALL enemies: 7 Damage." && card["desc"]==" \t\n","live description");
        card["desc"]="Custom text.";
        require(desc(card)=="Custom text.","custom card description");
        card=defaults.at("Gear").at(8);
        card["desc"]="";
        require(desc(card)=="+20 Max HP, -1 Die per turn.","automatic bonuses");
        card=defaults.at("Gear").at(11);
        card["desc"]="";
        require(desc(card)=="Any Enemy: Die+2 Damage, Burn 1.","automatic technique description");
        for(auto item:defaults.at("Gear")){
            item["desc"]="";
            require(!desc(item).empty(),"blank catalog description");
        }
        J sample=tech;
        sample["Caption"]="";
        auto expect=[&](string kind,string dest,bool ally,string effect,string target){
            sample["Effects"]=J::array({{{"Kind",kind},{"Target",dest},{"Amount",3}}});
            sample["Friendly"]=ally;
            require(info(sample)==effect && targetLine(sample)==target,"card wording "+effect+" / "+target);
        };
        sample["Melee"]=false;
        expect("Damage","Enemies",false,"3 Damage","ALL enemies");
        expect("Armor","Allies",true,"3 Armor","ALL allies");
        expect("Heal","Target",true,"3 Healing","Any Ally");
        expect("Break Defense","Target",false,"Break 3 Armor","Any Enemy");
        sample["Melee"]=true;
        expect("Damage","Target",false,"3 Damage","Frontline Enemy");
        require(targetLine(sample,true)=="Frontline Ally","enemy perspective");
        expect("Poison","Enemies",false,"Poison 3","All Frontline");
        sample["Melee"]=false;
        sample["LongRange"]=true;
        expect("Pierce","Target",false,"3 Piercing Damage","Backline Enemy");
        expect("Multi Hit","Enemies",false,"3 Damage 2 Times","All Backline");
        expect("Armor","Self",true,"3 Armor","Self");
        sample["Friendly"]=false;
        for(bool paper:{true,false}){
            Ink green=techniqueInk(sample,paper),red=paper?rgb(0xa32029):rgb(0xff8585);
            require(green!=red,"distinct target colors");
            J hit=sample;
            hit["Effects"][0]["Target"]="Target";
            require(techniqueInk(hit,paper)==red && targetLine(hit,true)=="Backline Ally","opposing target colors");
            hit["Effects"][0]["Target"]="Allies";
            require(techniqueInk(hit,paper)==green && targetLine(hit,true)=="ALL enemies","team colors");
        }
        check(true,"self, opposing and team colors on both card backgrounds");
        sample["Caption"]="Custom";
        require(info(sample)=="Custom" && targetLine(sample)=="Self","caption keeps target");
        check(true,"two line card wording and capitalization");
    }
    editFormula(tech, "?+2 dmg, +2 Splash");
    check(tech["Effects"][0]["Dice"] && tech["Effects"][1]["Target"] == "Others" && !tech["Friendly"],
          "inline editable effects and splash");
    tech = old;
    return fight;
}
