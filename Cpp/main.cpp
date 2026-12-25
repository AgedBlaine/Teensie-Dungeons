#include "battle.hpp"
#include "journey.hpp"
#include "pointers.hpp"
int lastTurn = -1, lastRoll = -1, lastImpact = 0;
Phase lastPhase = Draft;
void sync() {
    if(lastBurn!=game.burnSerial){
        lastBurn=game.burnSerial;
        burnAt=game.burnSerial?now:-10;
    }
    if(view==Play && (game.phase==Battle || game.phase==Enemy))combatFx::collect();
    else {combatFx::events.clear();game.feedback.clear();}
    if (view != Play) {
        chains.clear();
        game.bindings.clear();
        fx::releaseVoice(fx::rollVoice);
        lastTurn = lastRoll = -1;
        lastPhase = Draft;
        return;
    }
    bool change = game.phase != lastPhase || lastTurn != game.turn;
    if (change) {
        oddsOpen=false;forgeHero=forgeKey=-1;
        chains.clear();
        supplies::start();
        resetInput();
        if (game.phase == Shop)
            sound("Merchant");
        if (game.phase == Camp)
            sound("Camp");
        if (game.phase == Won)
            sound("Victory");
        if (game.phase == Lost)
            sound("Defeat");
        lastTurn = game.turn;
        lastPhase = game.phase;
        packSeat = lobby->seat();
        picked = -1;
        if(game.awaitingRoll){
            opening::start();
            rollingTray::tracks.clear();
            fx::releaseVoice(fx::rollVoice);
        }
    }
    if (!game.awaitingRoll && (change || lastRoll != game.rollId)) {
        lastRoll = game.rollId;
        rolledAt = now;
        bool path = game.phase == Path;
        motion = game.replay;
        rollingTray::tracks.clear();
        fx::contacts.clear();
        fx::releaseVoice(fx::rollVoice);
        if (game.phase == Enemy || game.phase == Battle)
            rollingTray::begin();
        if (path)
            for (int i = 0; i < motion.size(); ++i)
                fx::rollHits(motion[i], 0, pathTumble);
        fx::playRoll();
        rollStarted = GetTime();
        if(game.phase==Enemy) enemyAt=now+rollingTray::duration+.12f;
    }
    if (game.impact != lastImpact) {
        hitAt = now;
        lastImpact = game.impact;
    }
    for (const auto &binding : game.bindings) {
        if (binding.actor == game.actor && binding.turn == game.turn)
            chains[binding.key] = {now, binding.values};
        sound(fx::lockDie);
    }
    game.bindings.clear();
    for (const auto &cue : game.combatAudio)
        sound(cue);
    game.combatAudio.clear();
    if (!lobby->couch && !lobby->mine(packSeat))
        packSeat = lobby->seat();
}
void event() {
    bool loss=game.phase==Lost,win=game.phase==Cleared;
    backdrop();
    if(game.phase==Mystery && !game.mystery.is_null()){
        auto &entry=game.mystery;
        popup(txt(entry),860,646);
        gearText(txt(entry,"Text"),720,265,24,cream,756,4);
        auto &choices=entry.at("Choices");
        for(int i=0;i<choices.size();++i){
            float y=385+103*i;
            bool available=game.resolveChoice(i,false);
            if(button(center(720,y,570,53),txt(choices[i],"Label"),true,lobby->owner() && available))
                send({Next,i});
            string detail=game.choiceSummary(choices[i]);
            if(!available)detail="Unavailable   /   "+detail;
            text(detail,720,y+47,19,available?cream:gold,790);
        }
        if(button(center(720,707,290,51),lobby->owner()?"Leave":"Waiting for host",false,lobby->owner()))send({Next});
        return;
    }
    popup(win ? "Dungeon cleared" : loss ? "Party defeated" : "Mystery");
    icon(loss ? 10 : 11,720,405,132);
    text(win ? "Your party has conquered the dungeon!" : loss ? "Gather your party and try again." : txt(dungeon(),"MysteryText"),720,509,24,cream,600);
    if (button(center(720, 583, 288, 55),
               (loss || win)     ? "Return to menu"
               : !lobby->owner() ? "Waiting for host"
               : game.leg+1 == bossLeg(game.floor) ? (beforeBossCamp(game.floor) ? "Make camp" : "Fight boss")
                                 : "Roll paths",
               true, loss || win || lobby->owner())) {
        if (loss || win)
            home();
        else
            send({Next});
    }
    if (button(center(720, 638, 180, 34), "Menu", false, true, 17))
        guide = true;
}
void help() {
    padUI::stops.clear();
    if(manageParty && lobby->multiplayer()){
        popup("Party management",760,556);
        for(int j=0;j<4;j++){
            float y=320+j*74;
            portrait(game.u[j].kit.animal,425,y,63);
            text(game.u[j].name(),585,y,24,cream,232);
            assignments(j,875,y);
        }
        text("Select a player to assign the hero. Mint marks your player.",720,605,18,mint);
        if(button(center(720,662,220,46),"Back"))manageParty=false;
        return;
    }
    popup("Dungeon guide", 750, 570);
    if(padUI::active)padUI::helpPanel();
    else {
    text("Drag dice onto a technique, then choose a glowing target.", 720, 284, 23);
    text("Click a slotted die to undo. Gear and skills grant rerolls.", 720, 322, 21);
    text("Highest initiative acts first. Heroes win ties.", 720, 364, 21);
    text("Armor reduces each hit. Break strips armor. Pierce bypasses it.", 720, 403, 21);
    text("Click the pack to organize it. Press R to rotate an item.", 720, 444, 21);
    text("F1   Studio (solo)     •     F11   Fullscreen     •     Esc   Back", 720, 492, 20, gold);
    }
    if (button(center(507, 575, 185, 52), mute ? "Sound off" : "Sound on"))
        flipMute();
    R exitButton=center(720,575,186,52);
    if(quitCheck){
        box(exitButton,over(exitButton)?rgb(0x9f1828):rgb(0x680c21),rgb(0xff5140),11,3);
        text("Are you sure?",720,575,24,rgb(0xff6553),168,true);
    }
    if (quitCheck ? click(exitButton) : button(exitButton,"Main menu")) {
        if (quitCheck)
            home();
        else
            quitCheck = true;
    }
    if (button(center(935, 575, 190, 52), "Resume", true))
        guide = quitCheck = false;
    if (quitCheck) return;
    else if (lobby->multiplayer()){
        if(button(center(720,648,308,48),"Party Management"))manageParty=true;
    }
    else if (view==Play && button(center(720, 648, 196, 46), "Restart run")) {
        resetInput();
        lobby->solo();
    }
}
// A trigger held across a turn boundary must never skip the next hero.
void endTurnHold(){
    static int turn=-1,device=-1;
    static float began=-1;
    static bool armed=false;
    int d=padUI::active;
    if(turn!=game.turn || device!=d){
        turn=game.turn;device=d;armed=false;began=-1;
    }
    if(!d || !padUI::dev[d].trigger){armed=true;began=-1;return;}
    if(view!=Play || !localTurn() || rollingTray::active() || guide || studio || bagOpen ||
       inspectOpen || boardFlip || itemAim>=0 || game.target>=0 || chosen>=0 || drag>=0 || queued){
        armed=false;began=-1;return;
    }
    if(!armed)return;
    if(began<0)began=now;
    float fraction=clamp((now-began)/.72f,0.f,1.f);
    box({1247,540,157*fraction,6},cream,0,3);
    if(fraction>=1){send({End});armed=false;}
}
#include "dev_tools.hpp"
void frame() {

    padUI::capture=drag>=0 || moving>=0 || pile>=0 || supplies::source>=0;
    padUI::combatLock=view==Play && game.phase==Battle && game.actor<4 && !guide;
    beginUI();
    if(lab::panel())return;
    inspectHint=false; pointers::poll();
    // Defer encounter timers, auto-actions and impact audio until the walk finishes.
    if (journey::draw(lastPhase)) {
        pointers::finish();
        endUI();
        return;
    }
    sync();
    if (!testing) {
        if(padUI::menu && view!=LocalJoin && !studio){
            guide=!guide;
            manageParty=quitCheck=false;
            drag=chosen=moving=pile=-1;supplies::clearHand();
            if(guide)bagOpen=false;
        }
        if(padUI::pack && !studio && !guide && !game.awaitingRoll && view==Play &&
            game.phase==Battle && !rollingTray::active() && !boardFlip && drag<0 && game.target<0){
            if(bagOpen)resetInput();
            else {bagOpen=true;packStarted=now;packSeat=game.actor;picked=moving=pile=chosen=-1;}
        }
        if (IsKeyPressed(KEY_F11) || padUI::fullscreen)
            fullScreen();
        if (IsKeyPressed(KEY_F1) || padUI::editor) {
            if (lobby->id || view == Waiting || view==LocalJoin)
                toast("Studio is offline only");
            else if(deskUI::requestClose()){
                cancel();
                studio = !studio;
                rosterDrag={};
                choiceDrag={};
                drag = moving = chosen = -1;
            }
        }
        if ((IsKeyPressed(KEY_ESCAPE) && padUI::allowed(0)) || padUI::back) {
            if(guide){guide=manageParty=quitCheck=false;}
            else if(supplies::source>=0) supplies::clearHand();
            else if(moving>=0 || pile>=0){moving=pile=-1;coinDown=false;}
            else if (mode != None){
                if(deskUI::requestClose())cancel();
            }
            else if(rosterDrag.from>=0)rosterDrag={};
            else if(choiceDrag.from>=0)choiceDrag={};
            else if (studio)
                studio = false;
            else if (view == Build)
                view = Choose;
            else if (view != Play)
                home();
            else if (guide || bagOpen)
                resetInput();
            else if(oddsOpen)oddsOpen=false;
            else if(inspectOpen) inspectOpen=false;
            else if(itemAim>=0) itemAim=-1;
            else if (game.target >= 0 && localTurn())
                send({Undo, game.slots.at(game.target).back()});
            else if (chosen >= 0 || drag >= 0)
                chosen = drag = -1;
            else
                guide = true;
        }
    }
    bool modal=guide && view!=Play;
    bool savedPress=press;
    if(modal)press=false;
    if (view == Choose || view == Build)
        choose();
    else if (view != Play)
        menu();
    else {
        bool expanded = rollingTray::active();
        bool openingTurn=game.awaitingRoll;
        bool wasGuide = guide, blocked = guide || bagOpen || expanded || openingTurn;
        P cursor=mouse;
        if(openingTurn) mouse={-200,-200};
        bool p = press, b = release;
        if (blocked) {
            press = release = false;
            blockMark = true;
        }
        if (game.phase == Battle || game.phase == Enemy) {
            pointers::combat();
        } else if (game.phase == Shop || game.phase==Won || game.phase==Camp)
            supplies::draw();
        else if (game.phase == Path)
            paths();
        else if(game.phase==Forge)runeforge();
        else
            event();
        if (blocked) {
            mouse=cursor;
            blockMark = false;
            press = p;
            release = b;
        }
        if (expanded)
            rollingTray::draw();
        if (!expanded && !openingTurn && view == Play && game.phase != Path && game.phase!=Forge && game.phase != Shop && game.phase!=Camp && game.phase!=Won) {
            if (game.phase != Enemy && (game.phase != Battle || boardFlip == 0)) miniPack();
            if (bagOpen)
                openPackPanel();
        }

        if(openingTurn && opening::ready() && lobby->owner() && (!guide || lobby->id) && !studio && !queued)
            send({RollTurn});
        if (!openingTurn && game.phase == Enemy && now >= enemyAt && !studio && lobby->owner() && !queued &&
            (!guide || lobby->id)) {
            send({EnemyTick});
            enemyAt = now + .95f;
        }
    }
    if(modal)press=savedPress;
    if(!guide && !bagOpen){
        if(view==Play && game.phase!=Shop && !rollingTray::active())timeline();
        settingsCog();
    }else if(guide)help();
    if(!guide)manageParty=false;
    if(!testing)endTurnHold();
    studioUI();
    if (now < until) {
        auto *old = dl;
        dl = ui::GetForegroundDrawList();
        float noticeY=studio && (mode==Catalog || mode==Editor) ? 874.f:80.f;
        box(center(720, noticeY, 610, 43), ink, gold);
        text(notice, 720, noticeY, 19, cream, 586);
        dl = old;
    }
    pointers::finish();
    endUI();
    if (queued) {
        auto c = *queued;
        queued.reset();
        if (!lobby->action(c))
            toast("Action unavailable • check space, turn or target");
        else {
            static const map<int, string> cues = {{Slot, "Slot die"}, {Buy, "Buy"},
                                                  {Sell, "Sell"}, {Give,"Move item"}, {CampUse,"Use item"}, {Use, "Use item"},
                                                  {BreakBank, "Break bank"}};
            if (cues.count(c.op))
                sound(c.op==Give && coin(c.i) ? fx::dropGold : cues.at(c.op));
        }
        chosen = drag = -1;
    }
}
// Keep the verification harness inexpensive to compile even in optimized builds.
#ifdef _MSC_VER
#pragma optimize("",off)
#endif
#include "tests.hpp"
#include "visual_tests.hpp"
#include "steam_test.hpp"
#ifdef _MSC_VER
#pragma optimize("",on)
#endif
int main(int argc, char **argv) {
    ChangeDirectory(GetApplicationDirectory());
    if (argc > 1 && string(argv[1]) == "--verify-studio") {
        testing = true;
        fx::init({});
        fx::linked = true;
        fx::refresh(true);
        if (fx::loadedAt == fs::file_time_type{} ||
            fx::live != J::parse(ifstream(fx::projectFile)).get<fx::Library>())
            return 2;
        return launchStudio(fx::studioHome.wstring(), true) ? 0 : 1;
    }
    string modeArg=argc>1?argv[1]:"";
    previewCatalog=modeArg=="--catalog";
    bool visual=modeArg=="--preview" || modeArg=="--verify-lab" || modeArg=="--verify-studio-ui" || modeArg=="--verify-render";
    bool quick=modeArg=="--verify-inventory" || modeArg=="--verify-passives" || modeArg=="--verify-replay" || modeArg=="--verify-catalog" || modeArg=="--verify-floors" || modeArg=="--verify-combat";
    testing = quick || visual || modeArg=="--verify" || modeArg=="--verify-steam" || modeArg=="--export-rules";
    try {
        SetTraceLogLevel(LOG_WARNING);
        loadData();
        checkCatalog();
        if(quick){quickTests(modeArg);return 0;}
        if(modeArg=="--verify-steam") return verifySteam();
        if(modeArg=="--export-rules"){
            dataSet=readFile(savePath);
            checkCatalog();
            ofstream output("release-rules.json");
            output<<J::diff(defaults,dataSet).dump(2)<<endl;
            return output.good()?0:1;
        }
        SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT | (testing ? FLAG_WINDOW_HIDDEN : 0));
        InitWindow(1152, 720, "Teensie Dungeons");
        if(!testing) HideCursor();
        SetWindowMinSize(800, 500);
        SetExitKey(KEY_NULL);
        SetTargetFPS(120);
        loadUI();
        fx::init(userDir);
        lobby = make_unique<Lobby>();
        bool localPad=false;
        for(int j=0;j<=GLFW_JOYSTICK_LAST;++j)
            if(glfwJoystickPresent(j)){localPad=true;break;}
        if(!localPad || modeArg=="+connect_lobby" || modeArg=="--steam")enableOnlinePlay();
        if(modeArg=="--preview"){
            require(argc==4,"Expected --preview hero|enemy|floor ID");
            captureOne(argv[2],stoi(argv[3]));
        }else if(visual && modeArg!="--verify-lab")visualTests(modeArg);
        else if(modeArg=="--verify-lab"){
            ofstream log("../quick.log");
            lab::reload(true);lab::opened=true;frame();saveTestFrame("sandbox.png");
            lab::kind=3;lab::depth=floorCount();lab::extras[0]=59;lab::start();
            require(game.foes.size()==2 && game.u[4].kind==0 && game.u[0].item(59)>=0,"Sandbox setup");
            auto retained=textures.at("hall").id;
            sheets::stamps.erase(fs::path("data/Art")/"frost.png");
            lab::reload(false);require(textures.at("hall").id==retained,"Reuse unchanged textures");frame();saveTestFrame("sandbox-battle.png");
            game.u[3].bag={{29}};game.u[3].armor=4;game.hitUnit(game.u[3],3);
            require(game.tracePassives && !game.passiveLog.empty() && game.passiveLog.back().find("Armor block")!=string::npos,"Sandbox passive history");
            lab::opened=true;frame();frame();saveTestFrame("sandbox-history.png");
            log<<"PASS sandbox and live reload\nOK"<<endl;
        }else if (testing)
            tests();
        else {
            if (argc >= 3 && string(argv[1]) == "+connect_lobby")
                try {
                    lobby->open(false, stoull(argv[2]));
                } catch (...) {
                }
            while (!WindowShouldClose() && !exitGame) {
                fx::refresh();
                fx::ambience(view==Play && game.phase==Camp);
                if (lobby->steam)
                    SteamAPI_RunCallbacks();
                if (lobby->connectingUntil && now > lobby->connectingUntil)
                    lobby->leave("Steam lobby timed out");
                frame();
            }
        }
        lobby->leave();
        bool steam=lobby->steam;
        lobby.reset();
        if(padUI::steamInput)SteamInput()->Shutdown();
        if (steam)
            SteamAPI_Shutdown();
        for (auto &[s, t] : textures)
            UnloadTexture(t);
        pointers::nativeCursor::clear();
        ui::DestroyContext();
        if (!testing && IsAudioDeviceReady()) {
            {fx::ambience(false); fx::close();}
            CloseAudioDevice();
        }
        if(verificationFrame.data)UnloadImage(verificationFrame);
        CloseWindow();
        return 0;
    } catch (exception &e) {
        ofstream(testing ? "../verify.log" : "error.log", ios::app) << "ERROR " << e.what() << endl;
        return 1;
    }
}
