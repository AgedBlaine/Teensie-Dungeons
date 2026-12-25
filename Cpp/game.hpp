#pragma once
#include "physics.hpp"
#include "json.hpp"
#include <fstream>
#include <filesystem>
#include <map>
#include <string>
#include <set>
#include <functional>
#include <sstream>
#include <optional>
#include <numeric>
using J = nlohmann::json;
using VI = vector<int>;
using VS = vector<string>;
namespace fs = std::filesystem;
J dataSet, defaults, releaseCatalog;
J &cls(int i) { return dataSet.at("Classes").at(i); }
// Rear to front, using class IDs rather than positions in the editable roster.
using PartyLineup = array<int,4>;
constexpr PartyLineup originalParty{7,9,4,0};
PartyLineup startingParty(){
    auto it=dataSet.find("StartingParty");
    if(it==dataSet.end() || !it->is_array() || it->size()!=originalParty.size())return originalParty;
    PartyLineup lineup{};
    for(int i=0;i<lineup.size();++i){
        const auto &id=it->at(i);
        if(!id.is_number_integer() || id<0 || id>=dataSet.at("Classes").size())return originalParty;
        lineup[i]=id.get<int>();
    }
    return lineup;
}
constexpr int heroSpriteCount=30;
constexpr int coinBase=100000;
constexpr int goldStackLimit=30;
bool coin(int id) { return id>=coinBase && id<coinBase+25; }
constexpr int chestBase=200000;
int gearId(int id){return id>=chestBase ? (id-chestBase)%coinBase : id;}
// Reserve the old ID so saved Studio references never shift.
constexpr int retiredSword=5;
J &gear(int i) {
    i=gearId(i);
    static J money={{"name","Gold"},{"art",9},{"Skill",nullptr},{"Use",J::array()},
        {"w",1},{"h",1},{"Bank",false},{"Price",0},{"desc","Stacks up to "+to_string(goldStackLimit)+"."}};
    return coin(i) ? money : dataSet.at("Gear").at(i);
}
J &skill(int i) { return dataSet.at("Skills").at(i); }
J &monster(int i) { return dataSet.at("Monsters").at(i); }
J &dungeon() { return dataSet.at("Dungeon").at(0); }
string str(int n) { return to_string(n); }
string txt(const J &obj, string k = "Name") { return obj.at(k).get<string>(); }
template <class T> bool valid(const T &list, int i) { return i >= 0 && i < (int)list.size(); }
template <class T, class A> int indexOf(const T &l, A v) {
    auto it = find(l.begin(), l.end(), v);
    return it == l.end() ? -1 : int(distance(l.begin(), it));
}
template <class T, class A> bool has(const T &l, A v) { return indexOf(l, v) >= 0; }
const VS combatPools = {"Slash", "Pierce", "Bludgeon", "Armor block", "Armor break", "Heal"};
string attackSound(const J &tech) {
    static const VS cuts = {"Slash",    "Helm Splitter", "Rend",         "Cleave",
                            "Axe Chop", "Quick Cut",     "Cull the Weak"};
    static const VS points = {"Steady Shot", "Thrust",        "Stab",       "Backstab",
                              "Toxic Dart",  "Serrated Shot", "Venom Shot", "Wolf Fang",
                              "Bite",        "Sneak Attack",  "Ricochet"};
    static const VS blows = {"Kick",      "Flying Kick", "Shield Bash",     "Shield Jab",
                             "Crush",     "Bash",        "Royal Smash",     "Crown Strike",
                             "Iron Fist", "Shove",       "Stunning Strike", "Flurry of Blows",
                             "Smite"};
    auto name = txt(tech);
    if (has(cuts, name))
        return "Slash";
    if (has(points, name))
        return "Pierce";
    if (has(blows, name))
        return "Bludgeon";
    for (auto &e : tech.at("Effects"))
        if (e.at("Kind") == "Pierce")
            return "Pierce";
    return "Hit";
}
VS split(string s, char sep) {
    VS r;
    istringstream in(s);
    while (getline(in, s, sep))
        r.push_back(s);
    return r;
}
bool matches(int v, string rule) {
    return v > 0 && ((rule=="3-" && v<=3) || rule == "Any" || rule == "Double" || rule == str(v) || (rule == "4+" && v >= 4) ||
                     (rule == "Odd" && v % 2) || (rule == "Even" && !(v % 2)));
}
const VS conditions = {"Stun", "Chilly", "Poison", "Bleed", "Enfeeble", "Empower", "Wither", "Burn"};
// Ordered groups drive both the Studio picker and the accepted effect names.
const vector<pair<string,VS>> effectGroupsMenu={
    {"Offensive",{"Damage","Multi Hit","Pierce","Break Defense","Sneak Attack","Combo"}},
    {"Defensive",{"Armor","Ward","Quills","Hide"}},
    {"Support",{"Heal","Purge","Share Skill"}},
    {"Movement",{"Advance","Retreat","Swap","Swap Allies","Push","Pull","Switch Ranks"}},
    {"Dice",{"Unlock","Golden Six","Give Reroll","Give","Reroll and Give","Refund and Reroll",
             "Flip Refund","Mirror Refund","Increment Refund","Decrement Refund"}},
    {"Conditions",{"Stun","Chilly","Shame","Enfeeble","Empower","Wither","Poison","Bleed","Burn"}},
    {"Resources",{"Lose Health","Gold","Midas"}},
    {"Summons and forms",{"Summon","Revert"}}
};
const VS effects=[]{
    VS all;
    for(auto &[group,names]:effectGroupsMenu) all.insert(all.end(),names.begin(),names.end());
    return all;
}();
bool refundsDice(const string &name){return name=="Refund and Reroll" || name.ends_with(" Refund");}
bool potionDiceEffect(const string &name){return name=="Golden Six" || name=="Midas";}
const VS targets = {"Target", "Self", "Allies", "Enemies", "Others"},
         rules = {"Any", "Odd", "Even", "4+", "3-", "1", "2", "3", "4", "5", "6"};
int consumableSide(const J &effects) {
    for(auto &e:effects) if(e["Target"]=="Target" || e["Target"]=="Others") {
        auto kind=txt(e,"Kind");
        return has(VS{"Heal","Armor","Ward","Unlock","Give Reroll","Purge","Empower","Summon","Quills"},kind)?1:2;
    }
    return 0;
}
struct Kit {
    int animal = 0;
    VI skills, items;
    void choose(int i) {
        animal = i;
        skills = cls(i)["Innates"].get<VI>();
        items = cls(i)["Gear"].get<VI>();
        skills.resize(2);
        items.resize(2);
    }
    bool space() const {
        if(items.size()!=2 || !valid(dataSet["Gear"],items[0]) || !valid(dataSet["Gear"],items[1])) return true;
        int width=0;
        for(int id:items) {
            auto &g=gear(id);
            if(g.value("LargerPack",false)) return true;
            width+=min(g.value("w",1),g.value("h",1));
            if(g["w"]>3 || g["h"]>3) return false;
        }
        return width<=3;
    }
    bool ok() const {
        if (!valid(dataSet["Classes"], animal))
            return false;
        auto allowed = [&](auto &ids, string key) {
            return ids.size() == 2 && ids[0] != ids[1] && has(cls(animal)[key], ids[0]) &&
                   has(cls(animal)[key], ids[1]);
        };
        return space() && allowed(skills, "Innates") && allowed(items, "Gear");
    }
    int stat(string key) const {
        int n = cls(animal).value(key, 0);
        for (int id : items)
            if (id >= 0)
                n += gear(id).value(key, 0) + (key=="Dice" && gear(id).value("Trait","")=="Pearl");
        return key == "Dice" ? clamp(n, 1, 10) : n;
    }
};
struct Piece {
    int id, x = 0, y = 0, r = 0, stored = 0;
    bool worn() const { return gear(id).value("LargerPack", false); }
    int w() const { return gear(id)[r % 2 ? "h" : "w"]; }
    int h() const { return gear(id)[r % 2 ? "w" : "h"]; }
};
struct Unit {
    Kit kit;
    int kind = -1, hp = 0, maximum = 0, armor = 0, init = 0, extra = 0, cover = 0, pet = 0,
        owner = -1;
    int form=-1, baseHp=0, baseMax=0, baseArmor=0, ward=0, quills=0;
    bool revertNextTurn=false;
    bool hidden=false, shame=false;
    struct Relics {
        bool rage=false, prism=false, fired=false, transformed=false, sealed=false;
        int drops=0, encoreRound=-1, windRound=-1, briarRound=-1, inkRound=-1;
        bool eclipse=false, buckled=false;
    } relics;
    int pendingFlasks=0;
    bool hasTrait(const char *trait) const {
        for(auto &p:bag){
            auto &g=gear(p.id);
            if(g.contains("Trait") && g["Trait"]==trait) return true;
        }
        return false;
    }
    void purge(int strength) {
        for(int i=0;i<status.size();++i)
            if(i!=5) status[i]=max(0,status[i]-max(0,strength));
    }
    void revert(){
        if(form<0) return;
        form=-1;revertNextTurn=false;hp=baseHp;maximum=baseMax;armor=baseArmor;clearWard();
    }
    bool attacked = false;
    struct Loan { int value, lender, animal, form; };
    vector<Loan> incoming;
    // Keep grants in application order so Break consumes the oldest first.
    vector<pair<int,int>> wards;
    void clearWard(){wards.clear();ward=0;}
    void grantWard(int source,int amount){
        if(amount<=0)return;
        ward+=amount;
        if(!wards.empty() && wards.back().first==source)wards.back().second+=amount;
        else wards.emplace_back(source,amount);
    }
    void expireWard(int source){
        for(auto [id,n]:wards)if(id==source)ward-=n;
        erase_if(wards,[&](auto &grant){return grant.first==source;});
    }
    int giftedEmpower=0;
    array<int, 8> status{};
    vector<Piece> bag;
    map<int, VI> locks;
    string name() const { return txt(kind < 0 ? cls(kit.animal) : monster(kind)); }
    int item(int id) const {
        for (int i = 0; i < bag.size(); ++i)
            if (bag[i].id == id)
                return i;
        return -1;
    }
    bool stash=false;
    int size() const {
        if(stash) return 5;
        for (auto p : bag)
            if (p.worn())
                return 4;
        return 3;
    }
    int sum(string key) const {
        int n = 0;
        for (auto p : bag)
            n += gear(p.id).value(key, 0);
        return n;
    }
    bool fits(Piece p, int n = 0) const {
        if (p.worn())
            return p.x == -1 && p.y == -1;
        if (!n)
            n = size();
        if (p.r < 0 || p.r > 3 || p.x < 0 || p.y < 0 || p.x > n - p.w() || p.y > n - p.h())
            return false;
        for (auto a : bag)
            if (!a.worn() && p.id != a.id && p.x < a.x + a.w() && p.y < a.y + a.h() && a.x < p.x + p.w() &&
                a.y < p.y + p.h())
                return false;
        return true;
    }
    optional<Piece> fit(int id) const {
        if (item(id) >= 0)
            return {};
        if (gear(id).value("LargerPack", false))
            return Piece{id, -1, -1};
        int n = size(), r = gear(id)["w"] > gear(id)["h"];
        for (int rot : {r, 1 - r})
            for (int j = 0; j < n * n; j++) {
                Piece p{id, j % n, j / n, rot};
                if (fits(p))
                    return p;
            }
        return {};
    }
    void packFlasks(){
        if(!pendingFlasks) return;
        for(int id=0;id<dataSet["Gear"].size();id++){
            if(!gear(id).value("EmptyFlask",false)) continue;
            if(item(id)<0){
                auto slot=fit(id);
                if(!slot) return; // Hold the empties until a square opens.
                bag.push_back(*slot);
            }
            bag[item(id)].stored+=exchange(pendingFlasks,0);
            return;
        }
    }
    int funds() const {
        int n=0;
        for(auto p:bag) if(coin(p.id)) n+=p.stored;
        return n;
    }
    int newPile() const {
        for(int id=coinBase;coin(id);++id) if(item(id)<0) return id;
        return -1;
    }
    bool money(int delta) {
        if(delta < -funds()) return false;
        auto before=bag;
        for(auto &p:bag) if(coin(p.id)) {
            int amount=clamp(delta,-p.stored,goldStackLimit-p.stored);
            p.stored+=amount;
            delta-=amount;
        }
        erase_if(bag,[](Piece p){return coin(p.id)&&!p.stored;});
        while(delta>0) {
            int id=newPile();
            if(id<0) {bag=before;return false;}
            auto p=fit(id);
            if(!p) {bag=before;return false;}
            p->stored=min(goldStackLimit,delta);
            delta-=p->stored;
            bag.push_back(*p);
        }
        return true;
    }
    void refresh() {
        if(form>=0) return;
        int m = max(1, cls(kit.animal).value("Health", 1) + sum("Health"));
        if (hp)
            hp = clamp(hp + m - maximum, 1, m);
        maximum = m;
    }
    void heal(int n) {
        if (!status[6])
            hp = min(maximum, hp + n);
    }
    int defense() const { return armor + ward; }
    void breakDefense(int amount){
        int removed=min(ward,max(0,amount));
        ward-=removed;
        int left=removed;
        for(auto &[source,n]:wards){
            int spent=min(left,n);
            n-=spent;left-=spent;
            if(!left)break;
        }
        erase_if(wards,[](auto &grant){return grant.second==0;});
        armor=max(0,armor-max(0,amount-removed));
    }
    void damage(int n, bool pierce = false) {
        attacked = true;
        n=max(0,n);int blocked = min(cover, n);
        cover -= blocked;
        int before=hp;
        hp = max(0, hp - max(0, n - blocked - (pierce ? 0 : defense())));
        if(hp && before*2>=maximum && hp*2<maximum && hasTrait("Rage")) relics.rage=true;
        if(!pierce && n>blocked+ward && hp==before && hasTrait("Prism")) relics.prism=true;
    }
    void finish(mt19937 &rng) {
        hp = max(0, hp - status[2]);
        if(hp) status[2] = max(0, status[2] - 1);
        status[7] = 0;
        for (int i : {0, 1, 3, 4, 6})
            if (status[i] && Toss(rng()).face >= status[i])
                status[i] = 0;
    }
};
constexpr int itemBase = 2000, formBase=1800, thirdBase=30000;
constexpr int wildshapingSkill=19;
// Keep existing technique keys stable for locks, animations and network placements.
bool triple(const J &s){return s.value("ThreeTechniques",false) && s.contains("Third");}
int cardKey(int k){return k>=thirdBase ? (k-thirdBase)*2 : k>=itemBase?k:k/2*2;}
J &petDef(int i){return dataSet.at("Summons").at(i);}
bool inRange(const J &t,int rank){
    return rank>=0 && (!t.value("Melee",false)||rank<2) && (!t.value("LongRange",false)||rank>=2);
}
J &technique(int k) {
    if(k>=thirdBase)return skill(k-thirdBase).at("Third");
    if(k>=formBase && k<itemBase) return petDef((k-formBase)/2).at("Techniques").at(k%2);
    return k >= itemBase ? gear(k - itemBase).at("Skill") : skill(k / 2).at(k % 2 ? "Second" : "First");
}
bool hasEffect(const J &t, string name) {
    for (auto &e : t.at("Effects"))
        if (e.at("Kind") == name)
            return true;
    return false;
}
bool givesDie(const J &t){return hasEffect(t,"Give") || hasEffect(t,"Reroll and Give");}
bool friendly(const J &t) {
    if(givesDie(t)) return true;
    if(!t.at("Effects").empty() && all_of(t.at("Effects").begin(),t.at("Effects").end(),
        [](auto &e){return e.at("Target")=="Self";})) return true;
    if (hasEffect(t, "Swap") || hasEffect(t, "Swap Allies"))
        return true;
    string group;
    for (auto &e : t.at("Effects")) {
        string to = txt(e, "Target");
        if (to == "Target" || to == "Others")
            return t.value("Friendly", false);
        if (group.empty() && to != "Self")
            group = to;
    }
    return group.empty() ? t.value("Friendly", false) : group == "Allies";
}
enum Phase { Draft, Path, Shop, Camp, Mystery, Battle, Enemy, Won, Lost, Forge };
constexpr int merchantRoute=6, forgeRoute=7, campRoute=8;
struct PathBonuses {
    bool merchant=false, forge=false;
    explicit PathBonuses(const VI &roll){
        int odd=0;bool pair=false;
        array<int,7> seen{};
        for(int v:roll)if(v>=1 && v<=6){
            ++seen[v];
            if(v%2){++odd;pair|=seen[v]>=2;}
            else merchant|=seen[v]>=2;
        }
        forge=pair && odd>=3;
    }
};
J runeVersion(const J &base){
    if(base.contains("Runeforge"))return base.at("Runeforge");
    J t=base;
    int uses=t.value("Uses",1);
    if(uses)t["Uses"]=uses==1?2:0;
    else if(t.value("LockMask",0))t["LockMask"]=0;
    else if(t["Rule"]!="Any")t["Rule"]=txt(t,"Rule").find('&')==string::npos?"Any":"Any&Any";
    else {t["Effects"].push_back({{"Kind","Ward"},{"Target","Self"},{"Amount",1},{"Dice",false},{"Hits",2},{"BonusKind","Damage"},{"Creature",0}});t["Caption"]="";}
    return t;
}
enum Op {
    Start,
    PickPath,
    Vote,
    Next,
    Buy,
    Sell,
    Stew,
    BreakBank,
    Move,
    Use,
    Slot,
    Undo,
    Cast,
    End,
    Reroll,
    ReservedUnlock, // Old manual unlock command is never accepted.
    EnemyTick, Give, RestVote, CampUse, RollTurn, Engrave
};
struct Cmd {
    int op = -1, i = -1, k = -1, j = -1, x = 0, y = 0, r = 0, amount = 0;
};
struct Game {
    Unit chest;
    array<bool,4> resting{};
    VS combatAudio;
    // Transient presentation events. Derived on each client during command replay.
    struct Feedback {
        int id, rank, hp, blows, armor, ward, cover;
        array<int,8> status{};
        bool special=false;
    };
    vector<Feedback> feedback;
    struct Binding { int turn, actor, key; VI values; };
    vector<Binding> bindings;
    void bindDice(int key, const VI &values) {
        auto &row = hero().locks[key];
        row.insert(row.end(), values.begin(), values.end());
        bindings.push_back({turn, actor, key, values});
    }
    array<Unit, 8> u;
    array<shared_ptr<const Toss>,8> initiativeRolls{};
    bool majorFight=false;
    int spawnedCount=0;
    int funds() const { int n=0;for(int i:party)n+=u[i].funds();return n; }
    bool pay(int cost){
        if(cost>funds())return false;
        for(int i:party){int v=min(cost,u[i].funds());if(v)u[i].money(-v);cost-=v;}
        return true;
    }
    int unbaggedGold=0;
    VI party = {3, 2, 1, 0}, foes, queue, dice, paths, stock, used;
    vector<unsigned> seeds, pathSeeds;
    vector<Toss> replay;
    map<int, VI> slots;
    array<int, 4> votes = {-1, -1, -1, -1};
    int floor = 1, leg = 0, round = 0, actor = 3, target = -1, first = -1, rerolls = 0,
        enemyCard = -1, reward = 0, rollId = 0, turn = 0;
    int hit = -1, source = -1, delta = 0, impact = 0;
    Phase phase = Draft;
    bool awaitingRoll=false, newRound=false;
    // Snapshot origin at roll time. Casting Empower mid-turn cannot recolor existing dice.
    vector<Unit::Loan> loans;
    int nativeDice=0, rageIndex=-1;
    bool firstPurchase=true;
    struct TurnTraits {
        int goldenSixes=0;
        bool vaulted=false, charts=false, rivet=false, brokeLast=false, reprise=false;
        VI spentValues;
    } traits;
    int shopCost(int base) const {
        if(firstPurchase) for(int i:party)
            if(u[i].hasTrait("Velvet")) return max(1,base-3);
        return base;
    }
    void drank(int id){
        if(!gear(id).value("Potion",false)) return;
        for(int i:party) if(u[i].hasTrait("Flask Saver")) ++u[i].pendingFlasks;
    }
    bool borrowed(int i) const {return i>=nativeDice && valid(loans,i-nativeDice);}
    // Temporary dice follow loans so existing slot and lender indices stay stable.
    bool temporaryDie(int i) const {return valid(dice,i) && i>=int(dice.size())-traits.goldenSixes;}
    bool goldenDie(int i) const {return temporaryDie(i) || (i<nativeDice && i>=nativeDice-empoweredCount);}
    int empoweredCount=0;
    int giftedRoll=0;
    VI frozen;
    // Rank by die identity, independent of face value and subsequent rerolls.
    VI burnRanks;
    int burnSerial=0,burnActor=-1,burnPaid=0;
    bool burning(int i) const {
        return valid(burnRanks,i) && burnRanks[i]<u[actor].status[7];
    }
    int burnCost(const VI &row) const {
        int cost=0;
        for(int i:row) if(burning(i)) cost+=2;
        return cost;
    }
    void payBurn(const VI &row){
        int amount=burnCost(row);
        if(!amount) return;
        auto &h=u[actor];
        burnActor=actor;burnPaid=amount;++burnSerial;
        h.hp=max(0,h.hp-amount);
    }
    mt19937 rng;
    Game() {
        if (!dataSet.empty()) {
            int i = 0;
            for (int a : startingParty())
                u[i++].kit.choose(a);
        }
    }
    array<map<int,J>,4> runes;
    array<bool,4> forged{};
    bool pathChoice(int i) const {
        if(valid(paths,i))return true;
        PathBonuses b(paths);
        return (i==merchantRoute && b.merchant)||(i==forgeRoute && b.forge)||(i==campRoute && leg==2);
    }
    VI innates(int seat)const{
        VI keys;
        for(int s:u[seat].kit.skills){
            keys.push_back(2*s);keys.push_back(2*s+1);
            if(triple(skill(s)))keys.push_back(thirdBase+s);
        }
        return keys;
    }
    const J &ownedTech(int seat,int k)const{
        if(runes[seat].count(k))return runes[seat].at(k);
        return technique(k);
    }
    bool shares(int seat,int s)const{
        return hasEffect(ownedTech(seat,s*2),"Share Skill") ||
            hasEffect(ownedTech(seat,s*2+1),"Share Skill") ||
            (triple(skill(s)) && hasEffect(ownedTech(seat,thirdBase+s),"Share Skill"));
    }
    int techniqueOwner(int k,int actor)const{
        if(actor>=4 || (k>=formBase && k<thirdBase))return actor;
        int s=cardKey(k)/2;
        if(!has(u[actor].kit.skills,s))
            for(int i=0;i<4;++i)if(has(u[i].kit.skills,s) && shares(i,s))return i;
        return actor;
    }
    J &activeTech(int k,int viewer=-1){
        int seat=techniqueOwner(k,viewer<0?actor:viewer);
        if(seat<4 && runes[seat].count(k))return runes[seat].at(k);
        return technique(k);
    }
    const J &activeTech(int k)const{
        int seat=techniqueOwner(k,actor);
        return seat<4?ownedTech(seat,k):technique(k);
    }
    Unit &hero() { return u[actor]; }
    VI living(const VI &side) const {
        VI r;
        for (int id : side)
            if (u[id].hp > 0)
                r.push_back(id);
        return r;
    }
    bool frontmost(int id) const {
        for(int seat:party)if(u[seat].hp>0)return seat==id;
        return false;
    }
    VI cards(int seat) const {
        VI r;
        auto &h = u[seat];
        if(h.form>=0) return {formBase+2*h.form};
        for (int id : h.kit.skills)
            r.push_back(id * 2);
        auto ordered=h.bag;
        stable_sort(ordered.begin(),ordered.end(),[](auto a,auto b){return a.y==b.y?a.x<b.x:a.y<b.y;});
        for (auto p : ordered)
            if (!coin(p.id)) r.push_back(itemBase + p.id);
        for (int i = 0; i < 4; i++)
            if (i != seat) {
                for (int s : u[i].kit.skills)
                    if (!has(r,s*2) && shares(i,s))
                        r.push_back(s * 2);
                for (auto p : u[i].bag)
                    if (!has(r, itemBase + p.id) && !gear(p.id)["Skill"].is_null() &&
                        hasEffect(gear(p.id)["Skill"], "Share Skill"))
                        if (!coin(p.id)) r.push_back(itemBase + p.id);
            }
        return r;
    }
    int casts(int k) const { return count(used.begin(), used.end(), k); }
    bool spent(int k) const {
        int limit = activeTech(k).value("Uses", 1);
        return limit && casts(k) >= limit;
    }
    bool canUse(int k) const {
        if (actor >= 4 || k < 0 || u[actor].status[0])
            return false;
        if(k>=thirdBase)return valid(dataSet["Skills"],k-thirdBase) && triple(skill(k-thirdBase)) && has(cards(actor),cardKey(k)) && !spent(k);
        if (k >= itemBase && (!valid(dataSet["Gear"], k - itemBase) || gear(k - itemBase)["Skill"].is_null()))
            return false;
        return has(cards(actor), k < itemBase ? k / 2 * 2 : k) && !spent(k);
    }
    bool assigned(int i) const {
        for (auto &[_, row] : slots)
            if (has(row, i))
                return true;
        return false;
    }
    bool loose(int i) const { return valid(dice, i) && dice[i] > 0 && !assigned(i); }
    int front(int k) const { return indexOf(living(party), actor) < 2 ? activeTech(k).value("Front", 0) : 0; }
    bool combo(int k) const { if(k>=itemBase && k<thirdBase)return !used.empty();
        return any_of(used.begin(),used.end(),[&](int a){return a!=k && cardKey(a)==cardKey(k);}); }
    void route() {
        phase = Path;
        actor = 3;
        foes.clear();
        slots.clear();
        target = first = -1;
        dice.clear();
        votes.fill(-1);
        paths.clear();
        pathSeeds.clear();
        int count = 3;
        for (int i : party)
            count += u[i].sum("PathDice");
        for (int i = 0; i < clamp(count, 1, 6); i++) {
            pathSeeds.push_back(rng());
        }
        VI ids(pathSeeds.size());
        iota(ids.begin(),ids.end(),0);
        replay=rigid::simulate(pathSeeds,false,ids,true);
        // Keep each choice near its landing point as the dice fan out.
        stable_sort(replay.begin(), replay.end(), [](const Toss &a,const Toss &b) {
            return a.centers.back().x < b.centers.back().x;
        });
        for(const auto &t:replay) paths.push_back(t.face);
    }
    void begin(unsigned seed) {
        rng.seed(seed);
        runes={};forged={};

        for (int i : party) {
            auto &h = u[i];
            for (int id : h.kit.items)
                h.bag.push_back(h.fit(id).value());
            h.refresh();
            h.hp = h.maximum;
        }
        route();
    }
    void advance() {
        if (++leg == 6) {
            leg = 0;
            floor++;
            for (int i : party)
                u[i].heal(dungeon()["FloorHeal"]);
        }
        if (leg == 5){resting.fill(false);phase=Camp;}
        else
            route();
    }
    void shop() {
        phase = Shop;
        firstPurchase=true;
        stock.clear();
        VI equipment, food;
        for (int i = 1; i < dataSet["Gear"].size(); ++i)
            if (i != 4 && i != retiredSword && !gear(i).value("LargerPack", false) && !gear(i).value("EmptyFlask",false))
                (gear(i)["Use"].empty() ? equipment : food).push_back(i);
        shuffle(equipment.begin(), equipment.end(), rng);
        shuffle(food.begin(), food.end(), rng);
        for (int i = 0; i < 4 && i < equipment.size(); i++)
            stock.push_back(equipment[i]);
        for (int i = 0; i < 2 && i < food.size(); i++)
            stock.push_back(food[i]);
    }
    void battle(bool major) {
        feedback.clear();
        foes.clear();
        queue.clear();
        round = 0;
        unbaggedGold=0;
        majorFight=major || leg==5;
        int count=majorFight?3:1+rng()%4;
        VI formation;
        if(leg!=5 && dungeon().contains("Encounters")){
            vector<VI> options;
            for(auto &e:dungeon()["Encounters"])
                if(e["Floor"]==floor && e["Major"]==major && !e["Units"].empty()) options.push_back(e["Units"].get<VI>());
            if(!options.empty()){formation=options[rng()%options.size()];count=int(formation.size());}
        }
        VI pool;
        int boss=floor==1?3:floor==2?23:25;
        for(int k=0;k<dataSet["Monsters"].size();++k){
            if(monster(k).value("CryptBoss",false)){
                if(floor>=3)boss=k;
                continue;
            }
            if(monster(k).value("Floor",0)==min(floor,3)) pool.push_back(k);
        }
        if(leg==5)erase(pool,boss);
        if(pool.empty()) pool={0,1,2};
        spawnedCount=count;
        shuffle(pool.begin(),pool.end(),rng);
        for (int j = 0; j < count; j++) {
            int i = 4 + j;
            foes.push_back(i);
            auto &f = u[i];
            f = Unit{};
            f.kind=formation.empty()?pool[j%pool.size()]:formation[j];
            if(leg==5 && j==1) f.kind=boss;
            auto &m = monster(f.kind);
            f.hp = f.maximum =
                m.value("Health", 1) + max(0,floor - 3) * dungeon().value("FloorHealth", 4) + 8 * major;
            f.armor = m.value("Armor", 0) + major;
        }
        for (int i : party) {
            auto &h = u[i];
            h.relics={};
            h.clearWard();h.quills=0;
            h.armor = h.sum("Armor");
            h.cover = 0;
            for (auto &p : h.bag)
                if (gear(p.id).value("Bank", false))
                    p.stored += 2;
        }
        nextTurn();
    }
    bool result() {
        // Resolve after the whole action so area hits cannot pass spores to another casualty.
        for(int id:foes) if(!u[id].hp && u[id].status[2]>0){
            int poison=exchange(u[id].status[2],0);
            auto survivors=living(foes);
            if(!survivors.empty()) for(int i:party)
                if(poison && u[i].hp && u[i].hasTrait("Spores")){
                    int moved=min(poison,2);
                    u[pick(survivors)].status[2]+=moved;
                    poison-=moved;
                }
        }
        for(int i:party) if(!u[i].hp){
            u[i].revert();
            if(!u[i].hp) u[i].incoming.clear();
        }
        // A fallen caster will not receive another turn.
        for(int id=0;id<u.size();++id)if(!u[id].hp && (has(party,id)||has(foes,id)))
            for(auto &unit:u)unit.expireWard(id);
        foes=living(foes);
        bool lost = living(party).empty();
        if (!lost && !living(foes).empty())
            return false;
        awaitingRoll=false;
        loans.clear();
        phase = lost ? Lost : Won;
        if (!lost) {
            reward=0;
            for(int n=0;n<spawnedCount;++n) reward+=majorFight?5+3*(floor-1):floor+int(rng()%2);
            chest=Unit{}; chest.stash=true;
            chest.money(clamp(reward,0,200)+unbaggedGold);
            VI loot;
            for(int i=1;i<dataSet["Gear"].size();++i)
                if(i!=retiredSword && !gear(i).value("LargerPack",false) && !gear(i).value("EmptyFlask",false)) loot.push_back(i);
            shuffle(loot.begin(),loot.end(),rng);
            int remaining=leg==5 ? 3 : 2;
            for(int id:loot) if(auto p=chest.fit(id)) {
                chest.bag.push_back(*p);
                if(!--remaining) break;
            }
        }
        for (auto &h : u) {
            h.relics={};
            h.incoming.clear(); h.revert();h.giftedEmpower=0;h.hidden=h.shame=false;h.clearWard();h.quills=0;h.status[5] = h.cover = h.armor = 0;
        }
        target = -1;
        return true;
    }
    void roll(bool again = false) {
        auto &h = hero();
        int best = -1;
        rollId++;
        int pearl=-1;
        if (!again) {
            int n = h.form>=0 ? petDef(h.form).value("Dice",1) : actor < 4 ? clamp(cls(h.kit.animal).value("Dice", 4) + h.sum("Dice"), 1, 10)
                              : monster(h.kind).value("Dice", 2);
            // Each combatant rolls once per round. Keep the opening die out of
            // the Empower status so it never consumes a stack or a gift marker.
            int golden=h.status[5]+(actor<4 && round==1 && h.hasTrait("Potential"));
            n = n / (h.status[4] ? 2 : 1) + golden;
            bool extraOne=actor<4 && h.hasTrait("Pearl");
            if(extraOne) ++n;
            for (auto &[_, row] : h.locks)
                for (int v : row)
                    n -= v > 0;
            for(auto &unit:u) for(auto &loan:unit.incoming) if(loan.lender==actor) --n;
            if(h.relics.rage) ++n;
            dice.assign(h.status[0] ? 0 : max(0, n), 1);
            rageIndex=h.relics.rage && !dice.empty()?0:-1;
            empoweredCount=min(int(dice.size())-(rageIndex>=0),golden);
            giftedRoll=min({empoweredCount,h.status[5],h.giftedEmpower});
            nativeDice=int(dice.size());
            if(extraOne && nativeDice>0) pearl=int(rageIndex==0 && nativeDice>1);
            loans.clear();
            loans.swap(h.incoming);
            if(!h.status[0]) for(auto &loan:loans) dice.push_back(loan.value);
            frozen.assign(dice.size(),0);
            burnRanks.resize(dice.size());
            iota(burnRanks.begin(),burnRanks.end(),0);
            auto burnRng=rng;
            burnRng.discard(32);
            shuffle(burnRanks.begin(),burnRanks.end(),burnRng);
        }
        frozen.resize(dice.size());
        seeds.resize(dice.size());
        VI active;
        for (int i=0; i<dice.size(); ++i)
            if (loose(i) && (again || !borrowed(i))) {
                frozen[i]=0;
                seeds[i]=rng();
                active.push_back(i);
            }
        replay=rigid::simulate(seeds,false,active);
        if(!again && !h.shame && !active.empty() && h.hasTrait("Stillwater") &&
           all_of(active.begin(),active.end(),[&](int i){return i==pearl || replay[i].face%2==1;}) &&
           all_of(loans.begin(),loans.end(),[](auto &loan){return loan.value%2==1;})){
            for(int i:active) seeds[i]=rng();
            replay=rigid::simulate(seeds,false,active);
        }
        for (int i : active) {
                dice[i] = i==pearl ? 1 : replay[i].face;
                if (best < 0 || dice[i] > dice[best])
                    best = i;
            }
        if(h.shame && !again){
            for(int i:active) dice[i]=1;
            h.shame=false;
        }
        if(best>=0 && h.status[1]) frozen[best]=1;
        if (best >= 0)
            dice[best] = max(1, dice[best] - h.status[1]);
    }
    void nextTurn() {
        if (result())
            return;
        erase_if(queue, [&](int i) { return !u[i].hp; });
        newRound=queue.empty();
        if (newRound) {
            round++;
            queue = living(party);
            for (int i : living(foes))
                queue.push_back(i);
            for (int i : queue){
                initiativeRolls[i]=make_shared<const Toss>(rng());
                u[i].init = initiativeRolls[i]->face + (u[i].hasTrait("Quickness")?3:0);
            }
            stable_sort(queue.begin(), queue.end(), [&](int a, int b) { return u[a].init > u[b].init; });
        }
        actor = queue.front();
        // Expire on the wearer's turn, even if initiative changed or the roll is stunned.
        if(hero().revertNextTurn)hero().revert();
        for(auto &unit:u)unit.expireWard(actor);
        queue.erase(queue.begin());
        turn++;
        traits={};
        rageIndex=-1;
        phase = actor < 4 ? Battle : Enemy;
        target = first = enemyCard = -1;
        slots.clear();
        used.clear();
        loans.clear();
        burnRanks.clear();
        for (auto &a : u){
            a.attacked = false;

        }
        auto &h = hero();
        rerolls = h.extra + h.sum("Rerolls");
        h.extra = 0;
        h.hidden=false;h.quills=0;
        dice.clear();
        replay.clear();
        awaitingRoll=true;
    }
    void rollTurn(){
        awaitingRoll=false;
        roll();
        auto team=actor<4?party:foes;
        for(int i:team) if(summonAction(i,true))return;
    }
    bool summonAction(int i,bool resolve){
            auto &guard=u[i];
            if(!guard.hp || !guard.cover || guard.owner!=actor) return false;
            auto &pet=petDef(guard.pet);
            if(pet.value("Decoy",false))return false;
            if(!pet.contains("Techniques")){
                int victim=pick(eligible(J{{"Effects",J::array({J{{"Target","Target"}}})}}));
                if(victim<0) return false;
                int before=u[victim].hp;
                hitUnit(u[victim],pet.value("Power",1));
                combatAudio.push_back("Hit");
                feedback.push_back({victim,indexOf(foes,victim),u[victim].hp-before,1});
                flash(i,victim,before);
                return resolve && result();
            }
            VI rolls(clamp(pet.value("Dice",1),1,10));
            for(auto &v:rolls) v=Toss(rng()).face;
            for(auto &t:pet["Techniques"]){
                auto options=eligible(t);
                if(options.empty()) continue;
                auto ruleset=split(txt(t,"Rule"),'&');
                int left=t.value("Uses",1);
                for(int count=0; !left || count<left; ++count){
                    auto picks=payment(rolls,ruleset,false);
                    if(picks.empty() || options.empty()) break;
                    int total=0;
                    for(int j:picks) total+=exchange(rolls[j],0);
                    apply(t["Effects"],pick(options),total,0,-1,-1,&t);
                    if(resolve && result()) return true;
                    options=eligible(t);
                }
            }
            return false;
    }
    VI payment(const VI &values,const VS &ruleset,bool checkSlots) const {
        // Search whole payments, including pairs. Summons roll a separate pool.
        VI best;
        int limit=checkSlots?u[actor].hp:1;
        for(int i=0;i<values.size();++i){
            if((checkSlots && !loose(i)) || !matches(values[i],ruleset[0])) continue;
            int firstCost=checkSlots && burning(i)?2:0;
            if(firstCost>=limit) continue;
            if(ruleset.size()==1){
                best={i};limit=firstCost;
            }else for(int j=0;j<values.size();++j){
                if(j==i || (checkSlots && !loose(j)) || !matches(values[j],ruleset[1]) ||
                   (ruleset[0]=="Double" && values[i]!=values[j])) continue;
                int cost=firstCost+(checkSlots && burning(j)?2:0);
                if(cost<limit){best={i,j};limit=cost;}
                if(!limit) return best;
            }
            if(!limit) return best;
        }
        return best;
    }
    void flash(int a, int b, int before) {
        impact++;
        source = a;
        hit = b;
        delta = u[b].hp - before;
    }
    void shift(int id, int amount, bool swap = false) {
        auto &side = id < 4 ? party : foes;
        int j = indexOf(side, id);
        if (j < 0)
            return;
        int to = clamp(j + amount, 0, int(side.size()) - 1);
        if (j == to)
            return;
        auto bleed = [&](int i) { u[i].hp = max(0, u[i].hp - u[i].status[3]); };
        bleed(id);
        if (swap) {
            bleed(side[to]);
            std::swap(side[j], side[to]);
        } else {
            int d = to > j ? 1 : -1;
            while (j != to) {
                bleed(side[j + d]);
                std::swap(side[j], side[j + d]);
                j += d;
            }
        }
    }
    // Gear that triggers on a hit observes the same cover and defense as the attack.
    void hitUnit(Unit &target,int amount,bool piercing=false,int bonusPierce=0){
        int cover=target.cover;
        target.damage(amount,piercing);
        // The piercing portion belongs to this hit, so Quills retaliates only once.
        if(bonusPierce && target.hp>0)target.damage(bonusPierce,true);
        // Only direct hits retaliate. Never recurse from a reflected hit.
        if(amount>0 && target.quills>0 && (target.kind<0)!=(actor<4) && hero().hp)
            hero().damage(target.quills,true);
        if(cover && !target.cover && valid(party,target.owner) && u[target.owner].hasTrait("Grave Lantern"))
            target.grantWard(target.owner,petDef(target.pet).value("Dice",1));
    }
    void apply(const J &effectsList, int victim, int sum = 0, int bonus = 0, int key = -1, int other = -1,
               const J *tech = nullptr, bool consumable=false) {
        bool attacked = false, blocked = false, broken = false, healed = false, pierced = false;
        auto &caster=hero();
        auto &relics=caster.relics;
        bool personal=actor<4 && (key>=0 || !tech); // summoned attacks use their own rules
        bool opening=personal && !relics.fired && caster.hasTrait("Opening Pierce");
        bool sword=actor<4 && key>=0 && frontmost(actor) && caster.hasTrait("Front Pierce");
        bool spell=key>=0 && (key>=thirdBase ? skill(key-thirdBase).value("Spell",false) : key>=itemBase ? gear(key-itemBase).value("Spell",false)
                                            : key<formBase && skill(key/2).value("Spell",false));
        bool charge=spell && relics.prism;
        auto strip=[&](Unit &unit,int n,bool wardFirst){
            int old=unit.armor;
            broken |= (wardFirst?unit.defense():old)>0 && n>0;
            if(wardFirst) unit.breakDefense(n);
            else unit.armor=max(0,old-n);
            if(personal && unit.kind>=0 && old && !unit.armor && caster.hasTrait("Rivet"))
                traits.brokeLast=true;
        };
        array<int,8> blows{};
        array<bool,8> accents{};
        auto strike = [&](Unit &target, int amount, bool pierce = false) {
            auto &hits=blows[&target-u.data()];
            bool blade=sword && target.kind>=0 && !hits && amount>0;
            if(amount>0) ++hits;
            bool extra=false;
            if(personal && target.kind>=0){
                relics.fired=true;
                pierce|=opening;
                if(charge){amount+=2; charge=relics.prism=false;}
                if(traits.vaulted){strip(target,2,false);traits.vaulted=false;}
                if(relics.drops>=2){relics.drops-=2;extra=true;}
            }
            if (amount > 0) {
                int exposed = amount - target.cover;
                blocked |= !pierce && exposed > 0 && target.defense() > 0;
                attacked |= blade || pierce || exposed <= 0 || exposed > target.defense();
                pierced |= blade || pierce;
            }
            hitUnit(target,amount,pierce,blade?2:0);
            if(extra && target.hp){hitUnit(target,3,true);pierced=true;}
        };
        auto allies = actor < 4 ? party : foes, enemies = actor < 4 ? foes : party;
        VI meleeRange=living(enemies);
        if(meleeRange.size()>2) meleeRange.resize(2);
        int quickwind=-1;
        int rankBefore=indexOf(party,actor);
        auto prior = u;
        int before = u[victim].hp;
        for (auto &e : effectsList) {
            string kind = txt(e, "Kind"), dest = txt(e, "Target");
            int n = e.value("Amount", 0) + bonus + (e.value("Dice", false) ? sum : 0);
            bonus = 0;
            if (kind == "Combo") {
                if (key < 0 || !combo(key))
                    continue;
                kind = e.value("BonusKind", "Damage");
            }
            if(kind=="Give" || kind=="Reroll and Give") accents[victim]=true;
            if(kind=="Gold" || kind.find("Refund")!=string::npos) accents[actor]=true;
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
                    if(personal && relics.briarRound!=round && caster.hasTrait("Briar")){
                        relics.briarRound=round;
                        u[a].quills+=2;u[victim].quills+=2;
                    }
                    if(personal && !traits.reprise && caster.hasTrait("Reprise")){
                        traits.reprise=true;
                        u[a].grantWard(actor,1);u[victim].grantWard(actor,1);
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
                if (!h.hp || (h.hidden && has(enemies,id)) || (dest == "Others" && id == victim))
                    continue;
                if(kind=="Pull" || kind=="Push" || kind=="Give Reroll" || kind=="Unlock" ||
                   kind=="Retreat" || kind=="Advance" || kind=="Switch Ranks") accents[id]=true;
                int status = indexOf(conditions, kind);
                if (status >= 0) {
                    if(personal && status==2 && id>=4 && n>0 && caster.hasTrait("Atomizer")) ++h.status[2];
                    if(status==5 && id!=actor) h.giftedEmpower+=clamp(n,0,6-h.status[5]);
                    if (status == 2 || status == 7)
                        h.status[status] += n;
                    else
                        h.status[status] = clamp(h.status[status]+n, 1, 6);
                } else if (kind == "Damage" || kind == "Pierce" ||
                           (kind == "Sneak Attack" && prior[id].attacked))
                    strike(h, max(0,n), kind == "Pierce");
                else if (kind == "Multi Hit") {
                    for (int j = 0; j < e.value("Hits", 2) && h.hp; j++)
                        strike(h, n);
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
                    if(personal && id<4 && caster.hasTrait("Echo Conch")) h.grantWard(actor,1);
                } else if (kind == "Give Reroll") {
                    if (id == actor)
                        rerolls++;
                    else
                        h.extra++;
                } else if (kind == "Unlock" && (tech || consumable) && !h.locks.empty()) {
                    combatAudio.push_back("Unlock");
                    auto &row = h.locks.begin()->second;
                    for (auto &v : row)
                        if (v) {
                            v = 0;
                            if(caster.hasTrait("Release")) h.purge(6);
                            break;
                        }
                    if (accumulate(row.begin(), row.end(), 0) == 0)
                        h.locks.erase(h.locks.begin());
                } else if(kind=="Ward"){h.grantWard(actor,n);}
                else if(kind=="Quills") h.quills+=max(0,n);
                else if(kind=="Hide") h.hidden=true;
                else if(kind=="Shame") h.shame=true;
                else if(kind=="Switch Ranks"){
                    auto candidates=living(enemies);erase(candidates,id);
                    if(!candidates.empty()){
                        auto &side=id<4?party:foes;
                        shift(id,indexOf(side,pick(candidates))-indexOf(side,id),true);
                    }
                } else if(kind=="Revert") h.revert();
                else if (kind == "Summon") {
                    int pet=e.value("Creature",0);
                    auto &spec=petDef(pet);
                    if(spec.value("Form",false)){
                        if(id>=4 || h.form>=0) continue;
                        h.baseHp=h.hp;h.baseMax=h.maximum;h.baseArmor=h.armor;
                        h.revertNextTurn=cardKey(key)==2*wildshapingSkill;
                        h.form=pet;h.hp=h.maximum=spec["Health"];h.armor=spec.value("Armor",0);h.clearWard();h.quills=0;
                        if(!h.relics.transformed && h.hasTrait("Wildflower")){
                            h.relics.transformed=true;
                            if(pet==5) h.grantWard(actor,2);
                            if(pet==6) ++h.armor;
                            if(pet==7){if(id==actor) ++rerolls; else ++h.extra;}
                        }
                        continue;
                    }
                    if(personal && !spec.value("Decoy",false) && relics.windRound!=round && caster.hasTrait("Quickwind")){
                        relics.windRound=round;
                        quickwind=id;
                    }
                    h.owner = actor;
                    h.pet = e.value("Creature", 0);
                    h.cover = dataSet["Summons"][h.pet]["Health"];
                } else if (kind == "Advance" || kind == "Retreat")
                    shift(id, kind == "Advance" ? -n : n, true);
                else if (kind == "Push" || kind == "Pull"){
                    bool loot=personal && kind=="Pull" && id>=4 && indexOf(foes,id)>0 &&
                              !relics.buckled && caster.hasTrait("Barnacle");
                    int previousRank=indexOf(foes,id);
                    shift(id, kind == "Push" ? n : -n);
                    if(personal && kind=="Pull" && id>=4 && indexOf(foes,id)<previousRank && caster.hasTrait("Champion"))
                        caster.grantWard(actor,2);
                    if(loot && foes.front()==id){
                        relics.buckled=true;
                        if(!caster.money(2)) unbaggedGold+=2;
                    }
                    if(personal && id>=4 && n>0 && caster.hasTrait("Crosswind")) strip(h,1,false);
                }
            }
        }
        if(quickwind>=0) summonAction(quickwind,false);
        if(personal && caster.hasTrait("Vault") && indexOf(party,actor)<rankBefore)
            traits.vaulted=true;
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
        if(personal && (key==30 || key==31) && (key==31)==skill(15).value("FlurrySecond",false)
           && caster.hasTrait("Mirage")) caster.grantWard(actor,1);
        for(int id=0;id<8;++id){
            auto &a=prior[id], &b=u[id];
            int rank=indexOf(id<4?party:foes,id);
            if(rank<0)continue;
            bool changedForm=a.form!=b.form;
            Feedback f{id,rank,changedForm?0:b.hp-a.hp,blows[id],changedForm?0:b.armor-a.armor,
                       b.ward-a.ward,b.cover-a.cover};
            f.special=accents[id] || changedForm || b.extra>a.extra || b.quills>a.quills || b.hidden!=a.hidden || b.shame!=a.shame;
            for(int j=0;j<8;++j)f.status[j]=b.status[j]-a.status[j];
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
    int itemSide(int id) const {
        return consumableSide(gear(id)["Use"]);
    }
    bool validItemTarget(int id,int victim) const {
        int side=itemSide(id);
        if(!side) return victim==actor;
        if(!valid(u,victim)||!u[victim].hp) return false;
        const auto &use=gear(id).at("Use");
        if(use.size()==1 && use[0]["Kind"]=="Unlock" && u[victim].locks.empty())return false;
        if(use.size()==1 && use[0]["Kind"]=="Heal" &&
           (u[victim].hp>=u[victim].maximum || u[victim].status[6]))return false;
        if(side==1) return victim<4;
        int rank=indexOf(living(foes),victim);
        return !u[victim].hidden && inRange(gear(id),rank);
    }
    bool validTarget(int id) const {
        if(target<0 || !valid(u,id) || !u[id].hp || first==id) return false;
        auto &t=activeTech(target);
        if(givesDie(t)) return id<4 && id!=actor;
        if(all_of(t.at("Effects").begin(),t.at("Effects").end(),[](auto &e){return e.at("Target")=="Self";})) return id==actor;
        if(hasEffect(t,"Revert")) return id==actor;
        if(friendly(t)) return id<4 && !(hasEffect(t,"Swap") && id==actor);
        auto side=living(foes);
        int rank=indexOf(side,id);
        return !u[id].hidden && inRange(t,rank);
    }
    int pick(const VI &ids) {
        return ids.empty() ? -1 : ids[uniform_int_distribution<int>(0,int(ids.size())-1)(rng)];
    }
    VI eligible(const J &t) const {
        bool support=friendly(t);
        bool self=all_of(t.at("Effects").begin(),t.at("Effects").end(),[](const J &e){return e.at("Target")=="Self";});
        if(self) return {actor};
        auto side=living((actor<4)==support ? party : foes);
        VI options;
        for(int rank=0;rank<side.size();++rank)
            if(support || (!u[side[rank]].hidden && inRange(t,rank))) options.push_back(side[rank]);
        if(hasEffect(t,"Switch Ranks") && side.size()<2) options.clear();
        return options;
    }
    int enemyFront(int id, const J &t) const {
        return indexOf(foes,id) < 2 ? t.value("Front",0) : 0;
    }
    void enemyTurn() {
        auto &h = hero();
        auto &m = monster(h.kind);
        auto &list = m["Techniques"];
        if (valid(list, enemyCard)) {
            int limit = list[enemyCard].value("Uses", 1);
            if (!limit || casts(enemyCard) < limit)
                --enemyCard;
        }
        while (h.hp && ++enemyCard < list.size()) {
            auto &t = list[enemyCard];
            auto options=eligible(t);
            if(options.empty()) continue;
            auto ruleset = split(txt(t, "Rule"), '&');
            auto picks=payment(dice,ruleset,true);
            if (picks.empty())
                continue;
            for (int i : slots[enemyCard])
                dice[i] = 0;
            slots[enemyCard] = picks;
            used.push_back(enemyCard);
            if (int mask = t.value("LockMask", 0)) {
                VI held(picks.size());
                for (int j = 0; j < picks.size(); ++j)
                    if (mask & (1 << j)) held[j] = dice[picks[j]];
                bindDice(enemyCard, held);
            }
            int total = 0;
            for (int i : picks)
                total += dice[i];
            int id=pick(options);
            payBurn(picks);
            int bonus = enemyFront(actor,t);
            apply(t["Effects"], id, total, bonus, -1, -1, &t);
            if (h.hp && !friendly(t) && !m["Effects"].empty())
                apply(m["Effects"], id);
            result();
            return;
        }
        h.finish(rng);
        nextTurn();
    }
    bool slotOK(int i, int k, int pos) const {
        if (phase != Battle || target != -1 || !loose(i) || !canUse(k))
            return false;
        if((borrowed(i) || temporaryDie(i)) && (givesDie(activeTech(k)) || (pos>=0 && pos<2 && (activeTech(k).value("LockMask",0)&(1<<pos))))) return false;
        auto r = split(txt(activeTech(k), "Rule"), '&');
        if (!valid(r, pos) || !matches(dice[i], r[pos]))
            return false;
        if (slots.count(k)) {
            auto &row = slots.at(k);
            if (!valid(row, pos) || row[pos] >= 0)
                return false;
            for (int n : row)
                if (r[pos] == "Double" && n >= 0 && dice[n] != dice[i])
                    return false;
        }
        return true;
    }
    bool needsStew() const {
        for (int i : party)
            if (u[i].hp < u[i].maximum && !u[i].status[6])
                return true;
        return false;
    }
    bool transfer(Cmd c) {
        if((!valid(party,c.j) && !(phase==Won && c.j==4)) || !(valid(party,c.k) || (phase==Won && c.k==4))) return false;
        if(phase==Draft || phase==Path)return false;
        auto &src=c.k==4 ? chest : u[c.k];
        auto &dst=c.j==4 ? chest : u[c.j];
        int idx=src.item(c.i);
        if(idx<0 || c.r<0 || c.r>3) return false;
        Piece p=src.bag[idx];
        if(p.worn()) return false;
        auto backup=src.bag;
        int amount=coin(p.id) ? c.amount : 0;
        if(coin(p.id) && (amount<1 || amount>p.stored)) return false;
        if(coin(p.id) && amount<p.stored) src.bag[idx].stored-=amount;
        else src.bag.erase(src.bag.begin()+idx);
        p.r=c.r;
        if(coin(p.id)) {
            for(auto &q:dst.bag) if(coin(q.id)&&q.x==c.x&&q.y==c.y) {
                if(q.stored+amount>goldStackLimit) {src.bag=backup;return false;}
                q.stored+=amount;
                return true;
            }
            p.id=dst.newPile();
            p.stored=amount;
        }
        if(!coin(p.id)){
            p.id=gearId(p.id);
            if(gear(p.id).value("EmptyFlask",false) && dst.item(p.id)>=0){
                auto &stack=dst.bag[dst.item(p.id)];
                if(stack.x!=c.x || stack.y!=c.y){src.bag=backup;return false;}
                stack.stored+=p.stored;
                return true;
            }
            if(c.j==4 && dst.item(p.id)>=0){
                p.id+=chestBase;
                while(dst.item(p.id)>=0) p.id+=coinBase;
            }
        }
        if(p.id<0 || dst.item(p.id)>=0) {src.bag=backup; return false;}
        p.x=c.x;p.y=c.y;
        if(!dst.fits(p)) {src.bag=backup;return false;}
        dst.bag.push_back(p);
        if(c.k!=4) src.refresh();
        if(c.j!=4) dst.refresh();
        return true;
    }
    // Locked, gifted and already refunded dice never enter the spent pool.
    void refund(int d,int value){
        dice[d]=value;
        traits.spentValues[d]=0;
        if(valid(frozen,d)) frozen[d]=0;
    }
    void refundRivet(){
        if(!exchange(traits.brokeLast,false) || traits.rivet) return;
        int lowest=-1;
        for(int d=0;d<dice.size();++d)
            if(!dice[d] && valid(traits.spentValues,d) && traits.spentValues[d] &&
               (lowest<0 || traits.spentValues[d]<traits.spentValues[lowest])) lowest=d;
        if(lowest>=0){refund(lowest,2);traits.rivet=true;}
    }
    bool act(Cmd c) {
        if(!command(c)) return false;
        for(int i:party) u[i].packFlasks();
        return true;
    }
    bool command(Cmd c) {
        if(phase==Path && c.op!=PickPath && c.op!=Vote) return false;
        if(awaitingRoll){
            if(c.op!=RollTurn || (phase!=Enemy && phase!=Battle)) return false;
            rollTurn();
            return true;
        }
        if(c.op==RollTurn) return false;
        int i = c.i, k = c.k, j = c.j;
        if(c.op==Engrave && phase==Forge){
            if(!valid(forged,k) || forged[k])return false;
            if(i==-1){forged[k]=true;return true;}
            if(!valid(party,c.j) || !has(innates(c.j),i) || runes[c.j].count(i))return false;
            runes[c.j][i]=runeVersion(technique(i));forged[k]=true;
            return true;
        }
        if (c.op == PickPath && phase == Path && pathChoice(i)) {
            resting.fill(false);
            if(i==merchantRoute)shop();
            else if(i==forgeRoute){phase=Forge;forged.fill(false);}
            else if(i==campRoute)phase=Camp;
            else if(paths[i]==6)phase=Mystery;
            else battle(paths[i]==5);
            return true;
        }
        if (c.op == Vote && phase == Path && valid(votes, k) && pathChoice(i)) {
            votes[k] = votes[k] == i ? -1 : i;
            return true;
        }
        if (c.op == Next && (phase == Won || phase == Camp || phase == Shop || phase == Mystery || phase==Forge)) {
            if (phase == Camp)
                for (int id : party) {
                    u[id].locks.clear();
                    u[id].heal((u[id].maximum * dungeon().value("CampHeal", 30) + 99) / 100);
                }
            if(phase==Camp && leg==5)battle(false);else advance();
            return true;
        }
        if(c.op==RestVote && phase==Camp && valid(party,k)) {
            resting[k]=!resting[k]; return true;
        }
        if(c.op==CampUse && phase==Camp && valid(party,k) && valid(party,c.j) && u[k].item(i)>=0) {
            auto &effects=gear(i)["Use"];
            if(effects.empty()) return false;
            for(auto &e:effects) if(txt(e,"Kind")!="Heal") return false;
            auto &patient=u[c.j];
            if(patient.hp>=patient.maximum || patient.status[6]) return false;
            for(auto &e:effects) patient.heal(e.value("Amount",0));
            u[k].bag.erase(u[k].bag.begin()+u[k].item(i));
            drank(i);
            return true;
        }
        if(c.op==Give) return transfer(c);
        if (c.op == Stew && phase == Shop && valid(party,k) && needsStew() && pay(shopCost(dungeon().value("StewCost", 15)))) {
            firstPurchase=false;
            for (int id : party)
                u[id].heal(dungeon()["StewHeal"]);
            return true;
        }
        if (c.op == Buy || c.op == Sell || c.op == Move || c.op == BreakBank) {
            if (phase == Draft || !valid(party, k) || (!valid(dataSet["Gear"], i) && !(c.op==Move && coin(i))))
                return false;
            auto &h = u[k];
            int pos = h.item(i);
            int price = gear(i)["Price"];
            if (c.op == Buy) {
                if(phase!=Shop || !has(stock,i)) return false;
                auto prior=u;
                if(!pay(shopCost(price))) return false;
                auto p=h.fit(i);
                if(c.j==1){
                    Piece placed{i,c.x,c.y,c.r};
                    if(h.item(i)>=0 || !h.fits(placed)){u=move(prior);return false;}
                    p=placed;
                }
                if(!p){u=move(prior);return false;}
                firstPurchase=false;
                stock[indexOf(stock,i)]=-1;
                h.bag.push_back(*p);
            } else {
                if (pos < 0)
                    return false;
                auto p = h.bag[pos];
                if (c.op == Move) {
                    p.x = c.x;
                    p.y = c.y;
                    p.r = c.r;
                    if (p.worn() || !h.fits(p))
                        return false;
                    h.bag[pos] = p;
                    return true;
                }
                if (c.op == Sell) {
                    if (phase != Shop)
                        return false;
                    if (p.worn() &&
                        count_if(h.bag.begin(), h.bag.end(), [](auto a) { return a.worn(); }) == 1)
                        for (auto a : h.bag)
                            if (!a.worn() && !h.fits(a, 3))
                                return false;

                } else {
                    if (!gear(i).value("Bank", false))
                        return false;

                }
                auto before=h.bag;
                if(gear(i).value("EmptyFlask",false) && p.stored>1) h.bag[pos].stored--;
                else h.bag.erase(h.bag.begin() + pos);
                if(!h.money(c.op==Sell ? price/2 : p.stored)) {h.bag=before; return false;}
            }
            h.refresh();
            return true;
        }
        if (phase == Enemy && c.op == EnemyTick) {
            enemyTurn();
            return true;
        }
        if (phase != Battle)
            return false;
        auto &h = hero();
        if (c.op == End) {
            int before=h.hp;
            h.finish(rng);
            if(h.hp<before) feedback.push_back({actor,indexOf(party,actor),h.hp-before,0});
            nextTurn();
            return true;
        }
        if (h.status[0])
            return false;
        if (c.op == Reroll && rerolls > 0 && target < 0) {
            for (int d = 0; d < dice.size(); d++)
                if (loose(d)) {
                    --rerolls;
                    roll(true);
                    return true;
                }
        }
        if (c.op == Use && target < 0 && h.item(i) >= 0 && !gear(i)["Use"].empty()) {
            int victim=c.j<0 ? actor : c.j;
            if(!validItemTarget(i,victim)) return false;
            auto &es = gear(i)["Use"];
            if(es.size()==1 && es[0]["Kind"]=="Midas" && none_of(dice.begin(),dice.end(),[](int d){return d>0;}))return false;
            if (es.size() == 1 && es[0]["Kind"] == "Heal" && es[0]["Target"] == "Self" &&
                (h.hp == h.maximum || h.status[6]))
                return false;
            h.bag.erase(h.bag.begin() + h.item(i));
            drank(i);
            apply(es,victim,0,0,-1,-1,nullptr,true);
            refundRivet();
            if (!result() && !h.hp)
                nextTurn();
            return true;
        }
        if (c.op == Undo && i >= 0 && assigned(i)) {
            for (auto &[key, row] : slots)
                for (int &d : row)
                    if (d == i)
                        d = -1;
            first = target = -1;
            return true;
        }
        if (c.op == Slot && slotOK(i, k, j)) {
            auto &row = slots[k];
            row.resize(split(txt(activeTech(k), "Rule"), '&').size(), -1);
            row[j] = i;
            if (!has(row, -1))
                target = k;
            return true;
        }
        if (c.op != Cast || target < 0 || !canUse(target))
            return false;
        k = target;
        auto &t = activeTech(k);
        if (!validTarget(i))
            return false;
        if (hasEffect(t, "Swap") && i == actor)
            return false;
        if (hasEffect(t, "Swap Allies")) {
            if (first < 0) {
                first = i;
                return true;
            }
            if (i == first)
                return false;
            swap(i, first);
        }
        auto &row = slots.at(k);
        int total = 0, mask = t.value("LockMask", 0);
        VI held;
        for (int d = 0; d < row.size(); d++) {
            int v = dice.at(row[d]);
            total += v;
            held.push_back(mask & (1 << d) ? v : 0);
        }
        if(givesDie(t)){
            if(mask || i==actor || i>=4) return false;
            for(int d:row) if(borrowed(d)) return false;
            for(int d:row) u[i].incoming.push_back({hasEffect(t,"Reroll and Give")?Toss(rng()).face:dice[d],actor,h.kit.animal,h.form});
        }
        payBurn(row);
        for(int d:row) if(borrowed(d)){
            auto &lender=u[loans[d-nativeDice].lender];
            if(lender.relics.encoreRound!=round && lender.hasTrait("Encore")){
                lender.relics.encoreRound=round;
                h.grantWard(loans[d-nativeDice].lender,2);
            }
        }
        if(mask){
            bindDice(k,held);
            if(!h.relics.eclipse && h.hasTrait("Eclipse")){
                h.relics.eclipse=true;
                for(int j=0;j<dice.size();++j) if(loose(j)){
                    dice[j]=6;
                    if(valid(frozen,j))frozen[j]=0;
                }
            }
            if(!h.relics.sealed && h.hasTrait("Cinder")){
                h.relics.sealed=true;
                for(int id:living(foes)) u[id].status[7]+=2;
            }
        }
        traits.brokeLast=false;
        apply(t["Effects"], i, total, front(k), k, first, &t);
        if(h.hasTrait("Chalice") && any_of(t["Effects"].begin(),t["Effects"].end(),[&](auto &e){
            return e["Kind"]=="Lose Health" && (e["Target"]=="Self" || (e["Target"]=="Target" && i==actor))
                   && (e.value("Amount",0)>0 || e.value("Dice",false));
        })) ++h.relics.drops;
        traits.spentValues.resize(dice.size());
        bool doubles=row.size()==2 && dice[row[0]]==dice[row[1]];
        for (int d = 0; d < row.size(); d++) {
            auto &v = dice[row[d]];
            int old = v;
            if(old==6 && h.hasTrait("Clover")) h.grantWard(actor,2);
            v = 0;
            if (held[d] || givesDie(t))
                continue;
            for (auto &e : t["Effects"]) {
                auto name = txt(e, "Kind");
                if(name=="Flip Refund"){
                    v=old=7-old;
                    if(h.hasTrait("Violet Watch")) ++rerolls;
                }
                if(name=="Mirror Refund"){
                    v=old;
                    int lowest=-1;
                    for(int j=0;j<dice.size();++j)
                        if(loose(j) && dice[j]<old && (lowest<0 || dice[j]<dice[lowest])) lowest=j;
                    if(lowest>=0) dice[lowest]=old;
                }
                if (name == "Increment Refund")
                    v = old = min(6, old + 1);
                if (name == "Decrement Refund")
                    v = old = max(1, old - 1);
                if (name == "Refund and Reroll"){
                    if(valid(frozen,row[d])) frozen[row[d]]=0;
                    v = old = Toss(rng()).face;
                }
            }
            if(!v) traits.spentValues[row[d]]=old;
        }
        if(doubles && h.relics.inkRound!=round && h.hasTrait("Inkpot")){
            int ally=-1;
            for(int j:party) if(u[j].hp && !u[j].cover && (ally<0 || u[j].hp<u[ally].hp))ally=j;
            if(ally>=0) for(int j=0;j<dataSet["Summons"].size();++j) if(petDef(j).value("Decoy",false)){
                h.relics.inkRound=round;
                u[ally].pet=j;u[ally].owner=actor;u[ally].cover=4;
                break;
            }
        }
        if(doubles && !traits.charts && h.hasTrait("Star Charts")){
            for(int d:row) if(traits.spentValues[d]){
                refund(d,1);
                traits.charts=true;
                break;
            }
        }
        refundRivet();
        used.push_back(k);
        slots.erase(k);
        first = target = -1;
        if (!result() && !h.hp)
            nextTurn();
        return true;
    }
};
