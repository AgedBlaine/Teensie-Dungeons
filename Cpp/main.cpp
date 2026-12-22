#include "battle.hpp"
#include "journey.hpp"
int lastTurn = -1, lastRoll = -1, lastImpact = 0;
Phase lastPhase = Draft;
void sync() {
    if(lastBurn!=game.burnSerial){
        lastBurn=game.burnSerial;
        burnAt=game.burnSerial?now:-10;
    }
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
    if (!lobby->mine(packSeat))
        packSeat = lobby->seat();
}
void event() {
    bool loss=game.phase==Lost;
    backdrop();
    popup(loss ? "Party defeated" : "Mystery");
    icon(loss ? 10 : 11,720,405,132);
    text(loss ? "Gather your party and try again." : "You hear distant footsteps. Nothing stirs.",720,509,24);
    if (button(center(720, 583, 288, 55),
               loss              ? "Return to menu"
               : !lobby->owner() ? "Waiting for host"
               : game.leg == 4   ? "Descend"
               : game.leg == 3   ? "Face the King"
                                 : "Roll paths",
               true, loss || lobby->owner())) {
        if (loss)
            home();
        else
            send({Next});
    }
    if (button(center(720, 638, 180, 34), "Menu", false, true, 17))
        guide = true;
}
void help() {
    popup("Dungeon guide", 750, 570);
    text("Drag dice onto a technique, then choose a glowing target.", 720, 284, 23);
    text("Click a slotted die to undo. Gear and skills grant rerolls.", 720, 322, 21);
    text("Highest initiative acts first. Heroes win ties.", 720, 364, 21);
    text("Armor reduces each hit. Break strips armor. Pierce bypasses it.", 720, 403, 21);
    text("Click the pack to organize it. Press R to rotate an item.", 720, 444, 21);
    text("F1   Studio (solo)     •     F11   Fullscreen     •     Esc   Back", 720, 492, 20, gold);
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
    else if (lobby->id)
        text("Steam lobby " + to_string(lobby->id) + "  •  " +
                 str(4 - count(lobby->members.begin(), lobby->members.end(), 0ull)) + " players",
             720, 644, 20);
    else if (button(center(720, 648, 196, 46), "Restart run")) {
        resetInput();
        lobby->solo();
    }
}
void frame() {
    beginUI();
    // Defer encounter timers, auto-actions and impact audio until the walk finishes.
    if (journey::draw(lastPhase)) {
        endUI();
        return;
    }
    sync();
    if (!testing) {
        if (IsKeyPressed(KEY_F11))
            fullScreen();
        if (IsKeyPressed(KEY_F1)) {
            if (lobby->id || view == Waiting)
                toast("Studio is offline only");
            else {
                cancel();
                studio = !studio;
                drag = moving = chosen = -1;
            }
        }
        if (IsKeyPressed(KEY_ESCAPE)) {
            if(supplies::source>=0) supplies::clearHand();
            else if (mode != None)
                cancel();
            else if (studio)
                studio = false;
            else if (view == Build)
                view = Choose;
            else if (view != Play)
                home();
            else if (guide || bagOpen)
                resetInput();
            else if(itemAim>=0) itemAim=-1;
            else if (game.target >= 0 && localTurn())
                send({Undo, game.slots.at(game.target).back()});
            else if (chosen >= 0 || drag >= 0)
                chosen = drag = -1;
            else
                guide = true;
        }
    }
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
            stage();
            desk();
        } else if (game.phase == Shop || game.phase==Won || game.phase==Camp)
            supplies::draw();
        else if (game.phase == Path)
            paths();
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
        if (!expanded && !openingTurn && view == Play && game.phase != Path && game.phase != Shop && game.phase!=Camp && game.phase!=Won) {
            if (game.phase != Enemy && (game.phase != Battle || boardFlip == 0)) miniPack();
            if (bagOpen)
                openPackPanel();
        }
        if (wasGuide && guide)
            help();
        if(openingTurn && opening::ready() && lobby->owner() && (!guide || lobby->id) && !studio && !queued)
            send({RollTurn});
        if (!openingTurn && game.phase == Enemy && now >= enemyAt && !studio && lobby->owner() && !queued &&
            (!guide || lobby->id)) {
            send({EnemyTick});
            enemyAt = now + .95f;
        }
    }
    studioUI();
    if (now < until) {
        auto *old = dl;
        dl = ui::GetForegroundDrawList();
        float noticeY=studio && (mode==Catalog || mode==Editor) ? 874.f:80.f;
        box(center(720, noticeY, 610, 43), ink, gold);
        text(notice, 720, noticeY, 19, cream, 586);
        dl = old;
    }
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
#include "tests.hpp"
#include "steam_test.hpp"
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
    testing = modeArg=="--verify" || modeArg=="--verify-steam" || modeArg=="--export-rules";
    try {
        SetTraceLogLevel(LOG_WARNING);
        loadData();
        checkCatalog();
        if(modeArg=="--verify-steam") return verifySteam();
        if(modeArg=="--export-rules"){
            dataSet=readFile(savePath);
            checkCatalog();
            ofstream output("release-rules.json");
            output<<J::diff(defaults,dataSet).dump(2)<<endl;
            return output.good()?0:1;
        }
        bool steam = !testing && SteamAPI_IsSteamRunning() && SteamAPI_Init();
        SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT | (testing ? FLAG_WINDOW_HIDDEN : 0));
        InitWindow(1152, 720, "Teensie Dungeons");
        SetWindowMinSize(800, 500);
        SetExitKey(KEY_NULL);
        SetTargetFPS(120);
        loadUI();
        fx::init(userDir);
        lobby = make_unique<Lobby>();
        lobby->steam = steam;
        if (testing)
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
                if (steam)
                    SteamAPI_RunCallbacks();
                if (lobby->connectingUntil && now > lobby->connectingUntil)
                    lobby->leave("Steam lobby timed out");
                frame();
            }
        }
        lobby->leave();
        lobby.reset();
        if (steam)
            SteamAPI_Shutdown();
        for (auto &[s, t] : textures)
            UnloadTexture(t);
        ui::DestroyContext();
        if (!testing && IsAudioDeviceReady()) {
            {fx::ambience(false); fx::close();}
            CloseAudioDevice();
        }
        CloseWindow();
        return 0;
    } catch (exception &e) {
        ofstream(testing ? "../verify.log" : "error.log", ios::app) << "ERROR " << e.what() << endl;
        return 1;
    }
}
