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
inline J dataSet, defaults, releaseCatalog;
inline J &cls(int i) { return dataSet.at("Classes").at(i); }
// Rear to front, using class IDs rather than positions in the editable roster.
using PartyLineup = array<int,4>;
constexpr PartyLineup originalParty{7,9,4,0};
inline PartyLineup startingParty(){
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
inline int heroSpriteCount=0;
constexpr int coinBase=100000;
constexpr int goldStackLimit=30;
inline bool coin(int id) { return id>=coinBase && id<coinBase+25; }
constexpr int chestBase=200000;
inline int gearId(int id){return id>=chestBase ? (id-chestBase)%coinBase : id;}
// Reserve the old ID so saved Studio references never shift.
constexpr int retiredSword=5;
inline J &gear(int i) {
    i=gearId(i);
    static J money={{"name","Gold"},{"art",9},{"Skill",nullptr},{"Use",J::array()},
        {"w",1},{"h",1},{"Bank",false},{"Price",0},{"desc","Stacks up to "+to_string(goldStackLimit)+"."}};
    return coin(i) ? money : dataSet.at("Gear").at(i);
}
inline J &skill(int i) { return dataSet.at("Skills").at(i); }
inline J &monster(int i) { return dataSet.at("Monsters").at(i); }
inline J &dungeon() { return dataSet.at("Dungeon").at(0); }
inline int floorCount(){return int(dungeon().at("Floors").size());}
inline J &floorDef(int depth){return dungeon().at("Floors").at(clamp(depth,1,floorCount())-1);}
inline VS weatherTypes;
inline int bossLeg(){return dungeon().at("Paths");}
inline const J &animation(){return dataSet.at("Presentation").at("Combat");}
inline string str(int n) { return to_string(n); }
inline string txt(const J &obj, string k = "Name") { return obj.at(k).get<string>(); }
template <class T> bool valid(const T &list, int i) { return i >= 0 && i < (int)list.size(); }
template <class T, class A> int indexOf(const T &l, A v) {
    auto it = find(l.begin(), l.end(), v);
    return it == l.end() ? -1 : int(distance(l.begin(), it));
}
template <class T, class A> bool has(const T &l, A v) { return indexOf(l, v) >= 0; }
inline const VS combatPools = {"Slash", "Pierce", "Bludgeon", "Armor block", "Armor break", "Heal"};
inline string attackSound(const J &tech) {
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
inline VS split(string s, char sep) {
    VS r;
    istringstream in(s);
    while (getline(in, s, sep))
        r.push_back(s);
    return r;
}
inline bool matches(int v, string rule) {
    return v > 0 && ((rule=="3-" && v<=3) || rule == "Any" || rule == "Double" || rule == str(v) || (rule == "4+" && v >= 4) ||
                     (rule == "Odd" && v % 2) || (rule == "Even" && !(v % 2)));
}
inline const VS conditions = {"Stun", "Chilly", "Poison", "Bleed", "Enfeeble", "Empower", "Wither", "Burn"};
inline const J &statusRule(int i){return dataSet.at("Statuses").at(conditions.at(i));}
inline int burnDamage(){return statusRule(7).at("Cost");}
// Ordered groups drive both the Studio picker and the accepted effect names.
inline const vector<pair<string,VS>> supportedEffects={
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
inline auto effectGroupsMenu=supportedEffects;
inline const VS effects=[]{
    VS all;
    for(auto &[group,names]:effectGroupsMenu) all.insert(all.end(),names.begin(),names.end());
    return all;
}();
inline bool refundsDice(const string &name){return name=="Refund and Reroll" || name.ends_with(" Refund");}
inline bool potionDiceEffect(const string &name){return name=="Golden Six" || name=="Midas";}
inline const VS targets = {"Target", "Self", "Allies", "Enemies", "Others"},
         rules = {"Any", "Odd", "Even", "4+", "3-", "1", "2", "3", "4", "5", "6"};
inline int consumableSide(const J &effects) {
    for(auto &e:effects) if(e["Target"]=="Target" || e["Target"]=="Others") {
        auto kind=txt(e,"Kind");
        return has(VS{"Heal","Armor","Ward","Unlock","Give Reroll","Purge","Empower","Summon","Quills"},kind)?1:2;
    }
    return 0;
}
const J *passive(const J &g);
bool addsFixedDie(const J &g);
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
        bool fixed=false;
        for (int id : items)if(id>=0){
            n+=gear(id).value(key,0);
            if(key=="Dice" && addsFixedDie(gear(id)))fixed=true;
        }
        if(fixed)++n;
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
    struct Charge { J rule; int count=0; };
    struct Relics {
        bool fired=false;
        int rage=0;
        map<string,int> uses;
        map<string,Charge> charges;
    } relics;
    int pendingFlasks=0;
    int charges(const string &event) const {
        auto it=relics.charges.find(event);
        return it==relics.charges.end()?0:it->second.count;
    }
    void charge(const J &rule,VS *log);
    void onHit(int before,bool blocked,VS *log);
    void purge(int strength) {
        for(int i=0;i<status.size();++i)
            if(statusRule(i).at("Purgeable")) status[i]=max(0,status[i]-max(0,strength));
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
    bool fits(Piece p, int n = 0) const;
    optional<Piece> fit(int id) const;
    void packFlasks();
    int funds() const;
    int newPile() const;
    bool money(int delta);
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
    void damage(int n, bool pierce = false,VS *log=nullptr) {
        attacked = true;
        n=max(0,n);int blocked = min(cover, n);
        cover -= blocked;
        int before=hp;
        hp = max(0, hp - max(0, n - blocked - (pierce ? 0 : defense())));
        if(kind<0 && hp)onHit(before,!pierce && n>blocked+ward && hp==before,log);
    }
    void finishStatuses(mt19937 &rng);
    void addStatus(int i,int amount){
        int cap=statusRule(i).at("Cap");
        status.at(i)=cap?clamp(status.at(i)+amount,1,cap):status.at(i)+amount;
    }
    void finish(mt19937 &rng) {
        hp = max(0, hp - status[2]);
        finishStatuses(rng);
    }
};
constexpr int itemBase = 2000, formBase=1800, thirdBase=30000;
constexpr int wildshapingSkill=19;
// Keep existing technique keys stable for locks, animations and network placements.
inline bool triple(const J &s){return s.value("ThreeTechniques",false) && s.contains("Third");}
inline int cardKey(int k){return k>=thirdBase ? (k-thirdBase)*2 : k>=itemBase?k:k/2*2;}
inline J &petDef(int i){return dataSet.at("Summons").at(i);}
inline bool inRange(const J &t,int rank){
    return rank>=0 && (!t.value("Melee",false)||rank<2) && (!t.value("LongRange",false)||rank>=2);
}
inline J &technique(int k) {
    if(k>=thirdBase)return skill(k-thirdBase).at("Third");
    if(k>=formBase && k<itemBase) return petDef((k-formBase)/2).at("Techniques").at(k%2);
    return k >= itemBase ? gear(k - itemBase).at("Skill") : skill(k / 2).at(k % 2 ? "Second" : "First");
}
inline bool hasEffect(const J &t, string name) {
    for (auto &e : t.at("Effects"))
        if (e.at("Kind") == name)
            return true;
    return false;
}
inline bool givesDie(const J &t){return hasEffect(t,"Give") || hasEffect(t,"Reroll and Give");}
inline bool friendly(const J &t) {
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
inline J runeVersion(const J &base){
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
string passiveDescription(const J &p);
struct Game {
    bool tracePassives=false;
    VS passiveLog;
    void passiveLogMessage(const string &line);
    VS *trace(){return tracePassives?&passiveLog:nullptr;}
    const J *findRule(int id,const string &event,const string &effect,int form,bool firstHit,VS *log)const;
    const J *ruleFor(int id,const string &event,const string &effect,int form=-1,bool firstHit=true){
        return findRule(id,event,effect,form,firstHit,trace());
    }
    bool ready(int id,const J &rule)const;
    int activate(int id,const J &rule);
    int triggerBonus(int id,const string &event,const string &effect,bool firstHit=true);
    void spendCharges(bool spell,int &damage,int &strip,int &extra);
    void gainCharge(int id,const string &event);
    void refundSpent(const string &event,const VI &row);
    string passiveTag(int id,const J &obj)const;
    int bonusFor(int id,const string &trigger,const string &effect,bool firstHit=true)const;
    void grantPassives(int id,const string &trigger);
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
        bool brokeLast=false;
        VI spentValues;
    } traits;
    int shopCost(int base) const {
        int discount=0;
        for(int i:party)discount=max(discount,bonusFor(i,"Shopping","Discount"));
        return discount?max(1,base-discount):base;
    }
    void drank(int id){
        if(!gear(id).value("Potion",false)) return;
        for(int i:party) u[i].pendingFlasks+=triggerBonus(i,"Party drinks potion","Empty flask");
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
        for(int i:row) if(burning(i)) cost+=burnDamage();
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
        return (i==merchantRoute && b.merchant)||(i==forgeRoute && b.forge)||(i==campRoute && leg+1==dungeon().at("CampPath"));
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
    void route();
    void begin(unsigned seed);
    void advance();
    void shop();
    void battle(bool major,VI formation={});
    bool result();
    void roll(bool again = false);
    void nextTurn();
    void rollTurn();
    bool summonAction(int i,bool resolve);
    VI payment(const VI &values,const VS &ruleset,bool checkSlots) const {
        // Search whole payments, including pairs. Summons roll a separate pool.
        VI best;
        int limit=checkSlots?u[actor].hp:1;
        for(int i=0;i<values.size();++i){
            if((checkSlots && !loose(i)) || !matches(values[i],ruleset[0])) continue;
            int firstCost=checkSlots && burning(i)?burnDamage():0;
            if(firstCost>=limit) continue;
            if(ruleset.size()==1){
                best={i};limit=firstCost;
            }else for(int j=0;j<values.size();++j){
                if(j==i || (checkSlots && !loose(j)) || !matches(values[j],ruleset[1]) ||
                   (ruleset[0]=="Double" && values[i]!=values[j])) continue;
                int cost=firstCost+(checkSlots && burning(j)?burnDamage():0);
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
    void hitUnit(Unit &target,int amount,bool piercing=false,int bonusPierce=0);
    void apply(const J &effectsList, int victim, int sum = 0, int bonus = 0, int key = -1, int other = -1,
               const J *tech = nullptr, bool consumable=false);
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
    void enemyTurn();
    bool slotOK(int i, int k, int pos) const;
    bool needsStew() const;
    bool transfer(Cmd c);
    // Locked, gifted and already refunded dice never enter the spent pool.
    void refund(int d,int value);
    void refundArmorBreak();
    bool act(Cmd c);
    bool command(Cmd c);
};
