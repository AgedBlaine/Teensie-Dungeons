#pragma once
#include "backend.hpp"
fs::path userDir, savePath;
J saved;
const VS sections = {"Classes", "Skills", "Gear", "Monsters", "Summons", "Dungeon", "Labels"};
void require(bool ok, string message) {
    if (!ok)
        throw runtime_error(message);
}
void checkTech(const J &t) {
    auto r = split(txt(t, "Rule"), '&');
    require(!txt(t).empty() && r.size() >= 1 && r.size() <= 2 && t.value("LockMask", 0) >= 0 &&
                t.value("LockMask", 0) < (1 << r.size()),
            "Check technique name and slots");
    for (auto s : r)
        require(has(rules, s) || txt(t, "Rule") == "Double&Double", "Invalid die requirement");
    require(t.value("Uses", 1) >= 0 && t.value("Uses", 1) <= 2, "Invalid round limit");
    if(givesDie(t)) require(!t.value("LockMask",0) &&
        none_of(t.at("Effects").begin(),t.at("Effects").end(),[](auto &e){return refundsDice(txt(e,"Kind"));}) &&
        !(hasEffect(t,"Give")&&hasEffect(t,"Reroll and Give")),"Choose one way to give a die. Remove locks and refunds first.");
    require(!t.at("Effects").empty(), "Add at least one effect");
    if(t.contains("Runeforge")){
        require(!t.at("Runeforge").contains("Runeforge"),"Only one upgrade per technique");
        checkTech(t.at("Runeforge"));
    }
}
void checkCatalog() {
    for (auto s : sections)
        require(dataSet.contains(s), "Missing " + s);
    require(dataSet["Classes"].size() >= 20 && dataSet["Monsters"].size() >= 4 &&
                dataSet["Gear"].size() >= 27 && dataSet["Summons"].size() > 0,
            "Invalid catalog size");
    for (int i = 0; i < dataSet["Classes"].size(); i++) {
        auto &c = cls(i);
        require(!txt(c).empty() && c.at("Health") > 0 && c.at("Dice") > 0 && c.at("Dice") <= 10 &&
                    c.at("Sprite") < heroSpriteCount && (i < 20 || c.at("Sprite") >= 0),
                "Check class, HP, dice and sprite");
        for (string key : {"Gear", "Innates"}) {
            VI ids = c.at(key);
            set<int> distinct(ids.begin(), ids.end());
            require(distinct.size() == ids.size() && ids.size() >= 2, "Keep two or more unique choices");
            for (int id : ids)
                require(valid(dataSet[key == "Gear" ? "Gear" : "Skills"], id), "Invalid choice");
        }
    }
    require(dataSet["Summons"].size()<=(itemBase-formBase)/2,"Too many summons");
    require(dataSet["Skills"].size() <= formBase / 2, "Too many skills");
    for (auto &s : dataSet["Skills"]) {
        checkTech(s.at("First"));
        checkTech(s.at("Second"));
        if(s.value("ThreeTechniques",false))checkTech(s.at("Third"));
    }
    for (auto &m : dataSet["Monsters"]) {
        require(m.at("Dice") >= 1 && m["Dice"] <= 10 && m.at("Health") >= 1 &&
                    m.at("Techniques").size() >= 1 && m.at("Techniques").size() <= 4,
                "Enemies need 1 to 4 cards and 1 to 10 dice");
        for (auto &t : m["Techniques"])
            checkTech(t);
    }
    for (auto &g : dataSet["Gear"]) {
        require(g.at("w") >= 1 && g["w"] <= 2 && g.at("h") >= 1 && g["h"] <= 3 &&
                    g["w"].get<int>() * g["h"].get<int>() <= 4 && g.at("Price") > 0,
                "Check item size or price");
        if (!g["Skill"].is_null())
            checkTech(g["Skill"]);
        if (g["Bank"] || g["LargerPack"])
            require(g["Skill"].is_null() && g["Use"].empty(), "Pack upgrades and banks are passive");
        if (!g["Use"].empty())
            require(g["Skill"].is_null() && !g.value("Health", 0) && !g.value("Dice", 0) &&
                        !g.value("Armor", 0) && !g.value("Rerolls", 0) &&
                        !g.value("PathDice", 0),
                    "Remove bonuses before making a consumable");
    }
    for (auto &p : dataSet["Summons"]) {
        if(p.value("Form",false)) require(p.at("Techniques").size()==2,"Forms need two techniques");
        if(p.contains("Techniques")) require(p.at("Dice")>=1 && p.at("Dice")<=10,"Check summon dice");
        if(p.contains("Techniques")) for(auto &t:p.at("Techniques")) checkTech(t);
        require(p.at("Sprite") >= 0 && p["Sprite"] < heroSpriteCount && p.at("Health") > 0,
                "Check creature sprite and HP");
    }
    function<void(const J &)> walk = [&](const J &o) {
        if (o.is_object() && o.contains("Kind"))
            require(has(effects, txt(o, "Kind")) && has(targets, txt(o, "Target")) &&
                        valid(dataSet["Summons"], o.value("Creature", 0)),
                    "Unknown effect or target");
        if (o.is_structured())
            for (auto &v : o)
                walk(v);
    };
    walk(dataSet);
    if(dungeon().contains("Encounters")) for(auto &row:dungeon()["Encounters"]){
        VI ids=row.at("Units");
        require(row.at("Major").is_boolean() && row.at("Floor")>0 && ids.size()>=1 && ids.size()<=4,"Invalid formation");
        for(int id:ids)require(valid(dataSet["Monsters"],id),"Invalid enemy");
    }
    require(dungeon().at("CampHeal") <= 100, "Camp healing cannot exceed 100%");
}
// Retire only the audited starting pairs. Preserve local trigger edits and
// let designers explicitly add these items back after the migration.
const vector<pair<int,int>> retiredStarts={{9,36},{11,38},{12,39},{21,34},
                                           {24,5},{25,5},{25,4},{28,4},{29,4}};
bool needsRetirement(const J &catalog,int animal,int item){
    const auto &g=catalog.at("Gear").at(item);
    if(!g.at("Skill").is_null() || !g.at("Use").empty() || g.value("Health",0) ||
       g.value("Dice",0) || g.value("Armor",0) ||
       g.value("Rerolls",0) || g.value("PathDice",0) ||
       g.value("Trait","")!=defaults.at("Gear").at(item).value("Trait","")) return false;
    // Legacy Longsword and Sapphire ring have descriptions but no mechanics.
    if(item==4 || item==5)return true;
    for(int id:catalog.at("Classes").at(animal).at("Innates")){
        const auto &s=catalog.at("Skills").at(id);
        for(string key:{"First","Second","Third"}){
            if(key=="Third" && !triple(s))continue;
            const auto &t=s.at(key);
            if(item==36 && hasEffect(t,"Unlock"))return false;
            if(item==38 && t.value("LockMask",0))return false;
            if(item==39 && hasEffect(t,"Break Defense"))return false;
            if(item==34 && !t.value("LockMask",0)){
                auto slots=split(t.at("Rule").get<string>(),'&');
                if(slots.size()==2)for(int v=1;v<=6;v++)
                    if(matches(v,slots[0]) && matches(v,slots[1]))return false;
            }
        }
    }
    return true;
}
// Migrate existing cards once. Leave innate ID 1 (Armor Mastery), base
// attributes, consumables and passive equipment bonuses alone.
void wardRevision(J &catalog){
    if(catalog.contains("WardRevision2"))return;
    auto update=[](J &t){
        if(!t.is_object())return;
        for(auto *v:{&t,t.contains("Runeforge")?&t["Runeforge"]:nullptr}){
            if(!v || !v->contains("Effects"))continue;
            for(auto &e:v->at("Effects")){
                if(e.at("Kind")=="Armor")e["Kind"]="Ward";
                if(e.at("Kind")=="Combo" && e.value("BonusKind","")=="Armor")e["BonusKind"]="Ward";
            }
        }
    };
    for(int i=0;i<catalog["Skills"].size();++i)if(i!=1){
        auto &s=catalog["Skills"][i];
        for(auto key:{"First","Second","Third"})if(s.contains(key))update(s[key]);
    }
    for(auto &g:catalog["Gear"])update(g["Skill"]);
    for(auto key:{"Monsters","Summons"})for(auto &m:catalog[key])
        if(m.contains("Techniques"))for(auto &t:m["Techniques"])update(t);
    catalog["WardRevision2"]=1;
}
void removeLongsword(J &catalog){
    for(auto &c:catalog["Classes"]){
        VI ids=c["Gear"];
        if(!erase(ids,retiredSword))continue;
        for(int replacement:{6,7})if(ids.size()<2 && !has(ids,replacement))ids.push_back(replacement);
        c["Gear"]=ids;
    }
}
void migrateGearArmor(J &g) {
    // Old saves stored the one-time and recurring bonuses separately.
    if(!g.contains("BattleArmor")) return;
    int initial=g.value("BattleArmor",0), recurring=g.value("Armor",0);
    string s=g.value("desc","");
    string oldBonuses;
    for(auto [key,label]:{pair{"Health","Max HP"},{"Dice","Dice per turn"},{"BattleArmor","Starting armor"},
                          {"Armor","Armor per turn"},{"Rerolls","Rerolls per turn"},{"PathDice","Path dice"}}){
        int n=g.value(key,0);
        if(n) oldBonuses+=string(oldBonuses.empty()?"":", ")+(n>0?"+":"")+str(n)+" "+label;
    }
    g["Armor"]=initial+recurring;
    g.erase("BattleArmor");
    if(s=="Gain 2 armor at the start\nof every fight." || s=="+2 armor at battle start." ||
       s=="+1 armor each turn." || ((initial || recurring) && s==oldBonuses))
        g["desc"]="";
}
J readFile(fs::path p) {
    ifstream in(p);
    auto catalog = J::parse(in);
    for(auto &g:catalog.at("Gear")) migrateGearArmor(g);
    // Replace the old stock bonus in personal catalogs without resetting custom gear.
    if(!defaults.empty() && valid(catalog.at("Gear"),10)){
        auto &band=catalog["Gear"][10];
        if(band.value("Dice",0)==1 && !band.contains("Trait") &&
           band.value("desc","")=="+1 die each turn." && band.value("art",-1)==63)
            for(auto key:{"Dice","Trait","desc"}) band[key]=defaults.at("Gear").at(10).at(key);
    }
    for (auto &enemy : catalog.at("Monsters")) enemy.erase("Power");
    for (auto &floor : catalog.at("Dungeon")) { floor.erase("FloorPower"); floor.erase("StartingGold"); }
    // Earlier migrations must stop at their own release boundaries.
    auto bestiaryEnd=[&](const string &section)->int{
        return section=="Skills"?36:section=="Summons"?9:section=="Monsters"?28:int(defaults[section].size());
    };
    if(!defaults.empty() && !catalog.contains("Bestiary") && defaults.contains("Bestiary")){
        for(string section:{"Skills","Summons","Monsters"}){
            auto &dest=catalog.at(section);
            int first=section=="Skills"?33:section=="Summons"?3:4;
            require(dest.size()>=first,"Incomplete legacy catalog");
            for(int j=first;j<bestiaryEnd(section);++j)
                dest.insert(dest.begin()+j,defaults[section][j]);
        }
        for(int i=0;i<catalog["Classes"].size();++i){
            auto &ids=catalog["Classes"][i]["Innates"];
            for(auto &id:ids) if(id>=33) id=id.get<int>()+3;
            if(i<20) for(auto id:defaults["Classes"][i]["Innates"]) if(id>=33 && id<36) ids.push_back(id);
        }
        function<void(J&)> migrate=[&](J &o){
            if(o.is_object() && o.contains("Creature") && o["Creature"]>=3) o["Creature"]=o["Creature"].get<int>()+6;
            if(o.is_structured()) for(auto &v:o) migrate(v);
        };
        for(string section:{"Skills","Summons","Monsters","Gear"})
            for(int j=0;j<catalog[section].size();++j)
                if(j>=bestiaryEnd(section) || j<(section=="Skills"?33:section=="Summons"?3:section=="Monsters"?4:999)) migrate(catalog[section][j]);
        auto &bear=catalog["Skills"][19]["Second"];
        if(bear["Name"]=="Bear Form" && bear["Effect"]=="guard" && bear["Effects"].size()==2 &&
           bear["Effects"][0]["Kind"]=="Damage" && bear["Effects"][0]["Amount"]==0 &&
           bear["Effects"][1]["Kind"]=="Armor" && bear["Effects"][1]["Amount"]==2){
            bear["Effects"]=defaults["Skills"][19]["Second"]["Effects"];bear["Friendly"]=true;
        }
        if(catalog["Gear"][25]["desc"]=="Expands this pack to 5×5.") catalog["Gear"][25]["desc"]=defaults["Gear"][25]["desc"];
        catalog["Bestiary"]=1;
    }
    if(!defaults.empty() && !catalog.contains("UniqueIcons")){
        // Only upgrade the original icon choices. Preserve custom assignments.
        const VI oldSkills={11,1,21,12,27,11,1,14,19,25,18,26,13,5,21,27,7,24,25,27,2,2,6,22,20,24,26,20,25,23,10,9,10,27,27,27};
        const VI oldItems={1,5,4,6,7,0,0,1,16,17,7,14,12,13,15,18,19,20,21,22,23,0,3,26,7,8,28};
        auto upgrade=[&](string section,string key,const VI &old){
            for(int i=0;i<old.size() && i<catalog.at(section).size();++i)
                if(catalog[section][i][key]==old[i])
                    catalog[section][i][key]=defaults.at(section).at(i).at(key);
        };
        upgrade("Skills","Art",oldSkills);
        upgrade("Gear","art",oldItems);
        catalog["UniqueIcons"]=1;
    }
    if(!defaults.empty() && !catalog.contains("Balance")){
        ifstream legacy("data/balance-v1.json");
        auto baseline=J::parse(legacy);
        // Only replace stock effects. Keep user rules, names, sound pools and uses.
        for(auto &entry:baseline){
            J::json_pointer path(entry[0].get<string>());
            if(!catalog.contains(path)) continue;
            auto &t=catalog.at(path);
            if(!t.is_object() || t.at("Effects")!=entry[1] || t.at("Friendly")!=entry[2]) continue;
            auto &updated=defaults.at(path);
            t["Effects"]=updated["Effects"];
            t["Friendly"]=updated["Friendly"];
            if(t["Name"]==entry[3]) t["Name"]=updated["Name"];
        }
        catalog["Balance"]=2;
    }
    if(!defaults.empty() && !catalog.contains("ClassEquipment")){
        // Reserve the new default IDs. Remap only user-added gear and its references.
        constexpr int first=27;
        int added=48-first;
        require(catalog["Gear"].size()>=first,"Incomplete equipment catalog");
        for(int j=first;j<first+added;++j)
            catalog["Gear"].insert(catalog["Gear"].begin()+j,defaults["Gear"][j]);
        for(int i=0;i<catalog["Classes"].size();++i){
            auto &choices=catalog["Classes"][i]["Gear"];
            for(auto &id:choices) if(id>=first) id=id.get<int>()+added;
            if(i<20) choices.push_back(first+i);
        }
        for(string section:{"Gear","Skills"})
            for(int j=0;j<(section=="Gear"?first:36) && j<catalog[section].size();++j)
                for(string field:{"Spell","Potion"})
                    if(defaults[section][j].contains(field) && !catalog[section][j].contains(field))
                        catalog[section][j][field]=true;
        catalog["ClassEquipment"]=1;
    }
    function<void(J&)> convert=[&](J &node){
        if(node.is_object()) for(auto key:{"Kind","BonusKind"})
            if(node.contains(key) && node[key]=="Reroll Refund") node[key]="Refund and Reroll";
        if(node.is_structured()) for(auto &child:node) convert(child);
    };
    if(!defaults.empty() && !catalog["Skills"][7].contains("ThreeTechniques")){
        auto &s=catalog["Skills"][7];
        s["ThreeTechniques"]=true;
        s["Third"]=defaults["Skills"][7]["Third"];
    }
    if(!defaults.empty() && !catalog.contains("Recruits")){
        // Append after local creations. Only the new records need translated IDs.
        int firstSummon=catalog["Summons"].size();
        for(int j:{9,10}) catalog["Summons"].push_back(defaults["Summons"].at(j));
        for(int i=0;i<5;++i){
            auto c=defaults["Classes"].at(20+i);
            auto s=defaults["Skills"].at(36+i);
            for(string field:{"First","Second","Third"}) if(s.contains(field))
                for(auto &e:s[field]["Effects"]) if(e["Kind"]=="Summon" && e["Creature"]>=9)
                    e["Creature"]=firstSummon+e["Creature"].get<int>()-9;
            c["Gear"].erase(c["Gear"].end()-1); // appended below with local IDs
            c["Innates"][0]=int(catalog["Skills"].size());
            catalog["Skills"].push_back(s);
            catalog["Classes"].push_back(c);
        }
        catalog["Recruits"]=1;
    }
    if(!defaults.empty() && !catalog.contains("RecruitGear")){
        for(int i=0;i<5;++i){
            auto id=int(catalog["Gear"].size());
            catalog["Gear"].push_back(defaults["Gear"].at(48+i));
            catalog["Classes"].at(20+i)["Gear"].push_back(id);
        }
        catalog["RecruitGear"]=1;
    }
    if(!defaults.empty() && !catalog.contains("CryptRoster")){
        for(int i=28;i<34;++i)catalog["Monsters"].push_back(defaults["Monsters"].at(i));
        for(string k:{"GardenName","CryptName"})catalog["Dungeon"][0][k]=defaults["Dungeon"][0][k];
        catalog["CryptRoster"]=1;
    }
    if(!defaults.empty() && !catalog.contains("TideHeroes")){
        for(int i=0;i<5;++i){
            auto c=defaults["Classes"].at(25+i);
            c["Innates"][0]=int(catalog["Skills"].size());
            c["Gear"][0]=int(catalog["Gear"].size());
            catalog["Skills"].push_back(defaults["Skills"].at(41+i));
            catalog["Gear"].push_back(defaults["Gear"].at(53+i));
            catalog["Classes"].push_back(c);
        }
        catalog["TideHeroes"]=1;
    }
    if(!defaults.empty() && !catalog.contains("StartingGearRevision")){
        int i=0;
        for(auto &c:catalog["Classes"]){
            VI ids=c["Gear"];
            erase(ids,10);
            // Preserve custom additions and the relative order of Studio picks.
            auto trim=[&](int id){ if(ids.size()>6) erase(ids,id); };
            if(i==9) trim(8);
            if(i==19){trim(19);trim(3);}
            if(i==22) trim(9);
            if(i==24) trim(31);
            if(ids.size()<2)
                for(int id:defaults["Classes"][i<30?i:0]["Gear"])
                    if(!has(ids,id)){ids.push_back(id);break;}
            c["Gear"]=ids;
            ++i;
        }
        catalog["StartingGearRevision"]=1;
    }
    if(!defaults.empty() && !catalog.contains("MirageGauntlet")){
        int id=catalog["Gear"].size();
        catalog["Gear"].push_back(defaults["Gear"].at(58));
        auto &monk=catalog["Classes"].at(6)["Gear"];
        if(monk==J::array({24,14,6,17,20,33})) monk[4]=id;
        else monk.push_back(id); // Preserve hand-edited lists.
        catalog["MirageGauntlet"]=1;
    }
    if(!defaults.empty() && !catalog.contains("PearlRevision")){
        auto &pearl=catalog["Gear"].at(24);
        for(string key:{"Armor","Trait","desc"}) pearl[key]=defaults["Gear"][24][key];
        for(auto &c:catalog["Classes"]){
            VI ids=c["Gear"];
            if(!has(ids,24))continue;
            erase(ids,24);
            for(int id:defaults["Classes"][0]["Gear"])
                if(ids.size()<2 && !has(ids,id))ids.push_back(id);
            c["Gear"]=ids;
        }
        catalog["PearlRevision"]=1;
    }
    convert(catalog);
    if(!defaults.empty() && !catalog.contains("InnateGearAudit")){
        for(auto [animal,item]:retiredStarts){
            auto &list=catalog["Classes"].at(animal)["Gear"];
            VI ids=list;
            if(ids.size()>2 && has(ids,item) && needsRetirement(catalog,animal,item)){
                erase(ids,item);
                list=ids;
            }
        }
        catalog["InnateGearAudit"]=1;
    }
    if(!defaults.empty() && !catalog.contains("BladeworkRevision")){
        // Append after any locally authored skills. Keep both starting picks intact.
        auto &skills=catalog.at("Skills");
        catalog.at("Classes").at(0).at("Innates").push_back(int(skills.size()));
        skills.push_back(defaults.at("Skills").at(46));
        catalog["BladeworkRevision"]=1;
    }
    if(!defaults.empty() && !catalog.contains("KnightSwordRevision")){
        for(auto &s:catalog.at("Skills"))
            if(s.value("Name","")=="Bladework" && s.value("Art",-1)==67)s["Art"]=131;
        auto &sword=catalog.at("Gear").at(6);
        if(!sword.contains("Trait") && sword.value("art",-1)==67){
            sword["Trait"]="Front Pierce";
            if(sword.value("desc","")=="Front ranks get +2 damage.")
                sword["desc"]=defaults.at("Gear").at(6).at("desc");
            auto &slash=sword.at("Skill");
            if(slash.is_object() && slash.value("Front",0)==2)slash["Front"]=0;
        }
        catalog["KnightSwordRevision"]=1;
    }
    if(!defaults.empty() && !catalog.contains("ScrollsAndPotions")){
        for(int id=59;id<69;++id)catalog["Gear"].push_back(defaults.at("Gear").at(id));
        catalog["ScrollsAndPotions"]=1;
    }
    removeLongsword(catalog);
    if(!defaults.empty())wardRevision(catalog);
    return catalog;
}
void loadData() {
    defaults = readFile("data/catalog.json");
    dataSet = defaults;
    // All online peers play the same validated release snapshot. The offline
    // test fixtures keep their original data and exercise the snapshot separately.
    if(fs::exists("data/release-rules.json")){
        auto changes=J::parse(ifstream("data/release-rules.json"));
        dataSet=defaults.patch(changes);
        removeLongsword(dataSet);
        checkCatalog();
    }
    wardRevision(defaults);wardRevision(dataSet);
    releaseCatalog=dataSet;
    if(testing) dataSet=defaults;
    auto base = fs::path(getenv("APPDATA"));
    userDir = base / "Teensie Dungeons";
    savePath = userDir / "studio.json";
    if (!testing) {
        fs::create_directories(userDir);
        mute = fs::exists(userDir / "muted");
    }
    if (!testing && fs::exists(savePath))
        try {
            dataSet = readFile(savePath);
            checkCatalog();
        } catch (exception &e) {
            dataSet = releaseCatalog;
            notice = "Studio import failed • " + string(e.what());
            until = 15;
        }
    saved = dataSet;
}
void persist() {
    checkCatalog();
    if (view == Play)
        for (int i : game.party)
            for (auto p : game.u[i].bag) {
                if(coin(p.id)) continue;
                auto &old = saved["Gear"][p.id];
                require(old["w"] == gear(p.id)["w"] && old["h"] == gear(p.id)["h"] &&
                            old["LargerPack"] == gear(p.id)["LargerPack"],
                        "Resize equipped gear between runs");
            }
    if(dataSet==saved) return;
    if (!testing) {
        auto tmp = userDir / "studio.tmp", backup = userDir / "studio.json.bak";
        ofstream out(tmp);
        out << dataSet.dump();
        out.close();
        require(out.good(), "Studio write failed");
        if (fs::exists(savePath))
            fs::copy_file(savePath, backup, fs::copy_options::overwrite_existing);
        fs::rename(tmp, savePath);
    }
    if (view == Choose || view == Build)
        for (int i = 0; i < 4; i++) {
            auto &kit = game.u[i].kit;
            auto defaults = [&](VI &picks, const string &key) {
                const auto &options=cls(kit.animal).at(key);
                if(options!=saved["Classes"][kit.animal][key])
                    picks={options.at(0).get<int>(),options.at(1).get<int>()};
            };
            defaults(kit.items,"Gear");
            defaults(kit.skills,"Innates");
        }
    if (view == Play) {
        for (int i : game.party) {
            auto &h = game.u[i];
            h.refresh();
        }
        if (game.phase == Battle) {
            game.target = game.first = -1;
            game.slots.clear();
        }
        if (game.phase == Enemy) {
            for (auto &[k, row] : game.slots)
                for (int i : row)
                    game.dice[i] = 0;
            game.slots.clear();
            game.enemyCard = -1;
        }
        for (int id : game.foes) {
            auto &f = game.u[id];
            auto &a = saved["Monsters"][f.kind];
            auto &b = monster(f.kind);
            for (auto pair :
                 {pair<int *, string>{&f.armor, "Armor"}, {&f.maximum, "Health"}})
                *pair.first = max(0, *pair.first + b.value(pair.second, 0) - a.value(pair.second, 0));
            if (f.hp)
                f.hp = clamp(f.hp + b.value("Health", 0) - a.value("Health", 0), 1, max(1, f.maximum));
        }
    }
    saved = dataSet;
    toast("Studio saved");
}
enum EditMode { None, Field, Options, Editor, Catalog, DieMenu, AddStartingChoice };
EditMode mode = None;
R focus;
char buffer[2048];
bool fresh = false;
string section = "Classes";
int record = 0;
J *editingObject = nullptr;
J draftObject;
bool blockMark = false;
function<void(string)> writeValue;
function<void(int)> chooseOption;
VS choices;
#include "studio_design.hpp"
void cancel() {
    deskUI::session={};

    draftObject = nullptr;
    mode = None;
    editingObject = nullptr;
}
void change(function<void()> action) {
    try {
        action();
        persist();
        mode = None;
    } catch (exception &e) {
        dataSet = saved;
        mode = None;
        toast(e.what());
    }
}
bool mark(R r) {
    if (!studio || mode != None || blockMark)
        return false;
    // Keep editable text legible. Only the current field needs a strong outline.
    if(over(r))box(r,rgb(0xffdc72,48),gold,5,1.6f);
    else box(r,rgb(0xffdc72,12),0,5);
    if (over(r) && press) {
        press = false;
        focus = r;
        fresh = true;
        return true;
    }
    return false;
}
void field(R r, string value, function<void(string)> set) {
    if (mark(r)) {
        mode = Field;
        snprintf(buffer, sizeof buffer, "%s", value.c_str());
        writeValue = set;
    }
}
void prop(R r, J &obj, string key) {
    if (studio && mode == None) {
        auto &v = obj[key];
        field(r, v.is_string() ? v.get<string>() : v.dump(), [&obj, key](string s) {
            if (obj[key].is_string())
                obj[key] = s;
            else
                obj[key] = clamp(stoi(s),
                                 key == "PathDice" || (obj.contains("Price") && key == "Dice") ? -5 : 0, 999);
        });
    }
}
void option(R r, VS names, function<void(int)> set) {
    if (mark(r)) {
        choices = move(names);
        chooseOption = set;
        mode = Options;
    }
}
VS names(string key) {
    VS list;
    for (auto &item : dataSet[key])
        list.push_back(txt(item, key == "Gear" ? "name" : "Name"));
    return list;
}
bool gearRow(const string &label,const J &item,bool selected=false){
    auto pos=ui::GetCursorScreenPos();
    bool clicked=ui::Selectable(("##gear"+label).c_str(),selected,0,{0,32});
    if(ui::IsItemVisible()){
        auto previous=dl;
        dl=ui::GetWindowDrawList();
        icon(item.at("art").get<int>(),pos.x+16,pos.y+16,29);
        dl->AddText({pos.x+36,pos.y+16-ui::GetFontSize()/2},cream,label.c_str());
        dl=previous;
    }
    return clicked;
}
bool comboBox(string key, const VS &list, int &index,bool items=false) {
    bool changed = false;
    if (ui::BeginCombo(key.c_str(), valid(list, index) ? list[index].c_str() : "Select")) {
        for (int i = 0; i < list.size(); i++) {
            ui::PushID(i);
            if(items && i==retiredSword){ui::PopID();continue;}
            if (items ? gearRow(list[i],gear(i),i==index) : ui::Selectable(list[i].c_str(), i == index)) {
                index = i;
                changed = true;
            }
            ui::PopID();
        }
        ui::EndCombo();
    }
    return changed;
}
string fieldName(const string &key){
    static const map<string,string> labels={
        {"Front","Front rank bonus"},{"w","Width"},{"h","Height"},{"Price","Buy price"},
        {"CampHeal","Camp healing (%)"},{"Sprite","Portrait ID"},
        {"GardenName","Floor 2"},{"CryptName","Floor 3"},{"LargerPack","Bigger backpack"},
        {"CacheGold","Cache gold"},{"StewCost","Stew price"},{"StewHeal","Stew healing"},
        {"FloorHeal","Floor healing"},{"FloorHealth","HP per floor"},{"name","Name"},
        {"desc","Description"},{"Bank","Piggy bank"},{"LongRange","Backline"}};
    auto label=labels.find(key);
    return label==labels.end()?key:label->second;
}
void number(J &o,string k,int lo,int hi) {
    int v=o.value(k,0);
    deskUI::label(fieldName(k));ui::SetNextItemWidth(176);
    if(ui::InputInt(("##"+k).c_str(),&v))o[k]=clamp(v,lo,hi);
}
void stringField(J &o,string k) {
    char buf[2048];
    snprintf(buf,sizeof buf,"%s",o.value(k,"").c_str());
    deskUI::label(fieldName(k));
    auto id="##"+k;
    ui::SetNextItemWidth(-1);
    bool multiline=k=="desc" || (mode==Catalog && section=="Labels");
    if(multiline?ui::InputTextMultiline(id.c_str(),buf,sizeof buf,{-1,78},ImGuiInputTextFlags_CtrlEnterForNewLine)
                :ui::InputText(id.c_str(),buf,sizeof buf))o[k]=buf;
}
void boolField(J &o,string k) {
    bool v=o.value(k,false);
    if(ui::Checkbox(fieldName(k).c_str(),&v))o[k]=v;
}
void ruleEditor(J &t) {
    auto slots = split(txt(t, "Rule"), '&');
    auto opts = rules;
    opts.push_back("Doubles");
    for (int j = 0; j < slots.size(); j++) {
        int i = slots[j] == "Double" ? rules.size() : indexOf(rules, slots[j]);
        ui::PushID(j);
        deskUI::label("Die "+str(j+1));
        ui::SetNextItemWidth(145);
        if (comboBox("##rule", opts, i)) {
            if (i == rules.size())
                slots = {"Double", "Double"};
            else {
                if (slots[0] == "Double")
                    slots = {"Any", "Any"};
                slots[j] = opts[i];
            }
        }
        ui::SameLine();
        bool locked = t.value("LockMask", 0) & (1 << j);
        if (ui::Checkbox("Lock until Unlock or camp", &locked))
            t["LockMask"] = t.value("LockMask", 0) ^ (1 << j);
        ui::PopID();
    }
    if (deskUI::action(slots.size()==1?deskUI::Add:deskUI::Remove,slots.size() == 1 ? "Add second die" : "Remove second die")) {
        if (slots.size() == 1)
            slots.push_back(slots[0]);
        else {
            slots.resize(1);
            if (slots[0] == "Double")
                slots[0] = "Any";
            t["LockMask"] = t.value("LockMask", 0) & 1;
        }
    }
    t["Rule"] = slots[0] + (slots.size() == 2 ? "&" + slots[1] : "");
}
// Forms use the existing creature records so edits to stats and Revert stay live.
int fxForm(const J &e){
    int id=e.value("Creature",0);
    return e.at("Kind")=="Summon" && petDef(id).value("Form",false) ? id : -1;
}
void selectForm(J &e,int id){
    e["Kind"]="Summon";
    e["Creature"]=id;
    e["Target"]="Self";
    e["Dice"]=false;
    e["Amount"]=0;
}
void effectEditor(J &list, bool dice, bool consumable=false) {
    for (int j = 0; j < list.size(); j++) {
        ui::PushID(j);
        auto &e = list[j];
        deskUI::heading("Effect "+str(j+1));
        int form=fxForm(e);
        string action=form>=0 ? txt(petDef(form))+" Form" : txt(e,"Kind");
        ui::SetNextItemWidth(235);
        if(ui::BeginCombo("##action",action.c_str(),ImGuiComboFlags_HeightLarge)){
            static char query[72]{};
            if(ui::IsWindowAppearing()){query[0]=0;ui::SetKeyboardFocusHere();ui::SetScrollY(0);}
            ui::SetNextItemWidth(-1);
            ui::InputTextWithHint("##query","Find an effect",query,sizeof query);
            bool npc=mode==Catalog && (section=="Monsters" || (section=="Summons" && !draftObject.value("Form",false)));
            for(auto &[group,names]:effectGroupsMenu){
                bool heading=false;
                for(auto &name:names){
                    if(potionDiceEffect(name) && !consumable)continue;
                    if((!dice || npc) && (name=="Give" || name=="Reroll and Give" || refundsDice(name)))continue;
                    if(!deskUI::match(name,query))continue;
                    if(!heading){ui::SeparatorText(group.c_str());heading=true;}
                    if(ui::Selectable(name.c_str(),name==action)){
                        if(form>=0){
                            e["Creature"]=0;
                            e["Target"]="Target";
                            e["Amount"]=1;
                        }
                        e["Kind"]=name;
                        if(potionDiceEffect(name)){
                            e["Target"]="Self";e["Dice"]=false;e["Amount"]=name=="Midas"?3:1;
                        }
                        if(name=="Give"||name=="Reroll and Give") e["Target"]="Target";
                        if(name=="Give" || name=="Reroll and Give" || refundsDice(name)){
                            e["Amount"]=1;e["Dice"]=false;
                        }
                        if(refundsDice(name)) e["Target"]="Self";
                    }
                    if(ui::IsItemHovered()) ui::SetTooltip("%s",keywordHelp(name).c_str());
                }
            }
            if(!npc){
                bool formHeading=false;
                for(int id=0;id<dataSet["Summons"].size();++id){
                    auto &spec=petDef(id);
                    if(!spec.value("Form",false) || !deskUI::match(txt(spec)+" Form",query))continue;
                    if(query[0] && !formHeading){ui::SeparatorText("Forms");formHeading=true;}
                    ui::PushID(id);
                    if(ui::Selectable((txt(spec)+" Form").c_str(),id==form))selectForm(e,id);
                    if(ui::IsItemHovered())ui::SetTooltip("%s",keywordHelp("Become").c_str());
                    ui::PopID();
                }
            }
            ui::EndCombo();
        }
        ui::SameLine();
        form=fxForm(e);
        int to=indexOf(targets,txt(e,"Target"));
        bool loan=e["Kind"]=="Give" || e["Kind"]=="Reroll and Give";
        bool refund=refundsDice(txt(e,"Kind"));
        if(form>=0){
            auto &spec=petDef(form);
            ui::TextColored(ui::ColorConvertU32ToFloat4(mint),"%s   /   %d HP   /   %d Armor   /   %d D6",
                to==1?"Self":txt(e,"Target").c_str(),spec.value("Health",0),spec.value("Armor",0),spec.value("Dice",1));
        }else if(potionDiceEffect(txt(e,"Kind"))){
            bool midas=e["Kind"]=="Midas";
            ui::TextUnformatted(midas?"Self • Gold per die":"Self • Golden sixes");
            ui::SameLine();ui::SetNextItemWidth(120);
            int amount=e.value("Amount",1);
            if(ui::InputInt("##amount",&amount))e["Amount"]=clamp(amount,1,midas?99:6);
        }else if(loan || refund){
            ui::TextColored(ui::ColorConvertU32ToFloat4(mint),"%s",loan?"Any Ally":"Self");
        }else{
            ui::SetNextItemWidth(174);
            static const VS normal={"Selected target","Self","All allies","All enemies","Others"};
            static const VS opposed={"Selected target","Self","All enemies","All allies","Others"};
            if(comboBox("##applies",mode==Catalog && section=="Monsters"?opposed:normal,to))
                e["Target"]=targets[to];
            ui::SameLine();
            ui::AlignTextToFramePadding();ui::TextUnformatted("Amount");ui::SameLine();
            ui::SetNextItemWidth(141);
            int value=e.value("Amount",0);
            if(ui::InputInt("##amount",&value))e["Amount"]=clamp(value,e["Kind"]=="Damage" && dice?-6:0,99);
            if(dice) {
                bool add=e.value("Dice",false);
                if(ui::Checkbox("Add slotted dice",&add)) e["Dice"]=add;
            }
        }
        if(ui::IsItemHovered()) ui::SetTooltip("%s",keywordHelp(form>=0?"Become":txt(e,"Kind")).c_str());
        if (e["Kind"] == "Combo") {
            static const VS bonuses=[]{
                VS opts;
                for(auto &v:effects) if(!potionDiceEffect(v) && !refundsDice(v) && v!="Combo" && v!="Give" && v!="Reroll and Give" && v!="Share Skill") opts.push_back(v);
                return opts;
            }();
            int i=indexOf(bonuses,txt(e,"BonusKind"));
            if (comboBox("Bonus", bonuses, i))
                e["BonusKind"] = bonuses[i];
        }
        if (e["Kind"] == "Multi Hit")
            number(e, "Hits", 1, 20);
        if (e["Kind"] == "Summon" && form<0) {
            VS creatures;
            VI ids;
            for(int id=0;id<dataSet["Summons"].size();++id){
                if(petDef(id).value("Form",false))continue;
                ids.push_back(id);
                creatures.push_back(txt(petDef(id)));
            }
            int i=indexOf(ids,e.value("Creature",0));
            if(comboBox("Creature",creatures,i))e["Creature"]=ids[i];
        }
        if(dice && form<0 && !loan && !refund && e["Kind"]!="Combo" && e["Kind"]!="Summon" && e["Kind"]!="Multi Hit")ui::SameLine(365);
        if (j > 0) {
            if (deskUI::action(deskUI::Up,"Move up"))swap(list[j],list[j-1]);
            ui::SameLine();
        }
        bool remove = deskUI::action(deskUI::Remove,"Remove");
        ui::PopID();
        if (remove) {
            list.erase(j);
            break;
        }
    }
    ui::Spacing();
    if (deskUI::action(deskUI::Add,"Add effect"))
        list.push_back(J{{"Kind", "Damage"},
                         {"Target", "Target"},
                         {"Amount", 1},
                         {"Dice", false},
                         {"Hits", 2},
                         {"Creature", 0},
                         {"BonusKind", "Damage"}});
}
void techEditor(J &t,bool innate=false) {
    stringField(t,"Name");
    bool enemy=mode==Catalog && section=="Monsters";
    ui::PushFont(studioFont);
    bool open=ui::BeginTabBar("techPages",ImGuiTabBarFlags_FittingPolicyScroll);
    ui::PopFont();
    if(!open)return;
    if(ui::BeginTabItem("Effects",nullptr,deskUI::session.jump?ImGuiTabItemFlags_SetSelected:0)){
        bool target=any_of(t["Effects"].begin(),t["Effects"].end(),[](auto &e){return e.at("Target")=="Target";});
        if(!givesDie(t) && target){
            deskUI::label("Selected target");
            int side=t.value("Friendly",false)?1:0;
            ui::SetNextItemWidth(176);
            if(comboBox("##side",enemy?VS{"Ally","Enemy"}:VS{"Enemy","Ally"},side))t["Friendly"]=side==1;
        }
        if (!friendly(t)) {
            deskUI::label("Range");
            int range=t.value("Melee",false)?1:t.value("LongRange",false)?2:0;
            ui::SetNextItemWidth(222);
            if(comboBox("##range",{"Any rank","Frontline (1-2)","Backline (3-4)"},range)){
                t["Melee"]=range==1;t["LongRange"]=range==2;
            }
        }
        effectEditor(t["Effects"],true);
        if(givesDie(t) && t.value("LockMask",0))deskUI::hint("Clear the lock on the Dice tab to lend a die.");
        ui::EndTabItem();
    }
    if(ui::BeginTabItem("Dice")){
        deskUI::heading("Activation");
        deskUI::label("Uses per round");
        int uses=t.value("Uses",1);
        ui::SetNextItemWidth(176);
        if(comboBox("##uses",{"Unlimited","Once","Twice"},uses))t["Uses"]=uses;
        ruleEditor(t);
        deskUI::heading("Position");
        number(t,"Front",0,99);
        ui::EndTabItem();
    }
    if(ui::BeginTabItem("Sound & text")){
        VS choices = {"Automatic", "Silent"};
        choices.insert(choices.end(), combatPools.begin(), combatPools.end());
        for (const auto &[id, layers] : fx::live.pools)
            if (!has(choices, id))
                choices.push_back(id);
        int index = indexOf(choices, t.value("Sound", "Automatic"));
        deskUI::label("Sound pool");
        ui::SetNextItemWidth(295);
        if (comboBox("##pool", choices, index)) {
            if (index == 0)
                t.erase("Sound");
            else
                t["Sound"] = choices[index];
        }
        ui::SameLine();
        ui::BeginDisabled(index < 2 || mute);
        if (deskUI::action(deskUI::PlaySound,"Preview") && index >= 2)
            sound(choices[index]);
        ui::EndDisabled();
        ui::TextDisabled("Automatic follows the effects. A custom sound plays once.");
        stringField(t, "Caption");
        ui::TextDisabled("Use {die} for live values. Blank uses effect text.");

        ui::EndTabItem();
    }
    if(innate && ui::BeginTabItem("Runeforge")){
        auto &base=t;
        ui::PushID("upgrade");
        bool custom=base.contains("Runeforge");
        if(ui::Checkbox("Custom upgraded technique",&custom)){
            if(custom)base["Runeforge"]=runeVersion(base);
            else base.erase("Runeforge");
        }
        if(custom){
            ui::TextWrapped("This version replaces the basic technique for the rest of the run.");
            techEditor(base["Runeforge"],false);
        }else{
            auto t=runeVersion(base);
            ui::TextWrapped("Automatic    %s / %s / %s",txt(t).c_str(),txt(t,"Rule").c_str(),
               t.value("Uses",1)==0?"Unlimited":t.value("Uses",1)==2?"Twice per round":"Once per round");
        }
        ui::PopID();
        ui::EndTabItem();
    }
    ui::EndTabBar();
}
const VS bonusKeys = {"Health", "Dice", "Armor", "Rerolls", "PathDice"};
const VS bonusNames = {"Max HP", "Dice per turn", "Armor", "Rerolls per turn", "Path dice"};
string bonuses(const J &g) {
    string out;
    for (int i = 0; i < bonusKeys.size(); ++i) {
        int n = g.value(bonusKeys[i], 0);
        if (n)
            out += string(out.empty() ? "" : ", ") + (n > 0 ? "+" : "") + str(n) + " " +
                   (abs(n)!=1 ? bonusNames[i] : i==1 ? "Die per turn" : i==3 ? "Reroll per turn" : i==4 ? "Path die" : bonusNames[i]);
    }
    return out;
}
bool blankCardText(const string &s) {
    return s.find_first_not_of(" \t\r\n\f\v")==string::npos;
}
string desc(const J &g);
void gearEffects(J &g) {
    if (!g["Use"].empty()){
        deskUI::hint("This item is consumed on use. Edit its effects on the Consumable tab.");
        return;
    }
    deskUI::heading("Passive ability");
    string trait=g.value("Trait","");
    auto label=[&](const J &entry){return txt(entry,"name");};
    string chosen="None";
    for(auto &entry:defaults["Gear"]) if(!trait.empty() && entry.value("Trait","")==trait) chosen=label(entry);
    if(ui::BeginCombo("##ability",chosen.c_str())){
        if(ui::Selectable("None",trait.empty())){
            g.erase("Trait");
        }
        for(auto &entry:defaults["Gear"]) if(entry.contains("Trait")){
            if(gearRow(label(entry),entry,entry["Trait"]==trait)){
                g["Trait"]=entry["Trait"];
            }
            if(ui::IsItemHovered()) ui::SetTooltip("%s",txt(entry,"desc").c_str());
        }
        ui::EndCombo();
    }
    if(g.contains("Trait")) ui::TextWrapped("%s",desc(g).c_str());
    deskUI::heading("Attribute bonuses");
    for (int i = 0; i < bonusKeys.size(); ++i) {
        auto key = bonusKeys[i];
        int v = g.value(key, 0);
        if (!v) continue;
        ui::PushID(i);
        ui::SetNextItemWidth(205);
        if (ui::BeginCombo("##bonus", bonusNames[i].c_str())) {
            for (int j = 0; j < bonusKeys.size(); ++j)
                if (!g.value(bonusKeys[j], 0) && ui::Selectable(bonusNames[j].c_str())) {
                    g[key] = 0;
                    g[bonusKeys[j]] = clamp(v, j == 1 || j == 4 ? -5 : 1, j == 1 || j == 4 ? 10 : 999);
                }
            ui::EndCombo();
        }
        ui::SameLine();
        ui::SetNextItemWidth(125);
        if (ui::InputInt("##amount", &v))
            g[key] = clamp(v, i == 1 || i == 4 ? -5 : 0, i == 1 || i == 4 ? 10 : 999);
        ui::SameLine();
        if (deskUI::action(deskUI::Remove,"Remove")) g[key] = 0;
        ui::PopID();
    }
    if (ui::BeginCombo("##addBonus", "+ Add equipment effect")) {
        for (int i = 0; i < bonusKeys.size(); ++i)
            if (!g.value(bonusKeys[i], 0) && ui::Selectable(bonusNames[i].c_str()))
                g[bonusKeys[i]] = 1;
        ui::EndCombo();
    }

}
void gearButton(J &g, float x, float y) {
    if (!studio || mode != None) return;
    R b = center(x, y, 40, 23);
    box(b, rgb(0x43335a), gold, 5);
    text("FX", x, y, 15, gold);
    if (mark(b)) {
        editingObject = &g;
        draftObject = g;
        deskUI::session={};
        mode = Editor;
    }
}
void iconPicker(J &value){
    auto tile=[](int id){
        ui::PushID(id);
        auto pos=ui::GetCursorScreenPos();
        bool clicked=ui::Button("##icon",{44,44});
        auto previous=dl;
        dl=ui::GetWindowDrawList();
        icon(id,pos.x+22,pos.y+22,38);
        dl=previous;
        ui::PopID();
        return clicked;
    };
    if(tile(value.get<int>())) ui::OpenPopup("Choose icon");
    ui::SameLine();
    ui::TextUnformatted("Choose icon");
    if(ui::BeginPopup("Choose icon")){
        for(int id=0;id<=141;++id){
            if(id%11) ui::SameLine();
            if(tile(id)){value=id;ui::CloseCurrentPopup();}
        }
        ui::EndPopup();
    }
}
void swapTechniques(J &s,int skillId){
    swap(s.at("First"),s.at("Second"));
    // Mirage follows Flurry even when its name or Runeforge version changes.
    if(skillId==15){
        if(s.value("FlurrySecond",false))s.erase("FlurrySecond");
        else s["FlurrySecond"]=true;
    }
}
void setTriple(J &s,bool on){
    if(on && !s.contains("Third")){
        s["Third"]=defaults["Skills"][7]["Third"];
        auto &t=s["Third"];t["Name"]="New technique";t["Rule"]="Any";
        t["Effects"][0]["Target"]="Target";
    }
    s["ThreeTechniques"]=on;
}
namespace deskUI {
VS pages(const J &obj){
    if(mode==Catalog && section=="Labels")return {"Text overrides"};
    if(obj.contains("Innates"))return {"Profile","Innate skills","Starting gear"};
    if(obj.contains("First")){
        VS tabs={"Details","Technique 1","Technique 2"};
        if(triple(obj))tabs.push_back("Technique 3");
        return tabs;
    }
    if(obj.contains("Skill"))return {"Details","Passives","Technique","Consumable"};
    if(obj.contains("CampHeal"))return {"Floor settings","Encounters"};
    if(obj.contains("Techniques"))return obj.contains("Effects")?VS{"Stats","Techniques","Other effects"}:VS{"Stats","Techniques"};
    return {"Details"};
}
void choicesEditor(J &obj,bool items){
    auto &v=obj[items?"Gear":"Innates"];
    auto opts=names(items?"Gear":"Skills");
    heading(items?"Starting equipment":"Innate skills");
    hint("The first two are equipped by default. Move a choice to change the order.");
    for(int i=0;i<v.size();++i){
        ui::PushID(i);
        int id=v[i];
        auto pos=ui::GetCursorScreenPos();
        auto previous=dl;dl=ui::GetWindowDrawList();
        icon(items?int(gear(id)["art"]):int(skill(id)["Art"]),pos.x+19,pos.y+19,36);
        dl=previous;
        ui::Dummy({40,38});ui::SameLine();ui::SetNextItemWidth(268);
        if(comboBox("##pick",opts,id,items)){
            int j=indexOf(v,id);
            if(j>=0)swap(v[i],v[j]);else v[i]=id;
        }
        ui::SameLine();ui::BeginDisabled(i==0);
        if(action(Up,"Up",72))swap(v[i],v[i-1]);
        ui::EndDisabled();ui::SameLine();
        ui::BeginDisabled(i+1==v.size());
        if(action(Down,"Down",94))swap(v[i],v[i+1]);
        ui::EndDisabled();ui::SameLine();
        ui::BeginDisabled(v.size()<=2);
        bool remove=action(Remove,"Remove");
        ui::EndDisabled();ui::PopID();
        if(remove){v.erase(i);break;}
        if(i==1)ui::Separator();
    }
    ui::SetNextItemWidth(315);
    if(ui::BeginCombo("##add",items?"Add equipment":"Add innate")){
        for(int i=0;i<opts.size();++i)if((!items || i!=retiredSword) && !has(v,i)){
            ui::PushID(i);
            if(items?gearRow(opts[i],gear(i)):ui::Selectable(opts[i].c_str()))v.push_back(i);
            ui::PopID();
        }
        ui::EndCombo();
    }
}
void priorityEditor(J &obj){
    auto &v=obj["Techniques"];
    bool form=obj.value("Form",false);
    heading(form?"Form techniques":"Technique priority");
    if(!form)hint("The first usable technique goes first.");
    auto &i=session.tech;
    i=clamp(i,0,int(v.size())-1);
    VS opts;
    for(int j=0;j<v.size();++j)opts.push_back(str(j+1)+"   "+txt(v[j]));
    ui::SetNextItemWidth(237);
    comboBox("##order",opts,i);
    if(!form){
        ui::SameLine();ui::BeginDisabled(i==0);
        if(action(Up,"Earlier")){swap(v[i],v[i-1]);--i;}
        ui::EndDisabled();ui::SameLine();ui::BeginDisabled(v.size()<2);
        if(action(Remove,"Remove")){v.erase(i);i=max(0,i-1);}
        ui::EndDisabled();ui::SameLine();ui::BeginDisabled(v.size()>=4);
        if(action(Add,"Add")){i=v.size();v.push_back(defaults["Monsters"][0]["Techniques"][1]);v[i]["Name"]="New technique";}
        ui::EndDisabled();
    }
    ui::Separator();ui::PushID(i);techEditor(v[i]);ui::PopID();
}
void objectEditor(J &obj,const string &page) {
    if(page=="Text overrides"){
        static char filter[80]{};
        ui::SetNextItemWidth(-1);ui::InputTextWithHint("##labels","Filter original or replacement text",filter,sizeof filter);
        if(obj.empty())hint("Click a label on a game screen to create your first override.");
        for(auto &[key,value]:obj.items()){
            if(!match(key,filter) && !match(value.get<string>(),filter))continue;
            ui::PushID(key.c_str());
            ui::TextWrapped("%s",key.c_str());
            char buf[2048];snprintf(buf,sizeof buf,"%s",value.get_ref<const string&>().c_str());
            ui::SetNextItemWidth(505);
            if(ui::InputText("##replacement",buf,sizeof buf))value=buf;
            ui::SameLine();bool remove=action(Restore,"Restore");ui::PopID();
            if(remove){obj.erase(key);break;}
        }
        return;
    }
    if(page=="Encounters"){
        ui::SeparatorText("Floor encounters");
        ui::TextWrapped("Add formations by floor and difficulty. Empty pools use random enemies.");
        if(deskUI::action(deskUI::Add,"Add encounter"))obj["Encounters"].push_back(J{{"Floor",1},{"Major",false},{"Units",VI{4}}});
        if(!obj.contains("Encounters"))return;
        auto &rows=obj["Encounters"];
        for(int i=0;i<rows.size();++i){
            ui::PushID(i+9000);
            auto &row=rows[i];int floor=row["Floor"];bool major=row["Major"];
            ui::SetNextItemWidth(135);
            if(ui::InputInt("Floor",&floor))row["Floor"]=clamp(floor,1,999);
            ui::SameLine();if(ui::Checkbox("Major",&major))row["Major"]=major;
            ui::SameLine();if(deskUI::action(deskUI::Remove,"Remove encounter")){rows.erase(i--);ui::PopID();continue;}
            auto &units=row["Units"];
            for(int j=0;j<units.size();++j){
                ui::PushID(j);
                if(ui::BeginCombo("Enemy",txt(monster(units[j])).c_str())){
                    for(int m=0;m<dataSet["Monsters"].size();++m)
                        if(ui::Selectable(txt(monster(m)).c_str(),units[j]==m)) units[j]=m;
                    ui::EndCombo();
                }
                ui::SameLine();if(units.size()>1 && ui::Button("-"))units.erase(j--);
                ui::PopID();
            }
            if(units.size()<4 && deskUI::action(deskUI::Add,"Add enemy"))units.push_back(4);
            ui::Separator();ui::PopID();
        }
    }
    else if(page=="Floor settings"){
        heading("Floor names");
        for(string k:{"Name","GardenName","CryptName"})if(obj.contains(k))stringField(obj,k);
        heading("Recovery and rewards");
        for(string k:{"CampHeal","FloorHeal","FloorHealth","CacheGold","StewCost","StewHeal"})
            if(obj.contains(k))number(obj,k,0,k=="CampHeal"?100:999);
    }else if(page=="Innate skills" || page=="Starting gear")choicesEditor(obj,page=="Starting gear");
    else if(page=="Passives")gearEffects(obj);
    else if(page=="Consumable" || page=="Other effects"){
        bool item=page=="Consumable";
        heading(item?"On use":"Additional effects");
        if(item && (obj["Bank"] || obj["LargerPack"] || !obj["Skill"].is_null() || !bonuses(obj).empty())){
            hint("Remove the technique, bonuses or special inventory behavior before making a consumable.");
            return;
        }
        if(item){
            hint("Adding an effect makes this item single use.");
            if(!obj["Use"].empty())boolField(obj,"Potion");
        }
        effectEditor(obj[item?"Use":"Effects"],false,item);
    }else if(page=="Technique"){
        if(obj["Bank"] || obj["LargerPack"] || !obj["Use"].empty()){
            hint("A bank, backpack upgrade or consumable cannot grant a technique.");return;
        }
        auto &v=obj["Skill"];
        if(v.is_null()){
            hint("Add a technique to give the wearer a playable card.");
            if(action(Add,"Grant technique")){v=defaults["Monsters"][0]["Techniques"][1];v["Name"]="New technique";}
        }else{
            techEditor(v);
            if(action(Remove,"Remove technique"))v=nullptr;
        }
    }else if(page=="Techniques")priorityEditor(obj);
    else if(obj.contains("First") && session.tab>0){
        auto &v=obj[session.tab==1?"First":session.tab==2?"Second":"Third"];
        techEditor(v,true);
    }else{
        bool item=obj.contains("Skill");
        heading(item?"Item details":obj.contains("First")?"Skill details":"Identity");
        stringField(obj,item?"name":"Name");
        if(obj.contains("Title"))stringField(obj,"Title");
        if(obj.contains("Art") || obj.contains("art")){label("Artwork");iconPicker(obj[item?"art":"Art"]);}
        if(obj.contains("First")){
            bool on=triple(obj);
            heading("Card layout");
            if(action(Redo,"Swap techniques 1 and 2",278))swapTechniques(obj,record);
            if(ui::Checkbox("Include a third technique",&on))setTriple(obj,on);
            hint("Open a technique tab to edit its dice, effects and Runeforge upgrade.");
        }
        if(item){
            stringField(obj,"desc");
            if(blankCardText(obj.value("desc",""))) ui::TextWrapped("Auto: %s",desc(obj).c_str());
            else hint("Clear the description to generate it from the card's effects.");
            heading("Shop and backpack");
            number(obj,"Price",1,999);number(obj,"w",1,2);number(obj,"h",1,3);
            if(obj["w"].get<int>()*obj["h"].get<int>()>4)hint("Reduce the footprint to four squares or fewer.");
            if(ui::CollapsingHeader("Special inventory rules")){boolField(obj,"Bank");boolField(obj,"LargerPack");}
        }
        if(obj.contains("First") || (item && !obj["Skill"].is_null())){
            bool spell=obj.value("Spell",false);
            if(ui::Checkbox("Spell (triggers Prism Buckler)",&spell))obj["Spell"]=spell;
        }
        if(obj.contains("Health") && !item){
            heading("Base attributes");
            for(string k:{"Health","Dice","Armor","Power","Floor"})if(obj.contains(k))
                number(obj,k,k=="Health" || k=="Dice"?1:0,k=="Dice"?10:999);
            if(obj.contains("Sprite") && !obj.contains("Atlas")){
                if(obj.contains("Innates")){
                    auto opts=names("Classes");
                    opts.resize(heroSpriteCount);
                    if(record<20)opts.insert(opts.begin(),"Original portrait");
                    int sprite=obj.value("Sprite",-1)+(record<20);
                    label("Portrait");
                    if(comboBox("##portrait",opts,sprite))obj["Sprite"]=sprite-(record<20);
                }else number(obj,"Sprite",0,heroSpriteCount-1);
            }
        }
    }
}
}
// Commit after drawing all cards so a failed save cannot invalidate live card references.
J *pendingUseCycle = nullptr, *pendingMelee = nullptr;
int selectedSlot = 0;
void slotDropdown(J &tech, int slot, R bounds) {
    if (blockMark || mode != None) return;
    float x = bounds.x + bounds.w - 5, y = bounds.y + bounds.h - 4;
    circle(x, y, 7, rgb(0x30283e));
    dl->AddTriangleFilled({x - 4, y - 2}, {x + 4, y - 2}, {x, y + 3}, gold);
    bounds.w += 2;
    bounds.h += 2;
    if (mark(bounds)) {
        mode = DieMenu;
        editingObject = &tech;
        selectedSlot = slot;
    }
}
void dieMenu() {
    auto &tech = *editingObject;
    auto parts = split(txt(tech, "Rule"), '&');
    int j = selectedSlot, mask = tech.value("LockMask", 0);
    bool pair = parts[0] == "Double", locked = mask & (1 << j);
    float x = clamp(focus.cx() - 124, 6.f, 1186.f);
    float y = focus.y + focus.h + 5;
    if (y + 232 > 894) y = focus.y - 237;
    box({x, y, 248, 232}, rgb(0x211d32), gold, 12, 2);
    text("Die " + str(j + 1) + " requirement", x + 124, y + 19, 19, gold);
    auto pick = [&](R r, string label, bool selected) {
        box(r, selected ? gold : over(r) ? rgb(0x605277) : rgb(0x39354e), 0, 6);
        text(label, r.cx(), r.cy(), 17, selected ? brown : cream, r.w - 6);
        return press && over(r);
    };
    bool apply = false;
    for (auto &rule : rules) {
        int i = indexOf(rules, rule);
        bool face = i >= 5;
        R r = {x + 10 + (face ? (i - 5) * 39.f : i * 46.f), y + (face ? 77 : 39),
               face ? 34.f : 43.f, 32};
        if (pick(r, rule, parts[j] == rule)) {
            if (pair) parts = {"Any", "Any"};
            parts[j] = rule;
            apply = true;
        }
    }
    if (pick({x + 10, y + 115, 228, 32}, "Doubles", pair)) {
        parts = {"Double", "Double"};
        apply = true;
    }
    if (pick({x + 10, y + 153, 228, 32}, parts.size() == 1 ? "+ Add second die" : "Remove this die", false)) {
        if (parts.size() == 1)
            parts.push_back(parts.front());
        else {
            parts = {pair ? "Any" : parts[1 - j]};
            mask = (mask >> (1 - j)) & 1;
        }
        apply = true;
    }
    if (pick({x + 10, y + 191, 228, 32}, locked ? "Unlock this die" : "Lock until Unlock or camp", locked)) {
        mask ^= 1 << j;
        apply = true;
    }
    if (apply) {
        change([&] {
            tech["LockMask"] = mask;
            tech["Rule"] = parts[0] + (parts.size() == 2 ? "&" + parts[1] : "");
        });
        cancel();
    } else if (press && !over({x, y, 248, 232}))
        cancel();
    press = false;
}
string info(J &,int);
string targetLine(const J &,bool);
void creature(int,float,float,float,float,Ink,float);
void techniqueText(J &,float,float,float,bool,VI,float,int,bool);
namespace deskUI {
void previewRule(J &t,int slot){
    auto parts=split(txt(t,"Rule"),'&');
    slot=clamp(slot,0,int(parts.size())-1);
    heading("Die "+str(slot+1)+" requirement");
    auto pick=[&](string option){
        if(option=="Doubles")parts={"Double","Double"};
        else{
            if(parts[0]=="Double")parts={"Any","Any"};
            parts[slot]=option;
        }
        t["Rule"]=parts[0]+(parts.size()>1?"&"+parts[1]:"");
        ui::CloseCurrentPopup();
    };
    for(int i=0;i<=rules.size();++i){
        string option=i==rules.size()?"Doubles":rules[i];
        if(i%3)ui::SameLine();
        bool selected=parts[slot]==(option=="Doubles"?"Double":option);
        if(selected)ui::PushStyleColor(ImGuiCol_Button,rgb(0x287e76));
        if(ui::Button(option.c_str(),{89,37}))pick(option);
        if(selected)ui::PopStyleColor();
    }
    int mask=t.value("LockMask",0);
    bool locked=mask&(1<<slot);
    if(ui::Checkbox("Lock until Unlock or camp",&locked))t["LockMask"]=mask^(1<<slot);
    bool pair=parts.size()==2;
    if(action(pair?Remove:Add,pair?"Remove this die":"Add second die")){
        if(pair){
            t["Rule"]=parts[0]=="Double"?"Any":parts[1-slot];
            t["LockMask"]=(mask>>(1-slot))&1;
        }else t["Rule"]=parts[0]+"&"+parts[0];
        ui::CloseCurrentPopup();
    }
}
}
void studioPreview(float x,float y,J &obj,bool catalog){
    auto *previous=dl;
    dl=ui::GetWindowDrawList();
    if(catalog && (section=="Labels" || section=="Dungeon")){
        box(center(x,y+322,316,644),deskUI::surface,deskUI::edge,16);
        if(section=="Labels"){
            text("Text overrides",x,y+44,24,gold);
            text(str(obj.size())+" custom labels",x,y+95,21,cream);
        }else{
            text("Adventure",x,y+44,25,gold);
            for(int i=0;i<3;++i){
                auto key=i==0?"Name":i==1?"GardenName":"CryptName";
                int n=0;
                if(obj.contains("Encounters"))for(auto &r:obj["Encounters"])if(r["Floor"]==i+1)++n;
                text("Floor "+str(i+1),x,y+108+i*150,18,mint);
                text(obj.value(key,""),x,y+143+i*150,24,cream,278);
                text(n?str(n)+" custom encounters":"Random encounters",x,y+178+i*150,19,deskUI::soft);
            }
        }
        dl=previous;return;
    }
    bool isGear=obj.contains("Skill");
    string heading=catalog && section=="Labels"?"Labels":obj.value("Name",obj.value("name",section));
    box(center(x,y+322,316,644),rgb(0x1c182a),rgb(0x615574),16);
    text("LIVE PREVIEW",x,y+31,18,gold);
    int art=obj.value("Art",obj.value("art",11));
    if(catalog && section=="Classes") portrait(obj.value("Sprite",-1)<0?record:obj.value("Sprite",0),x,y+117,117);
    else if(catalog && section=="Summons" && obj.value("Decoy",false))
        portrait(obj.value("Sprite",23),x,y+116,116,0,1,rgb(0xc2a7ff,190));
    else if(obj.contains("Atlas") && catalog && (section=="Monsters"||section=="Summons")) creature(obj["Atlas"],x,y+116,118,0,0xffffffff,1);
    else if(catalog && section=="Monsters")icon(4+record,x,y+116,115,0,true);
    else if(catalog && section=="Summons")icon(obj.value("Art",obj.value("Sprite",11)),x,y+116,108);
    else icon(art,x,y+116,104);
    text(heading,x,y+206,26,cream,286);
    float top=y+235;
    int panelIndex=0;
    auto panel=[&](J &t){
        if(t.is_null() || !t.contains("Effects") || top>y+545) return;
        int index=panelIndex++;
        auto &state=deskUI::session;
        int tab=isGear?2:obj.contains("First")?index+1:obj.contains("Techniques")?1:0;
        bool selected=state.tab==tab && (!obj.contains("Techniques") || state.tech==index);
        ui::PushID(6000+index);
        ui::SetCursorScreenPos({x-144,top});
        ui::InvisibleButton("##preview",{288,88});
        bool hot=ui::IsItemHovered();
        bool pair=txt(t,"Rule").find('&')!=string::npos;
        float size=pair?26.f:32.f;
        int slot=-1;
        for(int i=0;i<(pair?2:1);++i){
            auto r=center(x-120,top+44+(pair?(i?14.f:-14.f):0.f),size+2,size+2);
            if(hot && over(r))slot=i;
        }
        if(ui::IsItemClicked()){
            state.tab=tab;state.tech=index;state.jump=true;
            if(slot>=0){
                state.previewSlot=slot;
                ui::OpenPopup("Requirements");
            }
        }
        if(ui::BeginPopup("Requirements")){
            deskUI::previewRule(t,state.previewSlot);
            ui::EndPopup();
        }
        ui::PopID();
        box({x-144,top,288,88},rgb(hot?0xfff6de:0xffefca),hot?gold:selected?mint:rgb(0xc78f55),12,hot||selected?4:2);
        text(txt(t),x+17,top+17,20,brown,180);
        need(t,x-120,top+44,txt(t,"Rule").find('&')==string::npos?32:26,true);
        if(slot>=0)box(center(x-120,top+44+(pair?(slot?14.f:-14.f):0.f),size+3,size+3),0,rgb(0x14866d),7,3);
        if(!t["Effects"].empty()) techniqueText(t,x+17,top+42,238,true,{},17,0,catalog && section=="Monsters");
        else text("Add an effect",x+17,top+52,17,brown);
        if(t.value("Uses",1)==2) text("x2",x+124,top+16,15,brown);
        if(!t.value("Uses",1)) for(int side:{-1,1}) dl->AddCircle({x+124+side*4,top+16},4.4f,brown,20,2);

        top+=triple(obj)?93:98;
    };
    if(isGear){
        panel(obj["Skill"]);
        gearText(desc(obj),x,top+22,17,mint,274,2);
        int cols=obj.value("w",1),rows=obj.value("h",1);
        for(int j=0;j<rows;j++)for(int i=0;i<cols;i++)
            box(center(x+(i-(cols-1)*.5f)*41,top+114+j*41,37,37),rgb(0x396048),mint,6);
        text(str(obj.value("w",1))+" x "+str(obj.value("h",1))+"    "+str(obj.value("Price",0))+" gold",x,top+58,19,gold,265);
    }else if(obj.contains("First")){
        panel(obj["First"]);panel(obj["Second"]);if(triple(obj))panel(obj["Third"]);
        text("Available to",x,top+26,18,gold);
        int j=0;
        for(int i=0;i<dataSet["Classes"].size() && j<8;++i)
            if(has(cls(i).at("Innates"),record)){
                if(triple(obj))portrait(i,x-101+(j%4)*68,top+65+45*(j/4),43);
                else portrait(i,x-101+(j%4)*68,top+79+69*(j/4),60);
                ++j;
            }
        if(!j) text("No starting classes",x,top+68,18,cream);
    }else if(obj.contains("Techniques")){
        for(auto &t:obj["Techniques"]) panel(t);
    }else if(obj.contains("Rule")){
        panel(obj);
        for(auto &e:obj["Effects"]){
            string desc=keywordHelp(txt(e,"Kind"));
            if(desc.empty())continue;
            auto *f=ui::GetFont();
            float h=f->CalcTextSizeA(17,10000,270,desc.c_str()).y;
            if(top+h>y+620)break;
            dl->AddText(f,17,{x-135,top+10},cream,desc.c_str(),nullptr,270);
            top+=h+18;
        }
    }else if(obj.contains("Health")){
        text(str(obj.value("Health",0))+" HP",x,top+23,25,mint);
        int n=obj.value("Dice",0);
        float w=min(44.f,265.f/max(1,n));
        for(int i=0;i<n;++i)die(x+(i-(n-1)*.5f)*w,top+80,w*.78f,6,{},false,classHue(record));
        if(obj.contains("Innates")){
            auto link=[&](int id,bool item,float cx,float cy,float size){
                auto &entry=item?gear(id):skill(id);
                ui::PushID(item?"gearLink":"skillLink");ui::PushID(id);
                ui::SetCursorScreenPos({cx-size/2-3,cy-size/2-3});
                if(ui::InvisibleButton("##open",{size+6,size+6})){
                    deskUI::linkedChoice=id;deskUI::linkedGear=item;
                }
                bool hot=ui::IsItemHovered();
                if(hot){
                    box(center(cx,cy,size+6,size+6),rgb(0xffda72,38),gold,9);
                    ui::SetTooltip("Edit %s",txt(entry,item?"name":"Name").c_str());
                }
                icon(entry[item?"art":"Art"],cx,cy,size);
                ui::PopID();ui::PopID();
            };
            int j=0;
            for(int id:obj["Innates"]){
                if(j==8)break;
                link(id,false,x-100+(j%4)*67,top+170+58*(j/4),52);
                ++j;
            }
            text("Innate skills",x,top+127,19,gold);
            float row=top+(j>4?275:238);
            text("Starting gear",x,row,19,gold);
            int g=0;
            for(int id:obj["Gear"]){
                if(g==8)break;
                link(id,true,x-100+(g%4)*67,row+42+54*(g/4),45);++g;
            }
        }
    }
    dl=previous;
}
#include "studio_window.hpp"
void startingPicker();
void studioUI() {
    if(mode==AddStartingChoice){startingPicker();return;}
    if (mode == DieMenu) {
        dieMenu();
        return;
    }
    if(pendingMelee) {
        auto &t=*pendingMelee;
        pendingMelee=nullptr;
        change([&]{t["Melee"]=!t.value("Melee",false);t["LongRange"]=false;});
        return;
    }
    if (pendingUseCycle) {
        auto &tech = *pendingUseCycle;
        pendingUseCycle = nullptr;
        change([&] { tech["Uses"] = (tech.value("Uses", 1) + 1) % 3; });
        return;
    }
    if (!studio)
        return;

    if (mode == None && mouse.y > 39) {
        for (auto it = labelsOnScreen.rbegin(); it != labelsOnScreen.rend(); it++)
            if (over(it->bounds)) {
                field(it->bounds, it->value, [key = it->key](string v) {
                    if (v.empty() || v == key)
                        dataSet["Labels"].erase(key);
                    else
                        dataSet["Labels"][key] = v;
                });
                break;
            }
    }
    if(mode==None){
    box({340, 1, 760, 38}, rgb(0x241f35), gold);
    if(view==Choose && !padUI::active)
        text("STUDIO   •   Drag heroes to reorder   •   F1 to exit",566,20,19,gold,438);
    else text(padUI::active?(padUI::dev[padUI::active].ps()?"STUDIO    •    Select a field    •    Create / Share to exit":"STUDIO    •    Select a field    •    View to exit"):"STUDIO    •    Click a field to edit    •    F1 to exit", 566, 20, 19, gold);
        R audioButton = {801, 5, 139, 30};
        box(audioButton, rgb(0x265557), mint, 6);
        if(deskUI::symbols)deskUI::symbol(dl,deskUI::PlaySound,{822,20},mint);
        text("Sounds",audioButton.cx()+(deskUI::symbols?8:0),audioButton.cy(),18);
        if (press && over(audioButton)) {
            fx::openEditor();
            press = false;
            return;
        }
        R b = {948, 5, 141, 30};
        box(b, rgb(0x594163), gold, 6);
        if(deskUI::symbols)deskUI::symbol(dl,deskUI::Library,{970,20},gold);
        text("Catalog",b.cx()+(deskUI::symbols?8:0),b.cy(),18);
        if (press && over(b)) {
            mode = Catalog;
            press = false;
            editingObject = nullptr;
            record = 0;
        }
        return;
    }
    bool justOpened = fresh;
    fresh = false;
    auto flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove;
    if (mode == Field || mode == Options) {
        bool input = mode == Field;
        float w = input ? max(145.f, focus.w) : 260, h = input ? 50 : min(380.f, choices.size() * 28.f + 35);
        ui::SetNextWindowPos({clamp(focus.cx() - w / 2, 0.f, 1440 - w),
                              clamp(input ? focus.cy() - 25 : focus.y + focus.h, 0.f, 900 - h)});
        ui::SetNextWindowSize({w, h});
        ui::PushStyleVar(ImGuiStyleVar_WindowPadding, {6, 6});
        ui::Begin("edit", nullptr, flags);
        if (justOpened) {
            ui::SetScrollY(0);
            ui::SetKeyboardFocusHere();
        }
        if (input) {
            ui::SetNextItemWidth(-2);
            if (ui::InputText("##field", buffer, sizeof buffer,
                              ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll) ||
                (!justOpened && press && !ui::IsWindowHovered()))
                change([&]() { writeValue(buffer); });
        } else {
            bool items=choices.size()==dataSet["Gear"].size() && choices==names("Gear");
            for (int i = 0; i < choices.size(); i++) {
                ui::PushID(i);
                if(items && i==retiredSword){ui::PopID();continue;}
                bool pick = items ? gearRow(choices[i],gear(i)) : ui::Selectable(choices[i].c_str());
                ui::PopID();
                if (pick) {
                    change([&]() { chooseOption(i); });
                    break;
                }
            }
            if (!justOpened && press && !ui::IsWindowHovered())
                cancel();
        }
        ui::End();
        ui::PopStyleVar();
        return;
    }
    box({0,0,1440,900},rgb(0x080516,188),0,0);
    deskUI::window();
}
string info(J &, int);
void editFormula(J &, string);
void editTech(J &t, R name, R caption) {
    if (!studio || mode != None)
        return;
    if (!friendly(t)) {
        R tick=center(name.x+8,name.cy(),19,19);
        box(tick,rgb(0x30283e),gold,4);
        text(t.value("LongRange",false)?"F":t.value("Melee",false) ? "X" : "",tick.cx(),tick.cy(),16,gold);
        if(over(tick)) {
            box(center(tick.cx(),tick.cy()-24,168,25),ink,gold);
            text(t.value("LongRange",false)?"Backline  /  ranks 3-4":"Frontline  /  ranks 1-2",tick.cx(),tick.cy()-24,16,cream);
        }
        if(mark(tick)) pendingMelee=&t;
        name.x+=19; name.w-=19;
    }
    prop(name, t, "Name");
    auto formula = info(t, 0);
    field(caption, formula, [&t, formula](string s) {
        if (s != formula)
            editFormula(t, s);
    });
    R fx = {caption.x + caption.w + 1, caption.y, 35, caption.h};
    box(fx, rgb(0x43335a), gold, 5);
    text("FX", fx.cx(), fx.cy(), 15, gold);
    if (mark(fx)) {
        editingObject = &t;
        draftObject = t;
        deskUI::session={};
        mode = Editor;
        return;
    }
}
