#pragma once
#include <chrono>
#include <thread>

// Live single-account transport check. No renderer, audio device, friends
// invitations or public matchmaking. Run from a writable extracted build.
int verifySteam(){
    using namespace chrono;
    ofstream log("steam-check.log");
    SteamErrMsg err{};
    if(!SteamAPI_IsSteamRunning()){
        log<<"Steam is not running"<<endl;
        return 1;
    }
    if(SteamAPI_InitEx(&err)!=k_ESteamAPIInitResult_OK){
        log<<"Steam initialization failed: "<<err<<endl;
        return 1;
    }
    int result=1;
    vector<Packet> echoes;
    try{
        auto check=[&](bool ok,string label){
            require(ok,label);
            log<<"PASS "<<label<<endl;
        };
        check(SteamUtils()->GetAppID()==480 && SteamUser()->BLoggedOn(),"Steam online, development App ID 480");
        lobby=make_unique<Lobby>();
        lobby->steam=true;
        lobby->onEcho=[&](const Packet &p){echoes.push_back(p);};
        auto waitFor=[&](auto done){
            auto deadline=steady_clock::now()+seconds(25);
            do{
                SteamAPI_RunCallbacks();
                if(done()) return true;
                if(view==Home && !notice.empty()) return false;
                this_thread::sleep_for(milliseconds(15));
            }while(steady_clock::now()<deadline);
            return false;
        };
        auto echoed=[&](int type,int revision){
            return waitFor([&]{return any_of(echoes.begin(),echoes.end(),[&](auto &p){
                return p.magic==Packet{}.magic && p.type==type && p.version==lobby->version && p.revision==revision;
            });});
        };
        auto local=catalogVersion();
        lobby->open(true,0,true);
        check(waitFor([]{return view==Choose && lobby->id && lobby->owner();}),"private lobby creation and entry");
        auto mm=SteamMatchmaking();
        check(lobby->seat()==3 && mm->GetLobbyMemberLimit(lobby->id)==4 &&
              lobby->present(lobby->self) && string(mm->GetLobbyData(lobby->id,"teensie_build"))=="8",
              "Steam owner, roster, four slots and build marker");
        lobby->roster();
        check(echoed(Seats,0),"binary roster packet round trip");
        lobby->start();
        check(view==Play && echoed(Launch,0),"seeded launch packet round trip");
        Game replayGame;
        for(auto &p:echoes) if(p.type==Launch){
            for(int i=0;i<4;++i) replayGame.u[i].kit=p.builds[i].kit();
            replayGame.begin(p.seed);
        }
        check(game.paths==replayGame.paths && game.rng==replayGame.rng,"seed and party replay");
        check(lobby->action({PickPath,0}) && echoed(Commit,0),"host route commit round trip");
        auto &commit=echoes.back();
        check(commit.type==Commit && replayGame.act(commit.cmd) && game.phase==replayGame.phase &&
              game.rng==replayGame.rng && game.queue==replayGame.queue,"replicated encounter");
        lobby->leave();
        check(!lobby->id && local==catalogVersion(),"lobby teardown and local catalog restoration");
        log<<"OK"<<endl;
        result=0;
    }catch(exception &e){
        log<<"FAIL "<<e.what()<<" "<<notice<<endl;
        if(lobby) lobby->leave();
    }
    lobby.reset();
    SteamAPI_Shutdown();
    return result;
}
