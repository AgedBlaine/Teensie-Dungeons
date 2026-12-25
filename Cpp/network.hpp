#pragma once
#include <steam/steam_api.h>
#include <steam/isteamnetworkingmessages.h>
constexpr int pointerChannel=0x5444;
#include <cstring>
#include "game.hpp"
extern bool studio;
extern float now;
enum View { Home, Choose, Build, Play, Settings, Join, Waiting, LocalJoin };
View view = Home;
Game game;
int editing = 3;
string notice;
double until = 0;
void toast(string s) {
    notice = s;
    until = now + 3;
}
struct BuildIds {
    int animal = 0, a = 0, b = 0, c = 0, d = 0;
    void pack(Kit const &k) {
        animal = k.animal;
        a = k.skills[0];
        b = k.skills[1];
        c = k.items[0];
        d = k.items[1];
    }
    Kit kit() const { return {animal, {a, b}, {c, d}}; }
};
enum Msg { Hello, Seats, Ready, Launch, Request, Commit, CancelReady, Shutdown, PreviewKit, AssignHero };

struct Packet {
    uint64 magic = 0x54444E415449560CULL, version = 0;
    int type, revision = 0;
    unsigned seed = 0;
    Cmd cmd;
    BuildIds builds[4]{};
    array<uint64, 4> members{};
    array<int,4> assignment{0,1,2,3};
    array<int, 4> ready{};
    vector<Cmd> placements;
};
#include "wire.hpp"
uint64 catalogVersion() {
    J copy = dataSet;
    copy.erase("Labels");
    // Local sound assignments have no effect on replicated actions.
    auto stripSound = [](auto &&self, J &node) -> void {
        if (node.is_object() && node.contains("Rule"))
            node.erase("Sound");
        if (node.is_structured())
            for (auto &v : node)
                self(self, v);
    };
    stripSound(stripSound, copy);
    copy["CombatRules"]="catalog-techniques-v4"; // Reject pre-change peers before turn simulation.
    uint64 hash = 1469598103934665603ULL;
    for (unsigned char c : copy.dump())
        hash = (hash ^ c) * 1099511628211ULL;
    return hash;
}
struct Lobby {
    float connectingUntil = 0;
    optional<J> offlineCatalog;
    // The private smoke test observes our own Steam callbacks before the
    // normal sender check discards local echoes.
    function<void(const Packet&)> onEcho;
    bool steam = false, creating = false;
    uint64 id = 0, host = 0, self = 0, pending = 0, version = 0;
    array<uint64, 4> members{};
    array<int,4> assignment{0,1,2,3};
    array<int, 4> ready{};
    int revision = 0;
    // Offline players use the same descending seat numbers as Steam. Never
    // put synthetic users into the Steam roster or the packet transport.
    int couch=0, activeSeat=3;
    bool multiplayer() const {return couch || id;}
    bool occupied(int n) const {return couch ? n>=4-couch && n<4 : id ? members[n]!=0 : n==3;}
    void localGame(int count){
        solo();
        couch=clamp(count,1,4);
        activeSeat=3;
        for(int i=0;i<4;++i)assignment[3-i]=3-i%couch;
    }
    bool owner() const { return !id || host == self; }
    int seat() const { return couch ? activeSeat : id ? indexOf(members, self) : 3; }
    int controller(int i) const {return occupied(assignment[i])?assignment[i]:3;}
    bool controls(int i, uint64 who) const {
        return valid(members, i) && (!id || (id ? members[controller(i)]==who : true));
    }
    bool mine(int i) const { return couch ? valid(assignment,i) && controller(i)==activeSeat : controls(i, self); }
    bool allRested() const {
        if(!multiplayer()) return game.resting[seat()];
        for(int i=0;i<4;++i) if(occupied(i) && !game.resting[i]) return false;
        return true;
    }
    bool forgeReady()const{
        for(int j=0;j<4;j++)if(occupied(j) && !game.forged[j])return false;
        return true;
    }
    bool authorized(Cmd c, uint64 who) const {
        if(c.op==Next && game.phase==Forge && !forgeReady())return false;
        if(c.op==Engrave)return valid(members,c.k) && members[c.k]==who && (c.i==-1 || controls(c.j,who));
        if(c.op==RestVote) return valid(members,c.k)&&members[c.k]==who;
        if(c.op==Next && game.phase==Camp && !allRested()) return false;
        if(c.op==CampUse || c.op==Give) return indexOf(members,who)>=0;
        if (c.op == PickPath || c.op == Next || c.op == EnemyTick || c.op == RollTurn)
            return ownerId(who);
        if (c.op == Vote)
            return valid(members, c.k) && members[c.k] == who;
        if (c.op == Buy || c.op == Sell || c.op == Move || c.op == BreakBank || c.op == Stew)
            return indexOf(members,who)>=0;
        return game.phase == Battle && controls(game.actor, who);
    }
    bool ownerId(uint64 who) const { return who == host; }
    // In-memory transport used only by the offline replication tests.
    function<bool(const Packet &)> testSend;
    bool send(Packet p) {
        p.version = version;
        p.revision = revision;
        auto bytes=wire::encode(p);
        if(bytes.empty())return false;
        if(testSend){
            Packet decoded{};
            return wire::decode(bytes.data(),int(bytes.size()),decoded) && testSend(decoded);
        }
        return SteamMatchmaking()->SendLobbyChatMsg(id,bytes.data(),int(bytes.size()));
    }
    STEAM_CALLBACK(Lobby, pointerRequest, SteamNetworkingMessagesSessionRequest_t);
    void leave(string reason = "") {
        if(steam && id) for(auto peer:members)if(peer && peer!=self){
            SteamNetworkingIdentity remote{};remote.SetSteamID64(peer);
            SteamNetworkingMessages()->CloseChannelWithUser(remote,pointerChannel);
        }
        if (id) {
            if (owner())
                send(Packet{.type = Shutdown});
            if (steam)
                SteamMatchmaking()->LeaveLobby(id);
        }
        couch=0;activeSeat=3;
        assignment={0,1,2,3};
        members = {};
        ready = {};
        id = host = pending = 0;
        revision = 0;
        creating = false;
        connectingUntil = 0;
        if(offlineCatalog){
            dataSet=move(*offlineCatalog);
            offlineCatalog.reset();
        }
        view = Home;
        if (!reason.empty())
            toast(reason);
    }
    void solo() {
        game = Game{};
        editing = 3;
        view = Choose;
    }
    void open(bool create, uint64 code = 0, bool privateTest=false) {
        if(id || creating || pending) return;
        if (!steam || studio) {
            toast("Open Steam and restart to play online");
            return;
        }
        if (!create && (!CSteamID(code).IsLobby() || !CSteamID(code).IsValid())) {
            toast("Invalid lobby ID");
            return;
        }
        if(!SteamUser()->BLoggedOn()){
            toast("Sign in to Steam to play online");
            return;
        }
        offlineCatalog=move(dataSet);
        dataSet=releaseCatalog;
        version = catalogVersion();
        creating = create;
        pending = code;
        self = SteamUser()->GetSteamID().ConvertToUint64();
        view = Waiting;
        connectingUntil = now + 25;
        auto call=create ? SteamMatchmaking()->CreateLobby(privateTest?k_ELobbyTypePrivate:k_ELobbyTypeFriendsOnly,4)
                         : SteamMatchmaking()->JoinLobby(code);
        if(call==k_uAPICallInvalid) leave("Steam connection failed");
    }
    bool present(uint64 sender) {
        auto mm = SteamMatchmaking();
        for (int i = 0; i < mm->GetNumLobbyMembers(id); i++)
            if (mm->GetLobbyMemberByIndex(id, i).ConvertToUint64() == sender)
                return true;
        return false;
    }
    void roster() {
        Packet p{.type = Seats};
        p.members = members; p.assignment=assignment;
        p.ready = ready;
        for (int i = 0; i < 4; i++)
            if (game.phase==Draft)
                p.builds[i].pack(game.u[i].kit);
        send(p);
    }
    bool previewOK(const Kit &k){
        if(!valid(dataSet["Classes"],k.animal))return false;
        for(int v:k.skills)if(v!=-1 && !has(cls(k.animal)["Innates"],v))return false;
        for(int v:k.items)if(v!=-1 && !has(cls(k.animal)["Gear"],v))return false;
        return true;
    }
    void refreshEditing(){
        if(mine(editing))return;
        for(int j=3;j>=0;--j)if(mine(j)){editing=j;return;}
    }
    void assign(int hero,int player){
        if(couch){if(valid(assignment,hero)&&occupied(player))assignment[hero]=player;return;}
        if(!valid(members,hero)||!valid(members,player)||!members[player])return;
        if(!owner()){Packet p{.type=AssignHero};p.cmd.i=hero;p.cmd.k=player;send(p);return;}
        assignment[hero]=player;ready[hero]=0;refreshEditing();roster();
    }
    void preview(int hero){
        if(!id||!mine(hero))return;
        ready[hero]=0;
        Packet p{.type=PreviewKit};p.cmd.i=hero;p.builds[hero].pack(game.u[hero].kit);send(p);
    }
    void submit(bool done) {
        Packet p{.type = done ? Ready : CancelReady};
        for(int j=0;j<4;j++)if(mine(j)){
            if(done && !game.u[j].kit.ok()){toast("Finish all your heroes");return;}
            p.builds[j].pack(game.u[j].kit);
        }
        if(send(p))view=done?Waiting:Build;
    }
    void start() {
        Packet p{.type = Launch};
        p.seed = random_device{}();
        for (int i = 0; i < 4; i++) {
            if (!game.u[i].kit.ok() || (id && !mine(i) && !ready[i])) {
                toast("Waiting for all four builds");
                return;
            }
            p.builds[i].pack(game.u[i].kit);
        }
        if (id) {
            if (!owner()) return;
            if (!send(p)){
                toast("Steam could not start the run. Try again.");
                return;
            }
            if (steam)
                SteamMatchmaking()->SetLobbyJoinable(id, false);
        }
        game.begin(p.seed);
        view = Play;
    }
    // Player slot choices are local until an action actually depends on them.
    static bool needsSlots(int op){return op==Cast || op==Reroll || op==Use;}
    static bool replay(Game &g,const Packet &p){
        if(p.cmd.op==Slot || p.cmd.op==Undo)return false;
        if(needsSlots(p.cmd.op)){
            if(g.phase!=Battle)return false;
            g.slots.clear();g.target=g.first=-1;
            for(auto c:p.placements)
                if(c.op!=Slot || !g.command(c))return false;
            if(p.cmd.op==Cast && p.cmd.amount){
                if(g.target<0 || p.cmd.amount<1 || p.cmd.amount>4 ||
                   !hasOperation(g.activeTech(g.target),"Swap Allies") ||
                   !g.command({Cast,p.cmd.amount-1}))return false;
            }
        }
        return g.act(p.cmd) && !(p.cmd.op==Cast && g.first>=0);
    }
    bool action(Cmd c) {
        if(couch){
            if(game.phase==Battle && c.op!=RollTurn && !mine(game.actor))return false;
            if((c.op==RestVote || c.op==Vote || c.op==Engrave) && c.k!=activeSeat)return false;
            if(c.op==Engrave && c.i!=-1 && !mine(c.j))return false;
            if(c.op==PickPath && activeSeat!=3)return false;
            if(c.op==Next && game.phase==Camp && !allRested())return false;
        }
        if(c.op==Engrave){
            if(!multiplayer() && c.k!=3)return false;
            c.x=game.floor;c.y=game.leg;
        }
        if(c.op==Next && game.phase==Forge && !forgeReady())return false;
        if(c.op==Slot){
            if((id && !authorized(c,self)) || !game.command(c))return false;
            if(game.target<0)return true;
            const auto &t=game.activeTech(game.target);
            if(givesDie(t)||hasOperation(t,"Swap")||hasOperation(t,"Swap Allies"))return true;
            for(auto &e:t.at("Effects"))
                if(e["Target"]=="Target" || e["Target"]=="Others")return true;
            // Area effects expand in apply(). Supply a legal anchor for normal cast validation.
            int anchor=game.actor;
            if(!game.validTarget(anchor)){
                anchor=-1;
                for(int id:game.foes)if(game.validTarget(id)){anchor=id;break;}
            }
            if(anchor>=0 && action({Cast,anchor}))return true;
            game.command({Undo,c.i});
            return false;
        }
        if(!id)return game.act(c);
        if(!authorized(c,self))return false;
        if(c.op==Undo)return game.command(c);
        if(c.op==Cast){
            if(game.target<0)return false;
            if(game.first<0 && hasOperation(game.activeTech(game.target),"Swap Allies"))return game.command(c);
            c.amount=game.first+1;
        }
        Packet p{.type=Request,.cmd=c};
        if(needsSlots(c.op)){
            // Rebuild partial assignments first. Completing a row enters targeting.
            for(int pass=0;pass<2;++pass)for(auto &[key,row]:game.slots)
                if((game.target==key)==bool(pass))
                    for(int j=0;j<int(row.size());++j)
                        if(row[j]>=0)p.placements.push_back({Slot,row[j],key,j});
        }
        if(owner())return commit(p);
        if(c.op!=End){
            auto preview=game;
            if(!preview.act(c))return false;
        }
        return send(p);
    }
    bool commit(Packet p) {
        auto next=game;
        if(!replay(next,p))return false;
        p.type=Commit;
        if(!send(p))return false;
        ++revision;
        game=move(next);
        return true;
    }
    void receive(const Packet &p, uint64 sender) {
        if (sender == self || p.magic != Packet{}.magic)
            return;
        if (p.version != version) {
            if (owner() && p.type == Hello)
                roster();
            if (sender == host)
                leave("Game data mismatch • use the same release");
            return;
        }
        if (owner()) {
            int i = indexOf(members, sender);
            if (p.type == Hello && game.phase == Draft) {
                if (i < 0) {
                    for (int a = 2; a >= 0; a--)
                        if (!members[a]) {
                            members[a] = sender; assignment[a]=a;
                            ready[a] = 0;
                            if (editing == a)
                                editing = 3;
                            break;
                        }
                }
                roster();
                return;
            }
            if (i < 0)
                return;
            if(p.type==AssignHero){assign(p.cmd.i,p.cmd.k);return;}
            if(game.phase==Draft && p.type==PreviewKit && controls(p.cmd.i,sender)){
                int j=p.cmd.i;auto k=p.builds[j].kit();
                if(previewOK(k)){game.u[j].kit=k;ready[j]=0;send(p);}
                return;
            }
            if(game.phase==Draft && (p.type==Ready || p.type==CancelReady)){
                for(int j=0;j<4;j++)if(controls(j,sender)){
                    auto k=p.builds[j].kit();
                    if(p.type==Ready && !k.ok())return;
                    if(p.type==Ready)game.u[j].kit=k;
                    ready[j]=p.type==Ready;
                }
                roster();
            }
            // Distinct players can commit forge choices at the same time.
            bool sameForge=p.cmd.op==Engrave && game.phase==Forge && p.cmd.x==game.floor && p.cmd.y==game.leg;
            if (p.type == Request && game.phase != Draft && (p.revision == revision || sameForge) &&
                authorized(p.cmd, sender))
                commit(p);
            return;
        }
        if (sender != host)
            return;
        if (p.type == Shutdown) {
            leave("The host closed the room");
            return;
        }
        if(p.type==PreviewKit && game.phase==Draft && valid(members,p.cmd.i)){
            int j=p.cmd.i;
            ready[j]=0;
            if(!mine(j) && previewOK(p.builds[j].kit())) game.u[j].kit=p.builds[j].kit();
            return;
        }
        if (p.type == Seats) {
            if(p.members[3]!=host) return;
            bool first = seat() < 0;
            for(int v:p.assignment)if(!valid(members,v))return;
            auto old=assignment;
            members=p.members;assignment=p.assignment;ready=p.ready;
            if(game.phase!=Draft || seat()<0)return;
            for(int j=0;j<4;j++){
                bool acquired=mine(j) && old[j]!=assignment[j];
                if((first||!mine(j)||acquired) && previewOK(p.builds[j].kit()))game.u[j].kit=p.builds[j].kit();
                if(acquired && view==Waiting)view=Build;
            }
            refreshEditing();
            if (first) {
                connectingUntil = 0;
                editing = seat();
                view = Choose;
            }
            return;
        }
        if (p.type == Launch && game.phase == Draft && seat() >= 0) {
            for (int i = 0; i < 4; i++) {
                auto k = p.builds[i].kit();
                if (!k.ok()) {
                    leave("Invalid party");
                    return;
                }
                game.u[i].kit = k;
            }
            game.begin(p.seed);
            view = Play;
            return;
        }
        if (p.type == Commit && game.phase != Draft) {
            if (p.revision != revision || !replay(game,p)) {
                leave("Party lost synchronization");
                return;
            }
            revision++;
        }
    }
    STEAM_CALLBACK(Lobby, entered, LobbyEnter_t);
    STEAM_CALLBACK(Lobby, message, LobbyChatMsg_t);
    STEAM_CALLBACK(Lobby, changed, LobbyChatUpdate_t);
    STEAM_CALLBACK(Lobby, invited, GameLobbyJoinRequested_t);
    STEAM_CALLBACK(Lobby, created, LobbyCreated_t);
};
void Lobby::created(LobbyCreated_t *e) {
    if (creating && e->m_eResult != k_EResultOK)
        leave("Steam could not create a lobby");
}
void Lobby::pointerRequest(SteamNetworkingMessagesSessionRequest_t *e){
    auto peer=e->m_identityRemote.GetSteamID64();
    if(steam && id && peer && peer!=self && indexOf(members,peer)>=0 && present(peer))
        SteamNetworkingMessages()->AcceptSessionWithUser(e->m_identityRemote);
}
void Lobby::entered(LobbyEnter_t *e) {
    auto mm = SteamMatchmaking();
    uint64 room = e->m_ulSteamIDLobby;
    if (!creating && room != pending) {
        if (room != id)
            mm->LeaveLobby(room);
        return;
    }
    if (e->m_EChatRoomEnterResponse != k_EChatRoomEnterResponseSuccess) {
        leave("Cannot join this Steam lobby");
        return;
    }
    id = room;
    host = mm->GetLobbyOwner(room).ConvertToUint64();
    game = Game{};
    pending = 0;
    editing = 3;
    if (creating && host == self) {
        connectingUntil = 0;
        members[3] = self;
        if(!mm->SetLobbyData(id,"teensie_build","7")){
            leave("Steam could not configure the lobby");
            return;
        }
        view = Choose;
    } else if (host == self || string(mm->GetLobbyData(id, "teensie_build")) != "7")
        leave("Not a Teensie Dungeons lobby");
    else if (!send(Packet{.type = Hello}))
        leave("Steam connection failed");
    creating = false;
}
void Lobby::message(LobbyChatMsg_t *e) {
    if (!id || e->m_ulSteamIDLobby != id)
        return;
    if(!onEcho && e->m_ulSteamIDUser==self)return;
    if(!owner() && e->m_ulSteamIDUser!=host && e->m_ulSteamIDUser!=self)return;
    Packet p{};
    CSteamID sender;
    EChatEntryType type;
    char buf[4096];
    int n = SteamMatchmaking()->GetLobbyChatEntry(id, e->m_iChatID, &sender, buf, sizeof(buf), &type);
    if (n<=0 || n>sizeof(buf) || type != k_EChatEntryTypeChatMsg || sender.ConvertToUint64() != e->m_ulSteamIDUser ||
        !present(e->m_ulSteamIDUser))
        return;
    if(!wire::decode(buf,n,p))return;
    if(onEcho && e->m_ulSteamIDUser==self) onEcho(p);
    receive(p, e->m_ulSteamIDUser);
}
void Lobby::changed(LobbyChatUpdate_t *e) {
    if (!id || e->m_ulSteamIDLobby != id)
        return;
    if (!present(host) || SteamMatchmaking()->GetLobbyOwner(id).ConvertToUint64() != host) {
        leave("The host left the room");
        return;
    }
    if (owner()) {
        for (int i = 0; i < 3; i++)
            if (members[i] && !present(members[i])) {
                for(int j=0;j<4;j++)if(assignment[j]==i){assignment[j]=3;ready[j]=0;}
                members[i] = 0;
                ready[i] = 0;
            }
        roster();
    }
}
void Lobby::invited(GameLobbyJoinRequested_t *e) {
    if (view == Home && !studio)
        open(false, e->m_steamIDLobby.ConvertToUint64());
    else
        toast("Return to the main menu to join");
}
unique_ptr<Lobby> lobby;
