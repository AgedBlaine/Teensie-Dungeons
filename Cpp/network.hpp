#pragma once
#include <steam/steam_api.h>
#include <cstring>
#include "game.hpp"
extern bool studio;
extern float now;
enum View { Home, Choose, Build, Play, Settings, Join, Waiting };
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
enum Msg { Hello, Seats, Ready, Launch, Request, Commit, CancelReady, Shutdown };
#pragma pack(push, 1)
struct Packet {
    uint64 magic = 0x54444E4154495609ULL, version = 0;
    int type, revision = 0;
    unsigned seed = 0;
    Cmd cmd;
    BuildIds builds[4]{};
    array<uint64, 4> members{};
    array<int, 4> ready{};
};
#pragma pack(pop)
static_assert(is_trivially_copyable_v<Packet> && sizeof(Packet) <= 4096);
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
    copy["CombatRules"]="class-equipment-v1"; // Reject pre-change peers before turn simulation.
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
    array<int, 4> ready{};
    int revision = 0;
    bool owner() const { return !id || host == self; }
    int seat() const { return id ? indexOf(members, self) : 3; }
    bool controls(int i, uint64 who) const {
        return valid(members, i) && (!id || (members[i] ? members[i] == who : who == host));
    }
    bool mine(int i) const { return controls(i, self); }
    bool allRested() const {
        if(!id) return game.resting[seat()];
        for(int i=0;i<4;++i) if(members[i] && !game.resting[i]) return false;
        return true;
    }
    bool authorized(Cmd c, uint64 who) const {
        if(c.op==RestVote) return valid(members,c.k)&&members[c.k]==who;
        if(c.op==Next && game.phase==Camp && !allRested()) return false;
        if(c.op==CampUse) return controls(c.k,who);
        if(c.op==Give) return c.k==4 ? (c.j==4 || controls(c.j,who)) : controls(c.k,who);
        if (c.op == PickPath || c.op == Next || c.op == EnemyTick || c.op == RollTurn)
            return ownerId(who);
        if (c.op == Vote)
            return valid(members, c.k) && members[c.k] == who;
        if (c.op == Buy || c.op == Sell || c.op == Move || c.op == BreakBank || c.op == Stew)
            return controls(c.k, who);
        return game.phase == Battle && controls(game.actor, who);
    }
    bool ownerId(uint64 who) const { return who == host; }
    // In-memory transport used only by the offline replication tests.
    function<bool(const Packet &)> testSend;
    bool send(Packet p) {
        p.version = version;
        p.revision = revision;
        if (testSend)
            return testSend(p);
        return SteamMatchmaking()->SendLobbyChatMsg(id, &p, sizeof(p));
    }
    void leave(string reason = "") {
        if (id) {
            if (owner())
                send(Packet{.type = Shutdown});
            if (steam)
                SteamMatchmaking()->LeaveLobby(id);
        }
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
        p.members = members;
        p.ready = ready;
        for (int i = 0; i < 4; i++)
            if (ready[i])
                p.builds[i].pack(game.u[i].kit);
        send(p);
    }
    void submit(bool done) {
        Packet p{.type = done ? Ready : CancelReady};
        if (done)
            p.builds[0].pack(game.u[seat()].kit);
        if (send(p))
            view = done ? Waiting : Build;
        else toast("Steam could not send your choices. Try again.");
    }
    void start() {
        Packet p{.type = Launch};
        p.seed = random_device{}();
        for (int i = 0; i < 4; i++) {
            if (!game.u[i].kit.ok() || (!mine(i) && !ready[i])) {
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
    bool action(Cmd c) {
        if (!id)
            return game.act(c);
        if (!authorized(c, self))
            return false;
        if (!owner()) {
            auto preview = game;
            if (!preview.act(c))
                return false;
            return send(Packet{.type = Request, .cmd = c});
        }
        return commit(c);
    }
    bool commit(Cmd c) {
        auto next = game;
        if (!next.act(c))
            return false;
        if (!send(Packet{.type = Commit, .cmd = c}))
            return false;
        ++revision;
        game = move(next);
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
                            members[a] = sender;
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
            if (game.phase == Draft && (p.type == Ready || p.type == CancelReady)) {
                if (p.type == Ready) {
                    Kit k = p.builds[0].kit();
                    if (!k.ok())
                        return;
                    game.u[i].kit = k;
                }
                ready[i] = p.type == Ready;
                roster();
            }
            if (p.type == Request && game.phase != Draft && p.revision == revision &&
                authorized(p.cmd, sender))
                commit(p.cmd);
            return;
        }
        if (sender != host)
            return;
        if (p.type == Shutdown) {
            leave("The host closed the room");
            return;
        }
        if (p.type == Seats) {
            if(p.members[3]!=host) return;
            bool first = seat() < 0;
            members = p.members;
            ready = p.ready;
            if(game.phase!=Draft) return;
            if (seat() < 0)
                return;
            for (int i = 0; i < 4; i++)
                if (i != seat() && ready[i] && p.builds[i].kit().ok())
                    game.u[i].kit = p.builds[i].kit();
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
            if (p.revision != revision || !game.act(p.cmd)) {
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
        if(!mm->SetLobbyData(id,"teensie_build","3")){
            leave("Steam could not configure the lobby");
            return;
        }
        view = Choose;
    } else if (host == self || string(mm->GetLobbyData(id, "teensie_build")) != "3")
        leave("Not a Teensie Dungeons lobby");
    else if (!send(Packet{.type = Hello}))
        leave("Steam connection failed");
    creating = false;
}
void Lobby::message(LobbyChatMsg_t *e) {
    if (!id || e->m_ulSteamIDLobby != id)
        return;
    Packet p{};
    CSteamID sender;
    EChatEntryType type;
    char buf[4096];
    int n = SteamMatchmaking()->GetLobbyChatEntry(id, e->m_iChatID, &sender, buf, sizeof(buf), &type);
    if (n != sizeof(p) || type != k_EChatEntryTypeChatMsg || sender.ConvertToUint64() != e->m_ulSteamIDUser ||
        !present(e->m_ulSteamIDUser))
        return;
    memcpy(&p, buf, sizeof(p));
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
