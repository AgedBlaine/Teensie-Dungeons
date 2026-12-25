#pragma once
#include "external/msf_gif.h"
void saveTestFrame(const char *name){
    require(verificationFrame.data && ExportImage(verificationFrame,name),string("save ")+name);
}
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
        if(f==0) saveTestFrame("afflictions.png");
        auto shot=verificationFrame;
        if(frames.is_open()) frames.write(static_cast<const char*>(shot.data),shot.width*shot.height*4);
        msf_gif_frame(&gif,static_cast<unsigned char*>(shot.data),4,16,shot.width*4);
    }
    auto result=msf_gif_end(&gif);
    require(result.data!=nullptr,"affliction preview encoding");
    ofstream output("afflictions.gif",ios::binary);
    output.write(static_cast<const char*>(static_cast<const void*>(result.data)),result.dataSize);
    msf_gif_free(result);
    output.close();
    require(output.good(),"affliction preview save");
}
#include "network_tests.hpp"
void testInventory(function<void(bool,string)>);
void testClassGear(function<void(bool,string)>,Game);
#include "quick_tests.hpp"
#include "combatTests.hpp"
#include "studioTests.hpp"
#include "battleTests.hpp"
// Silent, offline integration suite. All catalog mutations are in memory only.
void tests() {
    ofstream log("../verify.log");
    auto check = [&](bool ok, string message) {
        require(ok, message);
        log << "PASS " << message << endl;
    };
    check(!IsAudioDeviceReady() && !lobby->steam, "audio and Steam disabled");
    for(const auto *catalog:{&defaults,&releaseCatalog})
        for(auto &c:catalog->at("Classes")){
            VI ids=c.at("Gear");
            require(ids.size()>=4 && ids.size()<=6 && !has(ids,10) && !has(ids,24),"No starting Band or Pearl");
        }
    auto checkStarts=[&](const J &catalog){
        for(auto [animal,item]:retiredStarts)
            require(!has(catalog.at("Classes").at(animal).at("Gear").get<VI>(),item)
                    || !needsRetirement(catalog,animal,item),"unsupported starting passive");
        require(!needsRetirement(catalog,7,34),"Crystal Storm accepts matching dice");
    };
    for(auto *rules:{&defaults,&releaseCatalog})for(auto &c:rules->at("Classes"))
        require(!has(c.at("Gear"),retiredSword),"Longsword removed from starting gear");
    checkStarts(defaults);checkStarts(releaseCatalog);
    for(auto *rules:{&defaults,&releaseCatalog}){
        require(rules->at("Skills")[46]["Art"]==131 && rules->at("Gear")[6]["art"]==67,"distinct Bladework artwork");
        require(rules->at("Gear")[6]["Trait"]=="Front Pierce" && rules->at("Gear")[6]["Skill"]["Front"]==0,
                "Knight's Sword passive replaces normal rank damage");
    }
    {
        set<string> listed;
        for(auto &[group,names]:effectGroupsMenu)for(auto &name:names){
            require(listed.insert(name).second,"duplicate effect "+name);
            if(refundsDice(name))require(group=="Dice","refund category");
            if(name=="Ward")require(group=="Defensive" && indexOf(names,"Armor")+1==indexOf(names,name),"Ward follows Armor");
        }
        J card=skill(7);
        card["First"]["Runeforge"]=runeVersion(card["First"]);
        J before=card;
        swapTechniques(card,7);
        require(card["Second"]==before["First"] && card["First"]==before["Second"] &&
                card["Third"]==before["Third"],"swap includes upgrade and preserves third technique");
        swapTechniques(card,7);
        check(card==before,"Studio technique swap round trip");
    }
    check(true,"audited starting gear and Wizard doubles");
    check(txt(gear(10),"name")=="Band of Potential","Band retained outside starting kits");
    if(fs::exists(savePath)){
        dataSet=readFile(savePath);
        checkCatalog();
        auto original=J::parse(ifstream(savePath));
        if(!original.contains("InnateGearAudit"))checkStarts(dataSet);
        for(int i=0;i<20;++i){
            auto old=original["Classes"][i];
            if(i==0 && !original.contains("BladeworkRevision")){
                int id=cls(i)["Innates"].back();
                require(txt(skill(id))=="Bladework","Knight learns Bladework in existing Studio catalog");
                old["Innates"].push_back(id);
            }
            require(cls(i)["Innates"]==old["Innates"],"class innate choices changed");
            if(!original.contains("ClassEquipment")){
                VI choices=old["Gear"];
                for(auto &v:choices) if(v>=27) v+=21;
                choices.push_back(27+i);
                if(!original.contains("StartingGearRevision")){
                    erase(choices,10);
                    if(i==9 && choices.size()>6) erase(choices,8);
                    if(i==19 && choices.size()>6) erase(choices,19);
                    if(i==19 && choices.size()>6) erase(choices,3);
                }
                erase(choices,24);erase(choices,retiredSword);
                for(auto [animal,item]:retiredStarts) if(animal==i && needsRetirement(dataSet,i,item))erase(choices,item);
                require(cls(i)["Gear"]==choices,"Studio equipment import");
            }
        }
        check(dataSet["Classes"].size()>=25 && dataSet["Skills"].size()>=41 && dataSet["Summons"].size()>=11,"new classes imported into Studio");
        for(int i=0;i<5;++i)require(has(cls(20+i)["Gear"],48+i),"Studio recruit equipment import");
        check(dataSet["ClassEquipment"]==1,"Studio class choices preserved");
        check(dataSet["Monsters"].size()>=28 && dataSet["Summons"].size()>=9,"existing Studio catalog imports with bestiary");
        dataSet=defaults;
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
    check(g.u[3].funds() == 0 && g.paths.size() == dungeon()["PathDice"] &&
              all_of(g.party.begin(), g.party.end(), [&](int i) { return g.u[i].item(1) < 0; }),
          "gold, paths, starting gear");
    auto &hero = g.u[3];
    hero.hp = 1;
    hero.locks[1] = {4};
    testJourneyRules();
    check(true,"Custom route odds, event choices, replay and fallback");
    check(pathOdds(3)==array<int,5>{96,42,42,22,10},"enumerate all 216 Path rolls");
    check(PathBonuses({2,2,3,3,1}).merchant && PathBonuses({2,2,3,3,1}).forge &&
        !PathBonuses({1,3,5}).forge && PathBonuses({5,5,5}).forge,"bonus routes on extra dice and triples");
    for(int i=0;i<g.paths.size();i++)require(cube.top(g.replay[i].frames.back())==g.paths[i],"physical path D6");
    {
        Game f=g;f.paths={1,1,3};
        int key=f.innates(3).front();
        auto original=technique(key);
        auto upgraded=original;
        upgraded["Name"]="Runic Rally";upgraded["Rule"]="3-";upgraded["Uses"]=2;
        technique(key)["Runeforge"]=upgraded;checkCatalog();
        check(!f.act({PickPath,merchantRoute}) && f.act({PickPath,forgeRoute}) &&
            f.act({Engrave,key,3,3}) && !f.act({Engrave,key,3,3}) && f.act({Next}) &&
            f.activeTech(key)==upgraded && technique(key)["Name"]==original["Name"],"custom rune persists without changing base");
        technique(key)=original;
    }
    for(int step=0;step<bossLeg();step++){
        g.paths={6,6,1};
        check(g.pathChoice(campRoute)==(step+1==dungeon()["CampPath"]),"camp option only on third path");
        require(g.act({PickPath,step+1==dungeon()["CampPath"]?campRoute:step==3?merchantRoute:0}) && g.act({Next}),"path transition");
        if(step+1==dungeon()["CampPath"])check(hero.hp==1+(hero.maximum*30+99)/100 && hero.locks.empty(),"camp heals and releases all locked dice");
    }
    check(g.phase==Camp && g.act({Next}),"guaranteed pre-boss camp");
    check(g.leg == bossLeg() && g.u[5].kind == floorDef(1)["Boss"], "configured boss depth");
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
    testInventory(check);
    auto fight=combatTests(check);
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
    testReplay(check);
    studioTests(check,fight,log);
    battleTests(check);
    previewAfflictions();
    log << "OK" << endl;
}
