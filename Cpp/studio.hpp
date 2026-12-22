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
    if(givesDie(t)) require(!t.value("LockMask",0) && !hasEffect(t,"Refund and Reroll") && !hasEffect(t,"Increment Refund") && !hasEffect(t,"Decrement Refund") && !(hasEffect(t,"Give")&&hasEffect(t,"Reroll and Give")),"Choose one way to give a die. Remove locks and refunds first.");
    require(!t.at("Effects").empty(), "Add at least one effect");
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
                    c.at("Sprite") < 20 && (i < 20 || c.at("Sprite") >= 0),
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
                        !g.value("Armor", 0) && !g.value("BattleArmor", 0) && !g.value("Rerolls", 0) &&
                        !g.value("PathDice", 0),
                    "Remove bonuses before making a consumable");
    }
    for (auto &p : dataSet["Summons"]) {
        if(p.value("Form",false)) require(p.at("Techniques").size()==2,"Forms need two techniques");
        if(p.contains("Techniques")) require(p.at("Dice")>=1 && p.at("Dice")<=10,"Check summon dice");
        if(p.contains("Techniques")) for(auto &t:p.at("Techniques")) checkTech(t);
        require(p.at("Sprite") >= 0 && p["Sprite"] < 20 && p.at("Health") > 0,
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
    require(dungeon().at("CampHeal") <= 100, "Camp healing cannot exceed 100%");
}
J readFile(fs::path p) {
    ifstream in(p);
    auto catalog = J::parse(in);
    for (auto &enemy : catalog.at("Monsters")) enemy.erase("Power");
    for (auto &floor : catalog.at("Dungeon")) { floor.erase("FloorPower"); floor.erase("StartingGold"); }
    if(!defaults.empty() && !catalog.contains("Bestiary") && defaults.contains("Bestiary")){
        for(string section:{"Skills","Summons","Monsters"}){
            auto &dest=catalog.at(section);
            int first=section=="Skills"?33:section=="Summons"?3:4;
            require(dest.size()>=first,"Incomplete legacy catalog");
            for(int j=first;j<defaults[section].size();++j)
                dest.insert(dest.begin()+j,defaults[section][j]);
        }
        for(int i=0;i<catalog["Classes"].size();++i){
            auto &ids=catalog["Classes"][i]["Innates"];
            for(auto &id:ids) if(id>=33) id=id.get<int>()+3;
            if(i<20) for(auto id:defaults["Classes"][i]["Innates"]) if(id>=33) ids.push_back(id);
        }
        function<void(J&)> migrate=[&](J &o){
            if(o.is_object() && o.contains("Creature") && o["Creature"]>=3) o["Creature"]=o["Creature"].get<int>()+6;
            if(o.is_structured()) for(auto &v:o) migrate(v);
        };
        for(string section:{"Skills","Summons","Monsters","Gear"})
            for(int j=0;j<catalog[section].size();++j)
                if(j>=(int)defaults[section].size() || j<(section=="Skills"?33:section=="Summons"?3:section=="Monsters"?4:999)) migrate(catalog[section][j]);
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
        int added=int(defaults["Gear"].size())-first;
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
    convert(catalog);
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
        checkCatalog();
    }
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
            auto repair = [&](VI &ids, const J &options) {
                for (int &id : ids)
                    if (id >= 0 && !has(options, id))
                        for (int v : options)
                            if (!has(ids, v)) {
                                id = v;
                                break;
                            }
            };
            repair(kit.items, cls(kit.animal)["Gear"]);
            repair(kit.skills, cls(kit.animal)["Innates"]);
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
enum EditMode { None, Field, Options, Editor, Catalog, DieMenu };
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
void cancel() {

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
    box(r, rgb(0xffdc72, over(r) ? 65 : 9), rgb(0xffdc72, 160), 5, 1);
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
bool comboBox(string key, const VS &list, int &index) {
    bool changed = false;
    if (ui::BeginCombo(key.c_str(), valid(list, index) ? list[index].c_str() : "Select")) {
        for (int i = 0; i < list.size(); i++) {
            ui::PushID(i);
            if (ui::Selectable(list[i].c_str(), i == index)) {
                index = i;
                changed = true;
            }
            ui::PopID();
        }
        ui::EndCombo();
    }
    return changed;
}
void number(J &o, string k, int lo, int hi) {
    int v = o[k];
    static const map<string,string> captions={{"Front","Front rank bonus"},{"w","Width"},{"h","Height"},{"BattleArmor","Starting armor"},{"CampHeal","Camp healing (%)"},{"Price","Buy price"}};
    auto label=captions.find(k);
    if (ui::InputInt(label==captions.end()?k.c_str():label->second.c_str(), &v))
        o[k] = clamp(v, lo, hi);
}
void stringField(J &o, string k) {
    char s[1024];
    snprintf(s, sizeof s, "%s", txt(o, k).c_str());
    if (ui::InputText(k.c_str(), s, sizeof s))
        o[k] = s;
}
void boolField(J &o, string k) {
    bool v = o[k];
    if (ui::Checkbox(k.c_str(), &v))
        o[k] = v;
}
void ruleEditor(J &t) {
    auto slots = split(txt(t, "Rule"), '&');
    auto opts = rules;
    opts.push_back("Doubles");
    for (int j = 0; j < slots.size(); j++) {
        int i = slots[j] == "Double" ? rules.size() : indexOf(rules, slots[j]);
        ui::PushID(j);
        if (comboBox("Die " + str(j + 1), opts, i)) {
            if (i == rules.size())
                slots = {"Double", "Double"};
            else {
                if (slots[0] == "Double")
                    slots = {"Any", "Any"};
                slots[j] = opts[i];
            }
        }
        bool locked = t.value("LockMask", 0) & (1 << j);
        if (ui::Checkbox("Lock until Unlock or camp", &locked))
            t["LockMask"] = t.value("LockMask", 0) ^ (1 << j);
        ui::PopID();
    }
    if (ui::Button(slots.size() == 1 ? "Add second die" : "Remove second die")) {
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
void effectEditor(J &list, bool dice) {
    for (int j = 0; j < list.size(); j++) {
        ui::PushID(j);
        auto &e = list[j];
        ui::PushStyleColor(ImGuiCol_Text,gold);
        ui::SeparatorText(("Effect " + str(j + 1)).c_str());
        ui::PopStyleColor();
        int kind = indexOf(effects, txt(e, "Kind")), to = indexOf(targets, txt(e, "Target"));
        ui::SetNextItemWidth(235);
        if(ui::BeginCombo("##action",txt(e,"Kind").c_str(),ImGuiComboFlags_HeightLarge)){
            for(int i=0;i<effects.size();i++){
                auto &name=effects[i];
                if((!dice || (mode==Catalog && (section=="Monsters" || (section=="Summons" && !draftObject.value("Form",false))))) && (name=="Give" || name=="Reroll and Give" || name=="Refund and Reroll")) continue;
                if(i==0||name=="Lose Health"||name=="Push"||name=="Refund and Reroll"||name=="Stun"||name=="Ward")
                    ui::SeparatorText(i==0?"Offense":name=="Lose Health"?"Support":name=="Push"?"Movement":name=="Refund and Reroll"?"Dice":name=="Stun"?"Conditions":"Special");
                if(ui::Selectable(name.c_str(),i==kind)){
                    e["Kind"]=name;
                    if(name=="Give"||name=="Reroll and Give") e["Target"]="Target";
                    if(name=="Refund and Reroll") e["Target"]="Self";
                }
                if(ui::IsItemHovered()) ui::SetTooltip("%s",keywordHelp(name).c_str());
            }
            ui::EndCombo();
        }
        ui::SameLine();
        bool loan=e["Kind"]=="Give" || e["Kind"]=="Reroll and Give";
        bool refund=e["Kind"]=="Refund and Reroll";
        if(loan || refund){
            e["Amount"]=1;e["Dice"]=false;
            ui::TextColored(ui::ColorConvertU32ToFloat4(mint),"%s",loan?"Any Ally":"Self");
        }else{
            ui::SetNextItemWidth(174);
            if(comboBox("##applies", {"Selected target","Self","All allies","All enemies","Others"}, to))
                e["Target"]=targets[to];
            ui::SameLine();
            ui::SetNextItemWidth(132);
            number(e,"Amount",e["Kind"]=="Damage" && dice?-6:0,99);
            if(dice) {
                bool add=e.value("Dice",false);
                if(ui::Checkbox("Add slotted dice",&add)) e["Dice"]=add;
                ui::SameLine();
            }
        }
        if(ui::IsItemHovered()) ui::SetTooltip("%s",keywordHelp(txt(e,"Kind")).c_str());
        if (e["Kind"] == "Combo") {
            int i = indexOf(effects, txt(e, "BonusKind"));
            static const VS bonuses=[]{
                VS opts;
                for(auto &v:effects) if(!v.ends_with("Refund") && v!="Combo" && v!="Give" && v!="Refund and Reroll" && v!="Reroll and Give" && v!="Share Skill") opts.push_back(v);
                return opts;
            }();
            i=indexOf(bonuses,txt(e,"BonusKind"));
            if (comboBox("Bonus", bonuses, i))
                e["BonusKind"] = bonuses[i];
        }
        if (e["Kind"] == "Multi Hit")
            number(e, "Hits", 1, 20);
        if (e["Kind"] == "Summon") {
            int i = e["Creature"];
            if (comboBox("Creature", names("Summons"), i))
                e["Creature"] = i;
        }
        if (j > 0) {
            if (ui::Button("Move up"))
                swap(list[j], list[j - 1]);
            ui::SameLine();
        }
        bool remove = ui::Button("Remove");
        ui::PopID();
        if (remove) {
            list.erase(j);
            break;
        }
    }
    if (ui::Button("+ Add effect",{186,36}))
        list.push_back(J{{"Kind", "Damage"},
                         {"Target", "Target"},
                         {"Amount", 1},
                         {"Dice", false},
                         {"Hits", 2},
                         {"Creature", 0},
                         {"BonusKind", "Damage"}});
}
void techEditor(J &t) {
    stringField(t, "Name");
    if(ui::CollapsingHeader("Sound & custom text")){
    VS choices = {"Automatic", "Silent"};
    choices.insert(choices.end(), combatPools.begin(), combatPools.end());
    for (const auto &[id, layers] : fx::live.pools)
        if (!has(choices, id))
            choices.push_back(id);
    int index = indexOf(choices, t.value("Sound", "Automatic"));
    if (comboBox("Sound pool", choices, index)) {
        if (index == 0)
            t.erase("Sound");
        else
            t["Sound"] = choices[index];
    }
    ui::SameLine();
    ui::BeginDisabled(index < 2 || mute);
    if (ui::Button("Preview") && index >= 2)
        sound(choices[index]);
    ui::EndDisabled();
    ui::TextDisabled("Automatic follows the effects. A custom sound plays once.");
    stringField(t, "Caption");
    ui::TextDisabled("Use {die} for live values. Blank uses effect text.");
    }
    if(!givesDie(t) && any_of(t["Effects"].begin(),t["Effects"].end(),[](auto &e){return e.at("Target")=="Target";})){
        bool ally=t.value("Friendly",false);
        if(ui::Checkbox("Target an ally",&ally)) t["Friendly"]=ally;
    }
    if (!friendly(t)) {
        bool melee=t.value("Melee",false);
        if(ui::Checkbox("Frontline (front two ranks)",&melee)){t["Melee"]=melee;t["LongRange"]=false;}
        bool far=t.value("LongRange",false);
        if(ui::Checkbox("Backline (back two ranks)",&far)){t["LongRange"]=far;t["Melee"]=false;}
    }
    number(t, "Front", 0, 99);
    int uses = t.value("Uses", 1);
    if (comboBox("Uses per round", {"Unlimited", "Once", "Twice"}, uses))
        t["Uses"] = uses;
    ruleEditor(t);
    effectEditor(t["Effects"], true);
    if(givesDie(t)){
        t["Friendly"]=true;
        if(t.value("LockMask",0)) ui::TextUnformatted("Lent dice cannot be locked. Clear the lock to save.");
    }
}
const VS bonusKeys = {"Health", "Dice", "BattleArmor", "Armor", "Rerolls", "PathDice"};
const VS bonusNames = {"Max HP", "Dice per turn", "Starting armor", "Armor per turn", "Rerolls per turn", "Path dice"};
string bonuses(const J &g) {
    string out;
    for (int i = 0; i < bonusKeys.size(); ++i) {
        int n = g.value(bonusKeys[i], 0);
        if (n)
            out += string(out.empty() ? "" : ", ") + (n > 0 ? "+" : "") + str(n) + " " + bonusNames[i];
    }
    return out;
}
void gearEffects(J &g) {
    if (!g["Use"].empty()){
        bool potion=g.value("Potion",false);
        if(ui::Checkbox("Potion (triggers Flask Saver)",&potion)) g["Potion"]=potion;
        return;
    }
    ui::SeparatorText("Equipment effects");
    string trait=g.value("Trait","");
    auto label=[&](const J &entry){return txt(entry,"name");};
    string chosen="None";
    for(auto &entry:defaults["Gear"]) if(!trait.empty() && entry.value("Trait","")==trait) chosen=label(entry);
    if(ui::BeginCombo("Passive ability",chosen.c_str())){
        if(ui::Selectable("None",trait.empty())){
            g.erase("Trait");
            if(!trait.empty()) g["desc"]=bonuses(g);
        }
        for(auto &entry:defaults["Gear"]) if(entry.contains("Trait")){
            if(ui::Selectable(label(entry).c_str(),entry["Trait"]==trait)){
                g["Trait"]=entry["Trait"];g["desc"]=entry["desc"];
            }
            if(ui::IsItemHovered()) ui::SetTooltip("%s",txt(entry,"desc").c_str());
        }
        ui::EndCombo();
    }
    if(g.contains("Trait")) ui::TextWrapped("%s",txt(g,"desc").c_str());
    auto before = bonuses(g);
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
                    g[bonusKeys[j]] = clamp(v, j == 1 || j == 5 ? -5 : 1, j == 1 || j == 5 ? 10 : 999);
                }
            ui::EndCombo();
        }
        ui::SameLine();
        ui::SetNextItemWidth(125);
        if (ui::InputInt("##amount", &v))
            g[key] = clamp(v, i == 1 || i == 5 ? -5 : 0, i == 1 || i == 5 ? 10 : 999);
        ui::SameLine();
        if (ui::Button("Remove")) g[key] = 0;
        ui::PopID();
    }
    if (ui::BeginCombo("##addBonus", "+ Add equipment effect")) {
        for (int i = 0; i < bonusKeys.size(); ++i)
            if (!g.value(bonusKeys[i], 0) && ui::Selectable(bonusNames[i].c_str()))
                g[bonusKeys[i]] = 1;
        ui::EndCombo();
    }
    auto after = bonuses(g);
    if (before != after && !g.contains("Trait") && g["Skill"].is_null() && !g.value("Bank", false) && !g.value("LargerPack", false))
        g["desc"] = after.empty() ? "No passive effects" : after;
    ui::TextWrapped("%s", after.c_str());
}
void gearButton(J &g, float x, float y) {
    if (!studio || mode != None) return;
    R b = center(x, y, 40, 23);
    box(b, rgb(0x43335a), gold, 5);
    text("FX", x, y, 15, gold);
    if (mark(b)) {
        editingObject = &g;
        draftObject = g;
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
        for(int id=0;id<=92;++id){
            if(id%9) ui::SameLine();
            if(tile(id)){value=id;ui::CloseCurrentPopup();}
        }
        ui::EndPopup();
    }
}
void objectEditor(J &obj) {
    if (obj.contains("Skill")) gearEffects(obj);
    if(obj.contains("First") || (obj.contains("Skill") && !obj["Skill"].is_null())){
        bool spell=obj.value("Spell",false);
        if(ui::Checkbox("Spell (triggers Prism Buckler)",&spell)) obj["Spell"]=spell;
    }
    for (auto &[k, v] : obj.items()) {
        if(k=="Trait" || k=="Spell" || k=="Potion" || k=="EmptyFlask") continue;
        if(k=="Atlas" || k=="Form" || (k=="Sprite" && obj.contains("Atlas"))) continue;
        if (obj.contains("Skill") && has(bonusKeys, k)) continue;
        ui::PushID(k.c_str());
        if(k=="art" || k=="Art") iconPicker(v);
        else if (v.is_string())
            stringField(obj, k);
        else if (v.is_number_integer()) {
            int maxN = k == "Sprite"     ? 19
                       : k == "Dice"     ? 10
                       : k == "w"        ? 2
                       : k == "h"        ? 3
                       : k == "CampHeal" ? 100
                                         : 999;
            number(obj, k,
                   k == "Sprite"                                         ? -1
                   : k == "PathDice" || k == "Dice" && section == "Gear" ? -5
                                                                         : 0,
                   maxN);
        } else if (v.is_boolean())
            boolField(obj, k);
        else if (k == "Gear" || k == "Innates") {
            ui::SeparatorText((k + " • first two are defaults").c_str());
            auto opts = names(k == "Gear" ? "Gear" : "Skills");
            for (int i = 0; i < v.size(); i++) {
                ui::PushID(i);
                int id = v[i];
                if (comboBox("##pick", opts, id)) {
                    int j = indexOf(v, id);
                    if (j >= 0)
                        swap(v[i], v[j]);
                    else
                        v[i] = id;
                }
                ui::SameLine();
                if (i > 0) {
                    if (ui::Button("Up"))
                        swap(v[i], v[i - 1]);
                    ui::SameLine();
                }
                bool eraseIt = v.size() > 2 && ui::Button("Remove");
                ui::PopID();
                if (eraseIt) {
                    v.erase(i);
                    break;
                }
            }
            if (ui::BeginCombo("Add choice", "Choose from catalog")) {
                for (int i = 0; i < opts.size(); i++)
                    if (!has(v, i) && ui::Selectable(opts[i].c_str()))
                        v.push_back(i);
                ui::EndCombo();
            }
        } else if (k == "Use" || k == "Effects") {
            ui::SeparatorText(k.c_str());
            effectEditor(v, false);
        } else if (k == "Techniques") {
            for (int j = 0; j < v.size(); j++) {
                ui::PushID(j);
                if (ui::TreeNode(("Priority " + str(j + 1) + "  " + txt(v[j])+"###tech").c_str())) {
                    techEditor(v[j]);
                    ui::TreePop();
                }
                if (j > 0 && ui::Button("Move earlier"))
                    swap(v[j], v[j - 1]);
                bool del = v.size() > 1 && ui::Button("Remove technique");
                ui::PopID();
                if (del) {
                    v.erase(j);
                    break;
                }
            }
            if (v.size() < 4 && ui::Button("Add technique"))
                v.push_back(defaults["Monsters"][0]["Techniques"][1]);
        } else if (k == "First" || k == "Second" || k == "Skill") {
            if (v.is_null()) {
                if (ui::Button("Grant technique"))
                    v = defaults["Monsters"][0]["Techniques"][1];
            } else if (ui::TreeNode((k + "  " + txt(v)+"###tech").c_str())) {
                techEditor(v);
                if (k == "Skill" && ui::Button("Remove technique"))
                    v = nullptr;
                ui::TreePop();
            }
        }
        ui::PopID();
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
        bool face = i >= 4;
        R r = {x + 10 + (face ? (i - 4) * 39.f : i * 58.f), y + (face ? 77 : 39),
               face ? 34.f : 54.f, 32};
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
void studioPreview(float x,float y,J &obj,bool catalog){
    auto *previous=dl;
    dl=ui::GetWindowDrawList();
    bool isGear=obj.contains("Skill");
    string heading=catalog && section=="Labels"?"Labels":obj.value("Name",obj.value("name",section));
    box(center(x,y+322,316,644),rgb(0x1c182a),rgb(0x615574),16);
    text("LIVE PREVIEW",x,y+31,18,gold);
    int art=obj.value("Art",obj.value("art",11));
    if(catalog && section=="Classes") portrait(obj.value("Sprite",-1)<0?record:obj.value("Sprite",0),x,y+117,117);
    else if(obj.contains("Atlas") && catalog && (section=="Monsters"||section=="Summons")) creature(obj["Atlas"],x,y+116,118,0,0xffffffff,1);
    else icon(art,x,y+116,104);
    text(heading,x,y+206,26,cream,286);
    float top=y+235;
    auto panel=[&](J &t){
        if(t.is_null() || !t.contains("Effects") || top>y+545) return;
        box({x-144,top,288,88},rgb(0xffefca),rgb(0xc78f55),12);
        text(txt(t),x+17,top+17,20,brown,180);
        need(t,x-120,top+44,txt(t,"Rule").find('&')==string::npos?32:26,true);
        if(!t["Effects"].empty()) techniqueText(t,x+17,top+42,238,true,{},17,0,catalog && section=="Monsters");
        else text("Add an effect",x+17,top+52,17,brown);
        if(t.value("Uses",1)==2) text("x2",x+124,top+16,15,brown);
        if(!t.value("Uses",1)) for(int side:{-1,1}) dl->AddCircle({x+124+side*4,top+16},4.4f,brown,20,2);

        top+=98;
    };
    if(isGear){
        panel(obj["Skill"]);
        gearText(bonuses(obj).empty()?txt(obj,"desc"):bonuses(obj),x,top+22,17,mint,274);
        int cols=obj.value("w",1),rows=obj.value("h",1);
        for(int j=0;j<rows;j++)for(int i=0;i<cols;i++)
            box(center(x+(i-(cols-1)*.5f)*41,top+114+j*41,37,37),rgb(0x396048),mint,6);
        text(str(obj.value("w",1))+" x "+str(obj.value("h",1))+"    "+str(obj.value("Price",0))+" gold",x,top+58,19,gold,265);
    }else if(obj.contains("First")){
        panel(obj["First"]);panel(obj["Second"]);
        text("Available to",x,top+26,18,gold);
        int j=0;
        for(int i=0;i<dataSet["Classes"].size() && j<8;++i)
            if(has(cls(i).at("Innates"),record)){
                portrait(i,x-101+(j%4)*68,top+79+69*(j/4),60);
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
            int j=0;
            for(int id:obj["Innates"]){
                if(j==8)break;
                icon(skill(id)["Art"],x-100+(j%4)*67,top+170+75*(j/4),52);
                ++j;
            }
        }
    }
    dl=previous;
}
void studioUI() {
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
    box({340, 1, 760, 38}, rgb(0x241f35), gold);
    text("STUDIO    •    Click a field to edit    •    F1 to exit", 566, 20, 19, gold);
    if (mode == None) {
        R audioButton = {801, 5, 139, 30};
        box(audioButton, rgb(0x265557), mint, 6);
        text("Sounds", audioButton.cx(), audioButton.cy(), 17);
        if (press && over(audioButton)) {
            fx::openEditor();
            press = false;
            return;
        }
        R b = {948, 5, 141, 30};
        box(b, rgb(0x594163), gold, 6);
        text("Catalog", b.cx(), b.cy(), 17);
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
            for (int i = 0; i < choices.size(); i++) {
                ui::PushID(i);
                bool pick = ui::Selectable(choices[i].c_str());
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
    bool catalog=mode==Catalog;
    ui::PushFont(studioFont);
    ui::SetNextWindowPos({catalog?40.f:175.f,48});
    ui::SetNextWindowSize({catalog?1360.f:1090.f,804});
    ui::Begin("Studio",nullptr,flags|ImGuiWindowFlags_NoScrollbar);
    auto base=ui::GetWindowPos();
    auto *panel=ui::GetWindowDrawList();
    auto brand=[&](float x,float y,string name,float size,Ink tint){
        panel->AddText(title,size,{base.x+x,base.y+y},tint,name.c_str());
    };
    brand(24,18,catalog?"Catalog":"Workshop",34,gold);
    static char filter[96]={};
    if(!editingObject) filter[0]=0;
    bool dirty=catalog && editingObject && *editingObject!=draftObject;
    if(catalog){
        ui::SetCursorPos({285,16});
        for(auto &s:sections){
            bool active=section==s;
            if(active) ui::PushStyleColor(ImGuiCol_Button,rgb(0x287e76));
            if(ui::Button(s.c_str(),{140,40}) && !active){
                if(dirty) toast("Save or reset changes before switching.");
                else {editingObject=nullptr;section=s;record=0;filter[0]=0;}
            }
            if(active) ui::PopStyleColor();
            ui::SameLine();
        }
        ui::NewLine();
        ui::SetCursorPos({16,74});
        ui::BeginChild("library",{258,648},ImGuiChildFlags_Borders);
        if(section!="Labels"){
            auto &records=dataSet[section];
            record=clamp(record,0,int(records.size())-1);
            ui::SetNextItemWidth(-1);
            ui::InputTextWithHint("##find","Search by name",filter,sizeof filter);
            ui::Separator();
            ui::BeginChild("choices");
            int found=0;
            for(int j=0;j<records.size();j++){
                auto &entry=records[j];
                const auto &label=entry.at(section=="Gear"?"name":"Name").get_ref<const string&>();
                if(filter[0] && search(label.begin(),label.end(),filter,filter+strlen(filter),[](unsigned char a,unsigned char b){return tolower(a)==tolower(b);})==label.end()) continue;
                ++found;
                ui::PushID(j);
                if(ui::Selectable(label.c_str(),record==j,0,{0,30}) && record!=j){
                    if(dirty) toast("Save or reset changes before switching.");
                    else {record=j;editingObject=nullptr;}
                }
                ui::PopID();
            }
            if(!found) ui::TextDisabled("No matches");
            ui::EndChild();
        }else ui::TextWrapped("Click text in the game to edit a label. Saved labels appear here.");
        ui::EndChild();
        if(!editingObject){
            editingObject=section=="Labels"?&dataSet["Labels"]:&dataSet[section][record];
            draftObject=*editingObject;
        }
    }
    float left=catalog?286:16;
    string heading=draftObject.value("Name",draftObject.value("name",section));
    if(!catalog) brand(238,23,heading,26,cream);
    ui::SetCursorPos({left,74});
    ui::PushStyleColor(ImGuiCol_ChildBg,rgb(0x211d31));
    ui::PushID(catalog?section.c_str():"inline");
    ui::PushID(record);
    ui::BeginChild("fields",{717,648},ImGuiChildFlags_Borders);
    ui::PushItemWidth(355);
    if (catalog || draftObject.contains("Skill"))
        objectEditor(draftObject);
    else
        techEditor(draftObject);
    ui::PopItemWidth();
    ui::EndChild();
    ui::PopID();ui::PopID();
    ui::PopStyleColor();
    studioPreview(base.x+left+893,base.y+75,draftObject,catalog);
    ui::SetCursorPos({left,738});
    ui::PushStyleColor(ImGuiCol_Button,rgb(0xffc34c));
    ui::PushStyleColor(ImGuiCol_ButtonHovered,gold);
    ui::PushStyleColor(ImGuiCol_Text,brown);
    if(ui::Button("Save & apply",{205,44})){
        if(catalog){
            try{*editingObject=draftObject;persist();toast("Saved");}
            catch(exception &e){dataSet=saved;editingObject=section=="Labels"?&dataSet["Labels"]:&dataSet[section][record];toast(e.what());}
        }else change([]{*editingObject=draftObject;});
    }
    ui::PopStyleColor(3);
    ui::SameLine();
    if (ui::Button(catalog?"Close":"Cancel",{114,44})) cancel();
    if(mode==Catalog && dirty){
        ui::SameLine();
        if(ui::Button("Reset",{99,44})) draftObject=*editingObject;
    }
    if (mode == Catalog && section != "Dungeon" && section != "Labels" && section != "Monsters") {
        ui::SameLine();
        if (ui::Button("Duplicate",{122,44})) {
            auto copy = draftObject;
            string key = section == "Gear" ? "name" : "Name";
            copy[key] = txt(copy, key) + " II";
            if (section == "Classes" && copy["Sprite"] == -1)
                copy["Sprite"] = record;
            record = dataSet[section].size();
            change([&] { dataSet[section].push_back(copy); });
            editingObject = nullptr;
        }
    }
    if (mode == Catalog && section != "Labels" && valid(defaults[section], record)) {
        ui::SameLine();
        if (ui::Button("Defaults",{115,44}))
            draftObject = defaults[section][record];
    }
    ui::End();
    ui::PopFont();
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
        mode = Editor;
        return;
    }
}
