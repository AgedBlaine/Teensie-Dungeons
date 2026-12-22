#pragma once
#include "external/msf_gif.h"
void previewAfflictions(){
    // Optional lossless frame stream for a palette-optimized GIF export.
    ofstream frames;
    if(getenv("TD_AFFLICTION_FRAMES")) frames.open("afflictions.rgba",ios::binary);
    MsfGifState gif{};
    msf_gif_begin(&gif,GetScreenWidth(),GetScreenHeight());
    for(int f=0;f<affliction::frames;f++){
        beginUI();
        box({0,0,1440,900},rgb(0x171326),0,0);
        text("Affliction dice",720,78,62,gold,600,true);
        for(int sign:{-1,1}){
            line(720+sign*245,78,720+sign*610,78,rgb(0x635072),3);
            circle(720+sign*245,78,6,gold);
        }
        for(int i=0;i<8;i++){
            float x=225+330*(i%4),y=310+350*(i/4);
            box(center(x,y+17,306,316),rgb(0x0e0b19),0,26);
            box(center(x,y+10,306,316),rgb(0x2d2841),rgb(0x524865),26,3);
            statusDie(i,2,x,y-19,170,f*.04f+i*.47f);
            text(conditions[i],x,y+109,39,cream);
        }
        endUI();
        if(f==0) TakeScreenshot("afflictions.png");
        auto shot=LoadImageFromScreen();
        if(frames.is_open()) frames.write(static_cast<const char*>(shot.data),shot.width*shot.height*4);
        msf_gif_frame(&gif,static_cast<unsigned char*>(shot.data),4,16,shot.width*4);
        UnloadImage(shot);
    }
    auto result=msf_gif_end(&gif);
    require(result.data!=nullptr,"affliction preview encoding");
    ofstream output("afflictions.gif",ios::binary);
    output.write(static_cast<const char*>(static_cast<const void*>(result.data)),result.dataSize);
    msf_gif_free(result);
    output.close();
    require(output.good(),"affliction preview save");
}
#include "class_gear_tests.hpp"
// Silent, offline integration suite. All catalog mutations are in memory only.
void tests() {
    ofstream log("../verify.log");
    auto check = [&](bool ok, string message) {
        require(ok, message);
        log << "PASS " << message << endl;
    };
    check(!IsAudioDeviceReady() && !lobby->steam, "audio and Steam disabled");
    if(fs::exists(savePath)){
        dataSet=readFile(savePath);
        checkCatalog();
        auto original=J::parse(ifstream(savePath));
        for(int i=0;i<20;++i){
            auto old=original["Classes"][i];
            require(cls(i)["Innates"]==old["Innates"],"class innate choices changed");
            if(!original.contains("ClassEquipment")){
                auto choices=old["Gear"];
                for(auto &v:choices) if(v>=27) v=v.get<int>()+21;
                choices.push_back(27+i);
                require(cls(i)["Gear"]==choices,"Studio equipment import");
            }
        }
        check(dataSet["ClassEquipment"]==1,"Studio class choices preserved");
        check(dataSet["Monsters"].size()>=28 && dataSet["Summons"].size()>=9,"existing Studio catalog imports with bestiary");
        dataSet=defaults;
    }
    {
        int healers=0;
        auto countHeals=[&](const J &t){
            for(auto &e:t.at("Effects")) if(e.at("Kind")=="Heal"){
                require(!e.value("Dice",false) && e.at("Amount")<=2,"no scaling healing");
                healers++;
            }
        };
        for(auto &s:dataSet["Skills"]){countHeals(s["First"]);countHeals(s["Second"]);}
        for(auto &g:dataSet["Gear"]) if(!g["Skill"].is_null()) countHeals(g["Skill"]);
        check(healers==4,"four limited healing techniques across skills and gear");
    }
    using namespace fx;
    for(auto &id:inventorySounds) check(live.pools.at(id).front().pool.size()>=(id==campfire?3:5),id+" variations");
    for (const auto &id : combatPools) {
        const auto &pool = live.pools.at(id).front().pool;
        check(pool.size() == 8 && set<string>(pool.begin(), pool.end()).size() == 8, id + " variations");
    }
    check(live.pools.at(lockDie).front().pool.size() == 8, "chain clink variations");
    for (auto &id : transitionSounds)
        check(live.pools.at(id).front().pool.size()>=3, id+" sample variations");
    check(clips.size() >= 19 && live.pools.at("Hero dice").front().pool.size() == 10,
          "wood roll samples loaded");
    for (const auto &[event, prefix] : tactile) {
        const auto &pool = live.pools.at(event).front().pool;
        check(pool.size() >= 8 && all_of(pool.begin(), pool.end(),
                                         [&](const string &name) {
                                             return name.starts_with(prefix) && clips.at(name).size() > 2000;
                                         }),
              event + " tactile pool");
    }
    for (auto &[event, layers] : live.pools) {
        auto &pool = layers.front().pool;
        string prior;
        for (int i = 0; i < 30; i++) {
            string old = prior;
            auto name = chooseSample(pool, prior);
            require(old != name && live.edits.at(name).jitter == 5, "sound pool repeat");
        }
    }
    check(J(live).get<Library>() == live, "sound settings round trip and event pools");
    for (auto &[name, raw] : clips) {
        Edit edit;
        edit.start = .1f;
        edit.end = .8f;
        edit.speed = 1.5f;
        edit.pitch = 3;
        edit.high = 90;
        edit.low = 7200;
        edit.volume = -4;
        edit.points = {{0, 0}, {.1f, 1}, {.9f, 1}, {1, 0}};
        auto pcm = process(raw, edit);
        require(abs(int(pcm.size()) - int(raw.size() * .7 / 1.5)) < 3, "trim or speed");
        edit.intensity = .6f;
        edit.wet = .4f;
        auto wet = process(raw, edit);
        require(wet.size() > pcm.size() &&
                    all_of(wet.begin(), wet.end(), [](float v) { return isfinite(v) && abs(v) <= 1; }) &&
                    any_of(wet.begin(), wet.end(), [](float v) { return abs(v) > .001f; }),
                "sound effects");
    }
    check(true, "silent trim, fade, speed, pitch, volume, filters and reverb render");
    {
        PCM tone(rate);
        for (int i = 0; i < rate; i++)
            tone[i] = .3f * sinf(2 * PI * i * 440 / rate);
        Edit edit;
        edit.pitch = 12;
        edit.speed = 2;
        auto shifted = process(tone, edit);
        int cycles = 0;
        for (int i = 1; i < shifted.size(); i++)
            cycles += shifted[i - 1] <= 0 && shifted[i] > 0;
        check(shifted.size() == rate / 2 && abs(cycles - 440) < 6,
              "octave shift at independent double speed");
        auto packaged = J::parse(ifstream("data/sounds.json")).get<Library>();
        for (auto &id : events)
            require(packaged.pools.count(id), "Missing event " + id);
        for (auto &[id, layers] : packaged.pools)
            for (auto &layer : layers)
                for (auto &name : layer.pool)
                    require(clips.count(name) && packaged.edits.count(name), "packaged sample missing");
        applySettings("data/sounds.json");
        check(true, "packaged event layers loaded");
        auto fixture = live;
        VS pair = {"Tap 1", "Tap 2"};
        for (auto &name : pair) {
            auto &e = fixture.edits.at(name);
            e = Edit{};
            e.jitter = 0;
            auto &raw = clips.at(name);
            auto dry = process(raw, e);
            e.vibrato = 65;
            auto vibrato = process(raw, e);
            e.tremolo = 70;
            auto tremolo = process(raw, e);
            e.eqDb[4] = -9;
            require(dry != vibrato && vibrato != tremolo && tremolo != process(raw, e), "modulation and EQ");
            e.intensity = .3f;
        }
        fixture.pools["Click"] = {Layer{pair}, Layer{pair, -6, 12, 500}};
        check(J(fixture).get<Library>() == fixture, "layer and effect persistence");
        VS prior;
        auto mix = mixEvent(fixture, "Click", prior);
        auto first = process(clips.at(prior[0]), fixture.edits.at(prior[0]));
        auto second = process(clips.at(prior[1]), fixture.edits.at(prior[1]));
        require(mix.size() == rate / 2 + (second.size() + 1) / 2, "layer delay and pitch");
        for (size_t i = 0; i < mix.size(); ++i) {
            float expected = i < first.size() ? first[i] : 0;
            if (i >= rate / 2)
                expected += .50118723f * second[2 * (i - rate / 2)];
            require(abs(mix[i] - clamp(expected, -1.f, 1.f)) < .00001f, "layer mix");
        }
        auto old = prior;
        mixEvent(fixture, "Click", prior);
        check(old[0] != prior[0] && old[1] != prior[1],
              "independent pools, delay, volume, pitch, vibrato, tremolo, EQ and reverb");
    }
    for (auto id : {trayContact, diceContact}) {
        auto &pool = live.pools.at(id).front().pool;
        check(set<string>(pool.begin(), pool.end()).size() == 12, string(id) + " impact variations");
        auto saved = live;
        string stem = pool.front();
        live.pools[id] = {Layer{{stem}}};
        live.edits.at(stem).jitter = 0;
        contacts.clear();
        contact(0, id, .5f);
        require(contacts.empty(), "settling noise");
        contact(.125f, id, 2);
        auto quiet = renderRoll();
        contacts[0].impulse = 15;
        auto loud = renderRoll();
        float softPeak = 0, hardPeak = 0;
        for (int i = 0; i < loud.size(); ++i) {
            if (i < rate / 8)
                require(loud[i] == 0, "premature impact");
            softPeak = max(softPeak, abs(quiet.at(i)));
            hardPeak = max(hardPeak, abs(loud[i]));
        }
        check(softPeak > 0 && hardPeak > 4 * softPeak && hardPeak < 1, string(id) + " timed dynamic gain");
        live = move(saved);
        last.clear();
        contacts.clear();
    }
    {
        Toss path(123, true);
        floorHits(path, .085f, pathTumble);
        for (auto &c : contacts) {
            int frame = lround((c.time - .085f) * 144 / pathTumble);
            require(c.impulse == path.floorImpulse.at(frame) && path.lift.at(frame) < .08f, "bounce timing");
        }
        check(!contacts.empty(), "D20 sounds on simulated landings");
        auto saved = game;
        game.dice = {1, 2, 3, 4};
        game.seeds = {1, 2, 3, 4};
        motion = rigid::simulate(game.seeds,false,{0,1,2,3});
        for (int n : {4, 1}) {
            contacts.clear();
            game.dice.resize(n);
            if(n==1) motion=rigid::simulate(game.seeds,false,{0});
            rollingTray::begin();
            int pairs = 0, tray = 0;
            for (auto &c : contacts) {
                require(c.time >= rollingTray::openTime && c.time <= rollingTray::openTime + rollingTray::tumble + .001f,
                        "contact outside tumble");
                pairs += c.event == diceContact;
                tray += c.event == trayContact;
            }
            check(tray && (n == 1 ? pairs == 0 : pairs > 0), str(n) + " dice collision routing");
        }
        motion.clear();
        contacts.clear();
        rollingTray::tracks.clear();
        game = move(saved);
    }
    for (bool path : {false,true}) {
        auto &shape = path ? ico : cube;
        auto batch = rigid::simulate({10,11,12,13,14,15},path,{0,1,2,3,4,5});
        bool hit = false;
        for (auto &die : batch) {
            for (int i=0;i<=144;++i) {
                auto c=die.centers[i];
                require(isfinite(c.x+c.y+c.z) && c.z>.45f, "invalid rigid body position");
                hit |= die.pairImpulse[i]>1;
            }
            require(shape.top(die.frames.back())==die.face, "batch result mismatch");
        }
        check(hit, path ? "3D D20 collisions and final faces" : "3D D6 collisions and final faces");
        rigid::Body a{}, b{};
        a.q=b.q=QuaternionIdentity();
        a.rotate(shape); b.rotate(shape);
        a.p.z=2;
        require(!rigid::collide(shape,a,b), "false impact between vertically separated dice");
        a.p.z=.9f; a.v.z=-3;
        check(rigid::collide(shape,a,b)>0 && b.v.z<0, "vertical contact transfers momentum");
    }
    int builds = 0;
    for (int i = 0; i < dataSet["Classes"].size(); i++) {
        VI skills = cls(i)["Innates"], items = cls(i)["Gear"];
        for (int a : skills)
            for (int b : skills)
                if (b > a)
                    for (int c : items)
                        for (int d : items)
                            if (d > c) {
                                Unit h;
                                h.kit = {i, {a, b}, {c, d}};
                                if(!h.kit.space()){
                                    require(!h.kit.ok() && gear(c)["w"]==2 && gear(d)["w"]==2,"reject oversized kit");
                                    continue;
                                }
                                require(h.kit.ok(), "invalid choices");
                                for (int item : h.kit.items) {
                                    auto p = h.fit(item);
                                    require(p.has_value(), "kit does not fit");
                                    h.bag.push_back(*p);
                                }
                                require(h.kit.stat("Dice") >= 1, "missing starting dice");
                                builds++;
                            }
    }
    check(builds > 0, str(builds) + " two-innate and two-gear builds across " +
                          str(dataSet["Classes"].size()) + " classes");
    for (bool path : {false, true}) {
        set<int> seen;
        auto &shape = path ? ico : cube;
        for (int i = 0; i < 300; i++) {
            Toss a(i, path);
            require(shape.top(a.frames.back()) == a.face && a.face == Toss(i, path).face, "bad roll");
            seen.insert(a.face);
        }
        check(seen.size() == (path ? 20 : 6), "D" + str(seen.size()) + " physics, replay, top faces");
    }
    Game g;
    g.begin(42);
    check(g.u[3].funds() == 0 && g.paths.size() == 3 &&
              all_of(g.party.begin(), g.party.end(), [&](int i) { return g.u[i].item(1) < 0; }),
          "gold, paths, starting gear");
    auto &hero = g.u[3];
    hero.hp = 1;
    hero.locks[1] = {4};
    for (int roll : {19, 14, 17, 20}) {
        g.paths = {roll};
        require(g.act({PickPath, 0}) && g.act({Next}), "path transition");
        if (roll == 19)
            check(hero.hp == 1 + (hero.maximum * 30 + 99) / 100 && hero.locks.empty(),
                  "camp heals and releases all locked dice");
    }
    check(g.leg == 4 && g.u[5].kind == 3, "boss on fifth leg");
    for (auto &h : g.u)
        h.hp = h.maximum = 999;
    auto initialOrder = turnOrder(g);
    check(initialOrder.size()==7 && initialOrder.front()==g.actor, "carousel starts with current actor");
    int fallen = initialOrder[1];
    g.u[fallen].hp = 0;
    check(!has(turnOrder(g),fallen) && turnOrder(g).size()==6, "carousel omits defeated combatants");
    g.u[fallen].hp = 999;
    int last = 7;
    bool wasEnemy = false;
    set<int> order;
    for (int limit = 0; g.round == 1 && limit < 45; limit++) {
        if (order.insert(g.actor).second) {
            require(initialOrder.at(order.size()-1)==g.actor, "carousel agrees with turn resolution");
            int n = g.hero().init;
            require(n <= last && !(last == n && wasEnemy && g.actor < 4), "initiative order");
            last = n;
            wasEnemy = g.actor >= 4;
        }
        if(g.awaitingRoll) {
            check(g.dice.empty() && !g.act({EnemyTick}) && !g.act({End}),"input blocked before turn arrow lands");
            require(g.act({RollTurn}),"open turn");
        }
        require(g.act({g.actor >= 4 ? EnemyTick : End}), "turn advance");
    }
    check(turnOrder(g).size()==7 && turnOrder(g).front()==g.actor, "carousel refreshes on initiative reroll");
    check(order.size() == 7 && g.round == 2, "initiative, player ties, enemy priority, round advance");
    for (int id : g.foes)
        g.u[id].hp = 0;
    hero.status[5] = 4;
    check(g.result() && !hero.status[5] && g.act({Next}) && g.floor == 2 && g.leg == 0,
          "Empower reset and floor descent");
    Game trade;
    auto &pig = trade.u[3];
    pig.kit.choose(19);
    pig.kit.items = {25, 26};
    trade.begin(14);
    check(pig.size() == 4 && pig.bag[0].x == -1 && pig.bag[0].y == -1 && pig.fits({10, 3, 3}) &&
              has(cls(9)["Gear"], 25),
          "worn pack unlocks 16 cells");
    trade.shop();
    check(set<int>(trade.stock.begin(), trade.stock.end()).size() == 6 &&
              count_if(trade.stock.begin(), trade.stock.end(),
                       [](int id) { return !gear(id)["Use"].empty(); }) == 2,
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
        require(a.money(17),"add coins");
        check(a.bag.size()==2 && a.bag[0].stored==10 && a.bag[1].stored==7 &&
              stash.act({Give,coinBase,0,1,0,0,0,3}) && b.funds()==3 && a.funds()==14,
              "gold splits across packs");
        check(!stash.act({Give,coinBase,0,1,0,0,0,9}) && a.funds()==14 && b.funds()==3,
              "invalid split rolls back");
        check(stash.act({Give,coinBase,0,1,0,0,0,7}) && b.funds()==10 &&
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
        check(!stash.act({Give,6,1,0,1,0,0}),"no combat handoffs");
    }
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
        for(int k=4;k<28;++k){
            auto enemy=fight;enemy.phase=Enemy;enemy.actor=4;enemy.hero().kind=k;
            enemy.dice=VI(monster(k).value("Dice",1),6);
            for(int q=0;q<10 && enemy.turn==fight.turn && enemy.phase==Enemy;q++) enemy.enemyTurn();
            require(enemy.turn!=fight.turn || enemy.phase!=Enemy,"enemy turn must finish");
        }
        check(true,"24 creature turns");
        for(int f=1;f<=3;++f){
            auto group=fight;group.floor=f;group.battle(false);
            for(int id:group.foes) require(monster(group.u[id].kind)["Floor"]==f,"off-floor creature");
        }
        check(true,"floor specific encounters");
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
        unit.ward=4;
        guard.queue={2,4};
        guard.nextTurn();
        require(unit.ward==4,"Ward lasts through other turns");
        guard.nextTurn();
        check(!unit.ward && unit.armor==1,"Ward expires only at recipient turn start");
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
    auto &ally = fight.u[2];
    ally.locks[0] = {4, 2};
    ally.status[3] = 2;
    ally.status[2] = 4;
    fight.apply(
        J::array({effect("Purge", 2), effect("Unlock", 0), effect("Give Reroll", 1), effect("Summon", 0)}),
        2, 0, 0, -1, -1, &technique(0));
    ally.damage(2);
    check(ally.locks[0] == VI{0, 2} && !ally.status[3] && ally.status[2] == 4 && ally.extra == 1 &&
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
              all_of(fight.u.begin() + 4, fight.u.end(), [](auto &h) { return h.hp == 3; }),
          "group targets");
    {
        Game copy=fight;
        copy.u[2].maximum=20;
        copy.u[2].hp=3;
        J heal=J::array({effect("Heal",6)});
        copy.apply(heal,2,0,0,0,-1,&technique(0));
        copy.apply(heal,2,0,0,0,-1,&technique(0));
        require(copy.u[2].hp==5,"healing limit");
        copy.nextTurn();
        copy.apply(heal,2,0,0,0,-1,&technique(0));
        check(copy.u[2].hp==7,"healing budget resets between turns");
    }
    auto &tech = technique(0);
    auto old = tech;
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
    auto before = catalogVersion();
    technique(0)["Sound"] = "Bludgeon";
    persist();
    check(before == catalogVersion() && saved["Skills"][0]["First"]["Sound"] == "Bludgeon",
          "sound assignment saves without changing multiplayer rules");
    gear(7)["Price"] = 19;
    persist();
    require(catalogVersion() != before, "version unchanged");
    dataSet = defaults;
    persist();
    check(before == catalogVersion(), "Studio price edit and catalog compatibility");
    // Run the co-op simulation against the actual shipped multiplayer rules.
    dataSet=releaseCatalog;
    checkCatalog();
    before=catalogVersion();
    // Relay the same packets as Steam between two independent lobby objects and game states.
    Lobby host, client;
    host.host = host.self = client.host = 13;
    client.self = 27;
    host.id = client.id = 100;
    host.members[3] = 13;
    host.version = client.version = before;
    Packet up{}, down{};
    host.testSend = [&](const Packet &p) {
        down = p;
        return true;
    };
    client.testSend = [&](const Packet &p) {
        up = p;
        return true;
    };
    game = Game{};
    client.send(Packet{.type = Hello});
    host.receive(up, 27);
    client.receive(down, 13);
    check(client.seat() == 2 && !host.controls(3, 27) && host.controls(1, 13) &&
              !host.authorized({PickPath, 1}, 27) && !host.authorized({Sell, 7, 3}, 27),
          "seat and host authorization");
    check(host.authorized({Give,0,2,3},27) && !host.authorized({Give,0,3,2},27) &&
          !host.authorized({Give,0,4,3},27) && host.authorized({Give,0,4,2},27),"transfer ownership");
    game.phase=Camp;
    check(!host.authorized({Next},13) && host.authorized({RestVote,-1,2},27) &&
          !host.authorized({RestVote,-1,3},27),"rest vote ownership");
    game.act({RestVote,-1,2});
    require(!host.allRested(),"host has not voted");
    game.act({RestVote,-1,3});
    check(host.allRested() && host.authorized({Next},13),"rest needs all connected players");
    game.phase=Draft;
    client.submit(true);
    host.receive(up, 27);
    host.start();
    auto server = game;
    game = Game{};
    client.receive(down, 13);
    check(view == Play && game.paths == server.paths && game.rng == server.rng,
          "handshake, ready and seeded launch");
    client.action({Vote, 0, 2});
    swap(game, server);
    host.receive(up, 27);
    host.receive(up, 27);
    swap(game, server);
    client.receive(down, 13);
    check(host.revision == 1 && client.revision == 1 && game.votes[2] == 0 && server.votes == game.votes,
          "host validation, stale packet rejection and replication");
    for (int pass = 0; pass < 80; pass++) {
        Cmd cmd{server.awaitingRoll ? RollTurn : server.phase == Path     ? PickPath
                : server.phase == Battle ? End
                : server.phase == Enemy  ? EnemyTick
                                         : Next,
                0};
        if (server.phase == Lost) break;
        if(server.phase==Camp) {
            server.resting[2]=server.resting[3]=game.resting[2]=game.resting[3]=true;
        }
        if (!server.awaitingRoll && server.phase == Battle && server.actor == 2) {
            require(client.action(cmd), "guest action");
            swap(game, server);
            host.receive(up, 27);
            swap(game, server);
        } else {
            swap(game, server);
            require(host.action(cmd), "host action");
            swap(game, server);
        }
        client.receive(down, 13);
        require(game.phase == server.phase && game.rng == server.rng && game.dice == server.dice &&
                    game.actor == server.actor && game.u[3].funds() == server.u[3].funds(),
                "replication mismatch");
    }
    check(client.revision == host.revision && client.revision > 5,
          "independent co-op replay through " + str(client.revision) + " commits");
    host.id = client.id = 0;
    dataSet=defaults;
    auto shot = [](const char *name) {
        frame();
        TakeScreenshot(name);
    };
    {
        set<int> art;
        beginUI();
        box({0,0,1440,900},rgb(0x161324),0,0);
        for(int i=0;i<84;++i){
            bool innate=i<36;
            auto &row=innate?skill(i):gear(i-36);
            int id=row[innate?"Art":"art"];
            require(id>=0 && id<=92 && art.insert(id).second,"duplicate or missing icon");
            float x=60+120*(i%12),y=64+128*(i/12);
            box(center(x,y,115,122),innate?rgb(0x29273e):rgb(0x392a36),0,10);
            icon(id,x,y-13,83);
            text(txt(row,innate?"Name":"name"),x,y+41,16,cream,112);
        }
        endUI();
        TakeScreenshot("catalog-icons.png");
        check(art.size()==84 && formIcon(skill(19)["Second"])==59 &&
              formIcon(skill(33)["First"])==69 && formIcon(skill(33)["Second"])==60,
              "distinct innate, gear and transformation icons");
    }
    until = 0;
    view = Home;
    shot("title.png");
    beginUI();
    mouse = {306, 416};
    press = true;
    menu();
    endUI();
    require(view == Choose, "solo menu click");
    Kit armored;
    armored.choose(0);
    armored.items = {8, 7};
    for (string key : {"Health", "Dice", "BattleArmor"})
        require(partyCardStat(armored, key) == cls(0).value(key, 0), "gear leaked into hero picker");
    shot("roster.png");
    guide=quitCheck=true;
    beginUI();help();endUI();
    TakeScreenshot("confirm.png");
    guide=quitCheck=false;
    beginUI();
    mouse = {1095, 818};
    press = true;
    choose();
    endUI();
    require(view == Build, "build button");
    for (string key : {"Health", "Dice", "BattleArmor"})
        require(partyCardStat(armored, key) == armored.stat(key), "missing build bonus");
    check(true, "base class stats in picker and equipped stats in build");
    shot("kit.png");
    {
        auto hero=game.u[editing].kit;
        game.u[editing].kit.choose(15);
        shot("class-build.png");
        game.u[editing].kit=hero;
    }
    {
        auto &sample = skill(cls(game.u[editing].kit.animal)["Innates"][0]);
        auto saved = sample;
        sample["First"]["Uses"] = 2;
        sample["Second"]["Uses"] = 0;
        shot("use-markers.png");
        sample = saved;
    }
    beginUI();
    mouse = {800, 480};
    auto original = game.u[editing].kit;
    auto preview = previewKit(original);
    choose();
    endUI();
    TakeScreenshot("hover.png");
    check(preview.items == VI{7, 8} && preview.stat("Health") == original.stat("Health") + 20 &&
              preview.stat("Dice") == original.stat("Dice") - 1 &&
              game.u[editing].kit.items == original.items,
          "heavy armor hover previews replacement without changing selection");
    mouse = {1150, 320};
    check(previewKit(original).stat("BattleArmor") == 0, "hover selected shield previews removal");
    studio = true;
    shot("studio.png");
    beginUI();
    box({0,0,1440,900},rgb(0x211d31));
    for(int id=0;id<27;id++){
        Piece p{id};
        float x=80+160*(id%9),y=131+290*(id/9);
        R tile=center(x,y,69*p.w(),69*p.h());
        box(tile,rgb(0x514559),rgb(0x957463),10);
        inventoryArt(p,tile,0);
        text(txt(gear(id),"name"),x,y+125,17,cream,148);
    }
    endUI();
    TakeScreenshot("equipment-scale.png");
    beginUI();
    box({0,0,1440,900},rgb(0x181527),0,0);
    text("Class equipment",720,43,45,gold,690,true);
    for(int j=0;j<20;++j){
        auto &g=gear(j+27);
        float x=161+(j%5)*280,y=177+(j/5)*203;
        box(center(x,y+5,268,190),rgb(0x100c1c),0,18);
        box(center(x,y,268,190),rgb(0x302942),rgb(0x615274),18,2);
        footprint(g,x+121,y-82,11);
        icon(g["art"],x,y-36,102);
        text(txt(g,"name"),x,y+35,23,gold,248);
        text(txt(cls(j)),x,y+64,19,cream,246);
    }
    endUI();
    TakeScreenshot("class-equipment.png");
    beginUI();
    box({0,0,1440,900},rgb(0x211d31));
    for(int j=0;j<21;++j){
        Piece p{27+j};
        float x=105+205*(j%7), y=134+294*(j/7);
        R tile=center(x,y,70*p.w(),70*p.h());
        box(tile,rgb(0x514559),rgb(0x957463),10);
        inventoryArt(p,tile,0);
        text(txt(gear(p.id),"name"),x,y+127,19,cream,195);
    }
    endUI();
    TakeScreenshot("class-equipment-scale.png");
    {
        auto &t = skill(cls(game.u[editing].kit.animal)["Innates"][0])["First"];
        auto originalTech = t;
        t["Uses"] = 1;
        for (int expected : {2, 0, 1}) {
            beginUI();
            mouse = {329, 347};
            press = true;
            choose();
            studioUI();
            endUI();
            require(mode == None && !press && t.value("Uses", -1) == expected, "Studio use marker click");
        }
        auto slotClick = [&](float x, float y) {
            beginUI();
            mouse = {x, y};
            press = true;
            choose();
            studioUI();
            endUI();
        };
        slotClick(82, 372);
        require(mode == DieMenu && editingObject == &t, "open inline slot menu");
        TakeScreenshot("slot-menu.png");
        slotClick(124, 565);
        require(txt(t, "Rule") == "Any&Any", "add second slot");
        slotClick(82, 387);
        slotClick(150, 461);
        require(txt(t, "Rule") == "Any&Even", "second slot parity");
        slotClick(82, 387);
        slotClick(140, 614);
        require(t.value("LockMask", 0) == 2, "lock second slot");
        slotClick(82, 358);
        slotClick(140, 540);
        check(mode == None && txt(t, "Rule") == "Even" && t.value("LockMask", 0) == 1,
              "inline dropdown keeps the remaining die and lock");
        auto &strike=skill(cls(game.u[editing].kit.animal)["Innates"][0])["Second"];
        auto oldStrike=strike;
        slotClick(128,425);
        check(strike.value("Melee",false) && mode==None,"direct Studio melee checkbox");
        strike=oldStrike;
        t = originalTech;
        saved = dataSet;
        check(true, "Studio badge cycles once, twice and unlimited without opening a menu");
    }
    mode = Editor;
    editingObject = &gear(6)["Skill"];
    draftObject = *editingObject;
    draftObject["Sound"] = "Slash";
    frame();
    shot("combat-sound.png");
    cancel();
    for (auto s : sections) {
        mode = Catalog;
        section = s;
        record = 0;
        editingObject = nullptr;
        frame();
        if(s=="Classes") shot("catalog.png");
        if(s=="Skills") shot("skill-editor.png");
        cancel();
    }
    studio = false;
    beginUI();
    mouse = {1200, 818};
    press = true;
    choose();
    endUI();
    require(view == Play, "enter dungeon button");
    game = Game{};
    game.begin(56);
    frame();
    check(journey::step == journey::Entry, "entry starts before path dice");
    now += 1.65f;
    shot("entry-fade.png");
    check(journey::doorPlayed && journey::musicPlayed, "entrance audio timing");
    now = float(journey::started)+4.52f;
    shot("march.png");
    now = float(journey::started)+5.01f;
    frame();
    check(journey::step == journey::Idle && rollAge() < .1f, "first roll after march");
    now += 2;
    shot("paths.png");
    auto piece=game.u[3].bag.at(0);
    check(!bagOpen && !game.act({Move,piece.id,3,-1,piece.x,piece.y,piece.r}),"inventory unavailable during path rolls");
    game.shop();
    frame();
    check(journey::step == journey::Departure, "departure before encounter");
    now += 2.1f;
    game.u[3].money(35);
    shot("bogrin.png");
    {
        auto before=game;
        game.phase=Camp;
        shot("camp.png");
        auto handClick=[&](P where,bool down,bool up,float elapsed=0.f){
            beginUI();
            now+=elapsed;
            mouse=where;press=down;release=up;
            supplies::draw();
            endUI();
        };
        P pilePos{};
        for(auto p:game.u[3].bag) if(coin(p.id)){
            auto tile=supplies::tile(3,p);
            pilePos={tile.cx(),tile.cy()};break;
        }
        for(int n=1;n<=3;++n) {
            handClick(pilePos,true,false);
            handClick(pilePos,false,true);
            require(supplies::amount==n,"count coins with clicks");
        }
        handClick(pilePos,true,false);
        handClick(pilePos,false,true,.35f);
        check(supplies::amount==10 && supplies::carrying,"hold picks full gold pile");
        supplies::clearHand();
        game.battle(true);
        for(int i:game.foes) game.u[i].hp=0;
        game.result();
        frame();
        now+=2;
        shot("rewards.png");
        check(game.chest.funds()==dungeon()["VictoryGold"] && game.chest.bag.size()>2,"chest payout");
        game=before;
    }
    game.route();
    frame();
    check(journey::step == journey::Approach, "later paths begin with a march and skip the intro");
    now += 2.1f;
    frame();
    check(journey::step == journey::Idle && rollAge()<.1f, "later path roll waits for arrival");
    game.phase = Mystery;
    frame();
    now += 2.1f;
    frame();
    game.battle(true);
    if(game.actor!=3) replace(game.queue.begin(),game.queue.end(),3,game.actor);
    game.actor = 3;
    game.phase = Battle;
    frame();
    check(game.awaitingRoll && !localTurn() && game.dice.empty(),"initiative precedes hero input");
    now=opening::started+.48f;
    shot("initiative.png");
    check(opening::entrance(0)==1 && opening::entrance(1)>0 && opening::entrance(2)==0 &&
          opening::entry(5)-opening::entry(4)<opening::entry(1)-opening::entry(0),"accelerating portrait reveal");
    now=opening::started+opening::reveal+.05f;
    shot("turn-center.png");
    now=opening::started+opening::reveal+opening::hold+opening::travel*.5f;
    shot("turn-arrow.png");
    check(game.awaitingRoll && !rollingTray::active() && opening::progress()>0 && opening::progress()<1,"arrow travels before tray");
    now=opening::started+opening::reveal+1.25f;
    frame();frame();
    check(!game.awaitingRoll && localTurn(),"hero roll follows landing");
    auto rolled = game.dice;
    now = rolledAt + .49f;
    shot("tray-roll.png");
    check(rollingTray::active() && rollingTray::expansion(now - rolledAt) == 1,
          "tray doubles both dimensions");
    now = rolledAt + 1.11f;
    shot("tray-result.png");
    now = rolledAt + 1.34f;
    shot("tray-return.png");
    now = rolledAt + rollingTray::duration + .01f;
    check(!rollingTray::active() && rolled == game.dice, "tray returns with unchanged dice");
    for (int j = 0; j < 7; j++)
        frame();
    shot("battle.png");
    {
        auto clean=game;
        auto &bear=game.hero();
        bear.kit.choose(1);
        bear.bag.clear();
        bear.bag.push_back(*bear.fit(28));
        bear.bag.push_back(*bear.fit(12));
        bear.refresh();bear.hp=bear.maximum;
        bear.damage(bear.maximum/2+1,true);
        game.roll();
        frame();now=rolledAt+rollingTray::duration+.01f;
        for(int j=0;j<16;j++) frame();
        shot("rage-belt.png");
        game=clean;frame();now=rolledAt+rollingTray::duration+.1f;
    }
    {
        auto clean=game;
        for(int j=0;j<4;j++){
            game.u[j].status[j*2]=2;
            game.u[j].status[j*2+1]=2;
        }
        game.hero().status[7]=6;
        game.roll();
        frame();now=rolledAt+rollingTray::duration+.01f;
        for(int j=0;j<10;j++) frame();
        shot("burn-dice.png");
        require(game.act({Slot,0,0,0}),"burn preview setup");
        for(int j=0;j<18;j++) frame();
        shot("burn-warning.png");
        check(burnPreview==2,"burn warning before target confirmation");
        int health=game.hero().hp;
        require(game.act({Cast,2}) && game.hero().hp==health-2,"actual HP matches Burn warning");
        shot("burn-hit.png");
        check(game.burnPaid==2 && game.burnActor==game.actor,"burn feedback on caster");
        game=clean;frame();now=rolledAt+rollingTray::duration+.1f;
        for(int j=0;j<10;j++) frame();
    }
    {
        auto savedUnits=game.u;
        game.u[3].ward=3;
        game.u[1].ward=1;
        game.u[4].ward=2;
        game.u[4].armor=4;
        shot("ward.png");
        game.u=savedUnits;
    }
    {
        for(auto &k:effects) require(!keywordHelp(k).empty(),k+" tooltip missing");
        check(keywordHelp("Bleed",4).find("4+")!=string::npos,"effect glossary and exact recovery");
        auto saved=game;
        int who=game.actor;
        auto &unit=game.hero();
        unit.status[1]=2;
        game.actor=(who+1)%4;
        J buff=J::array({{{"Kind","Empower"},{"Target","Target"},{"Amount",2}}});
        game.apply(buff,who);
        unit.incoming.push_back({4,game.actor,4,-1});
        game.actor=who;
        game.roll();
        check(game.giftedRoll && game.empoweredCount==2 && count(game.frozen.begin(),game.frozen.end(),1)==1,"gifted Empower and Chilly");
        rolledAt=now-3;
        for(int j=0;j<15;++j) frame();
        shot("dice-effects.png");
        now+=2;
        for(int j=0;j<12;j++)frame();
        shot("borrowed.png");
        check(classHue(8,5)==DieHue::Red && classHue(8,6)==DieHue::Gold && classHue(8,7)==DieHue::Green,"form palettes");
        beginUI();
        box({0,0,1440,900},ink);
        stage();
        desk();
        mouse={720,446};
        keywordTip({"Chilly"},2);
        endUI();
        TakeScreenshot("status-help.png");
        game.apply(buff,who);
        game.roll();
        check(!game.giftedRoll && game.empoweredCount==2,"self Empower has no hearts");
        game=saved;
        rolledAt=now-3;
    }
    {
        auto before=game;
        game.apply(skill(19)["Second"]["Effects"],game.actor);
        game.roll();
        frame();
        now=rolledAt+rollingTray::duration+.1f;
        check(game.dice.size()==1,"transformed turn uses creature dice");
        shot("bear-form.png");
        game=before;frame();now=rolledAt+rollingTray::duration+.1f;frame();
    }
    {
        auto cards = game.cards(game.actor);
        int a = cards.at(0), b = cards.at(1);
        auto savedA = technique(a), savedB = technique(b), savedC = technique(a + 1);
        auto prior = game.used;
        technique(a)["Uses"] = technique(b)["Uses"] = 2;
        technique(a + 1)["Uses"] = 0;
        game.used.push_back(b);
        shot("combat-uses.png");
        auto previousLocks = game.hero().locks;
        technique(b)["Rule"] = "Any&Any";
        game.used.push_back(b);
        game.bindDice(b, {4, 6});
        sync();
        float start = now;
        now = start + .12f;
        shot("chain-draw.png");
        now = start + .27f;
        shot("chain-snap.png");
        check(game.bindings.empty() && chains.at(b).start == start, "binding animation triggered once");
        game.hero().locks = previousLocks;
        chains.clear();
        game.used = prior;
        technique(a) = savedA;
        technique(b) = savedB;
        technique(a + 1) = savedC;
    }
    // Exercise the game's actual pointer handling, including the spring-driven die and target hitbox.
    auto pointer = [](P where, bool down, bool up) {
        beginUI();
        mouse = where;
        press = down;
        release = up;
        stage();
        desk();
        endUI();
        if (queued) {
            require(lobby->action(*queued), "pointer command");
            queued.reset();
        }
    };
    pointer(bodies[0].pos, true, false);
    require(drag == 0, "tray pickup");
    pointer({496, 716}, false, true);
    require(game.target == 0, "drop on Rally");
    pointer({608, 280}, true, false);
    check(game.target < 0 && game.rerolls == 1 && game.dice[0] == 0,
          "pointer pickup, slot, friendly cast and reroll grant");
    auto hoverFrame = [&](float x, float y, bool click = false) {
        beginUI();
        mouse = {x,y};
        dt = .04f;
        press = click;
        stage();
        desk();
        if (boardFlip == 0) miniPack();
        if (bagOpen) openPackPanel();
        endUI();
    };
    auto diceBefore = game.dice;
    hoverFrame(897,280);
    check(boardFlip>0 && hoveredFoe==game.foes[0],"hover begins enemy flip immediately");
    for(int i=0;i<2;++i) hoverFrame(897,280);
    TakeScreenshot("board-flip.png");
    for (int i=0;i<16;++i) hoverFrame(897,280);
    TakeScreenshot("enemy-hover.png");
    hoverFrame(496,778);
    TakeScreenshot("enemy-range.png");
    check(boardFlip==1,"keep inspection while moving onto a card");
    check(boardFlip == 1 && previewFoe == game.foes[0] && diceBefore == game.dice, "enemy hover is read-only");
    hoverFrame(710,199);
    check(boardFlip<1,"enemy inspection closes without waiting");
    auto previousUses=game.used;
    game.used.clear();
    game.target = 0;
    hoverFrame(608,280);
    TakeScreenshot("ally-targeting.png");
    check(aimSource.x>0 && aimSource.y==672,"ally arrow starts at first technique");
    game.target=1;
    hoverFrame(897,280);
    TakeScreenshot("targeting.png");
    check(aimSource.x>0 && aimSource.y==789,"enemy arrow starts at second technique");
    check(boardFlip == 0 && previewFoe == -1, "no inspection while targeting");
    game.target = -1;
    game.used=previousUses;
    hoverFrame(1110,514);
    check(!bagOpen, "pack hover only highlights");
    hoverFrame(1110,514,true);
    check(bagOpen, "click opens pack");
    now += .06f;
    hoverFrame(1110,514);
    TakeScreenshot("pack-opening.png");
    now += .24f;
    shot("backpack.png");
    {
        auto bag=game.u[packSeat].bag;
        game.u[packSeat].bag={{21,0,0},{6,1,0},{2,2,0},{3,1,2}};
        shot("gear-fit.png");
        game.u[packSeat].bag=bag;
    }
    hoverFrame(100,120,true);
    check(!bagOpen,"outside click closes pack");
    resetInput();
    game.actor = 4;
    game.phase = Enemy;
    game.slots.clear();
    game.dice.clear();
    game.awaitingRoll=true;
    game.newRound=false;
    frame();
    now+=.6f;shot("enemy-handoff.png");
    check(game.awaitingRoll && opening::reveal==0 && game.dice.empty(),"enemy handoff without initiative replay");
    now+=.7f;frame();frame();
    now = rolledAt + 1.1f;
    check(rollingTray::active() && now < enemyAt, "enemy roll precedes allocation");
    now = rolledAt + rollingTray::duration + .01f;
    shot("enemy.png");
    check(!queued && dataSet == defaults,
          "menu clicks, Studio catalog, route, shop, battle, backpack and enemy rendering");
    previewAfflictions();
    log << "OK" << endl;
}
