#pragma once
void battleTests(function<void(bool,string)> check){
    using namespace fx;
    auto shot = [](const char *name) {
        frame();
        saveTestFrame(name);
    };
    game = Game{};
    game.begin(56);
    frame();
    check(journey::step == journey::Entry, "entry starts before path dice");
    int oldWidth=GetScreenWidth(),oldHeight=GetScreenHeight();
    SetWindowSize(1280,720);
    now += 1.65f;
    shot("entry-fade.png");
    now=float(journey::started)+2.98f;
    shot("entry-black.png");
    Image blackout=verificationFrame;
    bool covered=blackout.width==1280 && blackout.height==720;
    for(int x:{8,640,1271}){
        auto pixel=GetImageColor(blackout,x,360);
        covered=covered && pixel.r<6 && pixel.g<6 && pixel.b<6;
    }
    check(covered,"widescreen entrance fades to black at both edges and center");
    now=float(journey::started)+3.24f;
    shot("entry-dungeon.png");
    SetWindowSize(oldWidth,oldHeight);
    check(journey::doorPlayed && journey::musicPlayed, "entrance audio timing");
    now = float(journey::started)+4.52f;
    shot("march.png");
    now = float(journey::started)+5.01f;
    frame();
    check(journey::step == journey::Idle && rollAge() < .1f, "first roll after march");
    now += 2;
    shot("paths.png");
    auto pathClick=[](P p){beginUI();mouse=p;press=true;paths();endUI();};
    pathClick({164,145});check(oddsOpen,"expand odds preview");shot("path-odds.png");
    pathClick({310,434});check(!oddsOpen && !queued,"dismiss odds without choosing route");
    {
        auto save=game;auto rolls=motion;
        game.leg=2;game.paths={1,3,3};
        for(int j=0;j<3;j++)motion[j].frames.back()=faceRotation(game.paths[j]);
        shot("path-bonuses.png");game=save;motion=rolls;
    }
    {
        auto before=game;
        game.phase=Forge;lastPhase=Forge;
        forgeHero=3;forgeKey=game.innates(3).front();
        shot("runeforge.png");
        game=before;lastPhase=Path;forgeHero=forgeKey=-1;
    }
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
        for(int f=2;f<=floorCount();++f){
            game.floor=f;game.leg=bossLeg();game.battle(false);
            require(game.u[4].kind!=game.u[5].kind && game.u[6].kind!=game.u[5].kind,"no duplicate boss");
            require(game.u[5].kind==floorDef(f)["Boss"],"configured boss");
            if(f==4)game.act({RollTurn});
            game.awaitingRoll=false;
            beginUI();stage();desk();endUI();
            string shotName=f<=4?txt(floorDef(f),"Background")+".png":"floor-"+str(f)+".png";
            saveTestFrame(shotName.c_str());
        }
        beginUI();box({-margin,-padY,1440+2*margin,900+2*padY},rgb(0x19192c));
        for(int i=0;i<6;++i){
            float x=240+480*(i%3),y=148+390*(i/3);
            creature(36+i,x,y,179);
            creature(36+i,x-55,y+144,50);
            inactiveSprite=true;
            creature(36+i,x+55,y+144,50,0,rgb(0xc4c4cf,184));
            inactiveSprite=false;
            text(monster(34+i).value("Name",""),x,y+206,25,cream);
        }
        endUI();saveTestFrame("frostfolk.png");
        game=before;
    }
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
        check(supplies::amount==30 && supplies::carrying,"hold picks full gold pile");
        supplies::clearHand();
        game.battle(true);
        for(int i:game.foes) game.u[i].hp=0;
        game.result();
        frame();
        now+=2;
        shot("rewards.png");
        check(game.chest.funds()==15 && game.chest.bag.size()>2,"chest payout");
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
    now=opening::started+.48f;shot("initiative-roll.png");now+=opening::rolling+opening::linger;
    shot("initiative.png");
    check(opening::entrance(0)>0 && opening::entrance(2)==0,"initiative dice retire in portrait order");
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
        auto before=game;
        game.hero().kit.skills[0]=7;
        game.used.clear();
        game.dice[0]=3;
        int key=thirdBase+7;
        shot("elementalism.png");
        check(triple(skill(7)) && game.slotOK(0,key,0) && lobby->action({Slot,0,key,0})
              && game.casts(key)==1 && game.combo(14) && game.combo(15),"third technique casts and counts for combo");
        setTriple(skill(7),false);
        check(!game.canUse(key) && skill(7).contains("Third"),"hide third row without losing edits");
        setTriple(skill(7),true);
        game=before;
    }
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
        {
            auto original=game;
            game.hero().kit.choose(6);
            game.hero().bag.clear();
            for(int id:{58,15})game.hero().bag.push_back(game.hero().fit(id).value());
            shot("mirage.png");
            game=original;
        }
        {
            auto original=game;
            auto priorEvents=combatFx::events;
            auto time=now;
            auto priorHit=hitAt;
            hitAt=time;
            game.burnActor=-1;
            combatFx::events.clear();game.feedback.clear();
            auto &caster=game.hero();
            caster.hp=caster.maximum-4;
            game.apply(J::array({
                {{"Kind","Damage"},{"Amount",8},{"Target","Target"}},
                {{"Kind","Poison"},{"Amount",2},{"Target","Target"}},
                {{"Kind","Heal"},{"Amount",2},{"Target","Self"}}
            }),4);
            combatFx::collect();
            bool healed=false,poisoned=false;
            for(auto &cue:combatFx::events){
                auto &f=cue.result;
                if(f.id==4 && f.hp<0 && f.blows==1 && f.status[2]==2)poisoned=true;
                if(f.id==game.actor && f.hp==2)healed=true;
            }
            check(healed && poisoned && game.feedback.empty(),"independent hit, affliction and heal feedback");
            auto poseAt=[](int id){return combatFx::pose(id,combatFx::impactCue(id));};
            for(int spriteId=0;spriteId<heroSpriteCount;++spriteId){
                for(auto pose:{HeroPose::Neutral,HeroPose::Attacking,HeroPose::Damaged}){
                    auto r=heroPoseBounds(spriteId,pose,100,200,167,1.09f,.15f);
                    float delta=(r.h-167*1.09f)*(.5f-17.f/398.f);
                    require(r.w>0 && fabsf(r.cx()-delta*sinf(.15f)-100)<.001f &&
                            fabsf(r.cy()+delta*cosf(.15f)-200)<.001f,"hero pose baseline");
                }
            }
            check(fabsf(heroPoseBounds(3,HeroPose::Attacking,0,0,100,1,0).w-136)<.01f,
                  "Crow Rogue attack matches neutral hood scale");
            check(poseAt(game.actor)==HeroPose::Attacking && poseAt(4)==HeroPose::Neutral,
                  "cast precedes impact");
            for(int i=0;i<2;++i){
                now=time+(i?.46f:.17f);
                check(poseAt(game.actor)==(i?HeroPose::Neutral:HeroPose::Attacking) &&
                      poseAt(4)==(i?HeroPose::Neutral:HeroPose::Damaged),"cast and impact pose windows");
                beginUI();stage();desk();miniPack();timeline();
                pointers::draw({470,510},false,0);
                endUI();saveTestFrame(i?"combat-heal.png":"combat-strike.png");
            }
            combatFx::events.push_back({{1,indexOf(game.party,1),0,3},time+.5f});
            now=time+.95f;
            check(poseAt(1)==HeroPose::Damaged,"blocked multihit holds defensive pose");
            beginUI();stage();desk();miniPack();timeline();endUI();
            saveTestFrame("combat-defend.png");
            now=time+2;combatFx::collect();
            check(poseAt(1)==HeroPose::Neutral,"defensive pose expires");
            check(combatFx::events.empty(),"combat effects expire");
            game=original;now=time;hitAt=priorHit;combatFx::events=priorEvents;
        }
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
        saveTestFrame("status-help.png");
        game.apply(buff,who);
        game.roll();
        check(game.giftedRoll==2 && game.empoweredCount==4,"stacked self Empower adds no hearts");
        J wound=J::array({{{"Kind","Bleed"},{"Target","Target"},{"Amount",2}}});
        unit.status[3]=0;
        game.apply(wound,who);
        game.apply(wound,who);
        check(unit.status[3]==4,"Bleed 2 plus Bleed 2");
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
    {
        auto before=game;
        auto oldBodies=bodies;
        auto oldPads=padUI::dev;
        padUI::active=1;
        padUI::dev[1].online=true;
        padUI::Samples input{};
        auto playPad=[&](P pos,bool held){
            padUI::dev[1].pos=pos;
            input[1].buttons[padUI::Accept]=held;
            padUI::dispatch(input,false,false,false);
            pointer(mouse,press,release);
        };
        playPad(bodies[0].pos,true);
        playPad({496,716},false);
        require(game.target==0,"controller drop on Rally");
        playPad({608,280},true);
        check(game.target<0 && game.rerolls==1 && game.dice[0]==0,"controller pickup, drop and target");
        game=before;bodies=oldBodies;
        padUI::dev=oldPads;padUI::active=0;
    }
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
    check(boardFlip==0 && inspectHint && hoveredUnit==game.foes[0],"hover offers inspection without flipping");
    beginUI();mouse={897,280};stage();desk();
    pointers::draw(mouse,true,1);
    pointers::draw({549,685},false,2);
    endUI();saveTestFrame("party-pointers.png");
    hoverFrame(897,280,true);
    check(boardFlip>0 && inspectOpen,"click starts inspection");
    for(int i=0;i<2;++i) hoverFrame(897,280);
    saveTestFrame("board-flip.png");
    for (int i=0;i<16;++i) hoverFrame(897,280);
    saveTestFrame("enemy-hover.png");
    hoverFrame(496,778);
    saveTestFrame("enemy-range.png");
    check(boardFlip==1,"keep inspection while moving onto a card");
    check(boardFlip == 1 && previewUnit == game.foes[0] && diceBefore == game.dice, "enemy hover is read-only");
    hoverFrame(710,199,true);
    check(boardFlip<1,"enemy inspection closes without waiting");
    for(int i=0;i<10;++i) hoverFrame(710,199);
    int allyRank=game.party[1]==game.actor?2:1;
    float allyX=combatX(false,allyRank);
    hoverFrame(allyX,280,true);
    for(int i=0;i<10;++i)hoverFrame(allyX,280);
    check(inspectHint && boardFlip==1 && previewUnit==game.party[allyRank] && diceBefore==game.dice,"inspect off-turn ally without changing dice");
    saveTestFrame("ally-inspect.png");
    hoverFrame(allyX,280,true);
    for(int i=0;i<10;++i)hoverFrame(710,199);
    check(!inspectOpen && boardFlip==0,"return from ally inspection");
    auto previousUses=game.used;
    game.used.clear();
    game.target = 0;
    hoverFrame(608,280);
    saveTestFrame("ally-targeting.png");
    check(aimSource.x>0 && aimSource.y==672,"ally arrow starts at first technique");
    game.target=1;
    hoverFrame(897,280);
    saveTestFrame("targeting.png");
    check(aimSource.x>0 && aimSource.y==789,"enemy arrow starts at second technique");
    check(boardFlip == 0 && previewUnit == -1, "no inspection while targeting");
    game.target = -1;
    game.used=previousUses;
    hoverFrame(1110,514);
    check(!bagOpen, "pack hover only highlights");
    hoverFrame(1110,514,true);
    check(bagOpen, "click opens pack");
    now += .06f;
    hoverFrame(1110,514);
    saveTestFrame("pack-opening.png");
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
}
