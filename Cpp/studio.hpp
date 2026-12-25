#pragma once
#include "backend.hpp"
fs::path userDir, savePath;
J saved;
const VS sections = {"Classes", "Skills", "Gear", "Monsters", "Summons", "Dungeon", "Statuses", "Labels"};
#include "catalog_api.hpp"
#include "technique_validation.hpp"
#include "floors.hpp"
void checkBehavior(const J &obj){
    if(!obj.contains("Behavior"))return;
    auto &b=obj.at("Behavior");
    require(b.is_object() && has(targetPolicies,b.value("Policy","Random")),"Check targeting policy");
    bounded(b,"FirstRound",1,999);bounded(b,"Every",1,99);
    bounded(b,"MinHP",0,100);bounded(b,"MaxHP",0,100);
    require(b.value("MinHP",0)<=b.value("MaxHP",100),"Check acting HP range");
    for(auto key:{"AvoidRepeat","WoundedOnly"})require(!b.contains(key)||b.at(key).is_boolean(),"Check target filter");
}
void checkTech(const J &t,string context="Hero") {
    checkBehavior(t);
    auto r = split(txt(t, "Rule"), '&');
    require(!txt(t).empty() && r.size() >= 1 && r.size() <= 2 && t.value("LockMask", 0) >= 0 &&
                t.value("LockMask", 0) < (1 << r.size()),
            "Check technique name and slots");
    for (auto s : r)
        require(has(rules, s) || txt(t, "Rule") == "Double&Double", "Invalid die requirement");
    require(t.value("Uses", 1) >= 0 && t.value("Uses", 1) <= 2, "Invalid round limit");
    int loans=0;
    for(auto &e:t.at("Effects")){checkEffect(e,context);loans+=operation(e)=="Lend";}
    auto event=t.value("PassiveEvent","");
    require(event.empty() || (context=="Hero" && techRules().at("PassiveEvents").contains(event)),"Unknown equipment trigger "+event);
    if(givesDie(t)) require(!t.value("LockMask",0) &&
        none_of(t.at("Effects").begin(),t.at("Effects").end(),[](auto &e){return refundsDice(txt(e,"Kind"));}) &&
        loans==1,"Choose one way to give a die. Remove locks and refunds first.");
    require(!t.at("Effects").empty(), "Add at least one effect");
    if(t.contains("Runeforge")){
        require(!t.at("Runeforge").contains("Runeforge"),"Only one upgrade per technique");
        checkTech(t.at("Runeforge"),context);
    }
}
#include "rules.hpp"
#include "journey_validation.hpp"
void checkCatalog() {
    configureRules();
    checkTech(techRules().at("NewTechnique"));
    checkTech(techRules().at("NewAction"),"NPC");
    checkFloors();
    checkJourney();
    for(auto &g:dataSet.at("Gear"))require(valid(art::current.icons,g.at("art")),"Missing gear icon for "+txt(g,"name"));
    for(auto &s:dataSet.at("Skills"))if(s.contains("Art"))require(valid(art::current.icons,s.at("Art")),"Missing skill icon for "+txt(s));
    for (auto s : sections)
        require(dataSet.contains(s), "Missing " + s);
    require(dataSet["Classes"].size() >= 20 && dataSet["Monsters"].size() >= 4 &&
                dataSet["Gear"].size() >= 27 && dataSet["Summons"].size() > 0,
            "Invalid catalog size");
    for (int i = 0; i < dataSet["Classes"].size(); i++) {
        auto &c = cls(i);
        require(!txt(c).empty() && c.at("Health") > 0 && c.at("Dice") > 0 && c.at("Dice") <= 10 &&
                    c.at("Sprite").is_number_integer() && c.at("Sprite") < heroSpriteCount && (c.at("Sprite")>=0 || (i<heroSpriteCount && c.at("Sprite")==-1)),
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
        require(has(formDurations,s.value("FormDuration","Until reverted")),"Invalid skill form duration");
        checkTech(s.at("First"));
        checkTech(s.at("Second"));
        if(s.value("ThreeTechniques",false))checkTech(s.at("Third"));
    }
    for (auto &m : dataSet["Monsters"]) {
        require(m.at("Dice") >= 1 && m["Dice"] <= 10 && m.at("Health") >= 1 &&
                    m.at("Techniques").size() >= 1 && m.at("Techniques").size() <= 4,
                "Enemies need 1 to 4 cards and 1 to 10 dice");
        for (auto &t : m["Techniques"])
            checkTech(t,"NPC");
    }
    for (auto &g : dataSet["Gear"]) {
        require(g.at("w") >= 1 && g["w"] <= 2 && g.at("h") >= 1 && g["h"] <= 3 &&
                    g["w"].get<int>() * g["h"].get<int>() <= 4 && g.at("Price") > 0,
                "Check item size or price");
        for(auto &e:g.at("Use"))checkEffect(e,"Consumable");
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
        checkBehavior(p);
        if(p.value("Form",false)) require(p.at("Techniques").size()==2,"Forms need two techniques");
        if(p.contains("Techniques")) require(p.at("Dice")>=1 && p.at("Dice")<=10,"Check summon dice");
        if(p.contains("Techniques")) for(auto &t:p.at("Techniques")) checkTech(t,p.value("Form",false)?"Hero":"NPC");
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
        bounded(row,"Floor",1,999);
        bounded(row,"Weight",1,999);bounded(row,"ExtraHP",0,999);bounded(row,"ExtraArmor",0,99);
        bounded(row,"FirstPath",1,7);bounded(row,"LastPath",1,7);
        require(row.value("FirstPath",1)<=row.value("LastPath",7),"Check encounter path range");
        if(row.value("BossFight",false)){
            int boss=floorDef(row.at("Floor")).at("Boss");
            require(count(ids.begin(),ids.end(),boss)==1,"Include the floor boss exactly once");
        }
        require(row.at("Major").is_boolean() && row.at("Floor")>0 && ids.size()>=1 && ids.size()<=4,"Invalid formation");
        for(int id:ids)require(valid(dataSet["Monsters"],id),"Invalid enemy");
    }
    require(dungeon().at("CampHeal") <= 100, "Camp healing cannot exceed 100%");
}
bool previewCatalog=false;
void loadData() {
    sheets::loadEnemySheets();
    sheets::loadRegistry();
    defaults = readFile("data/catalog.json");
    defaults["Dungeon"][0]["ShippedFloors"]=defaults.at("Dungeon").at(0).at("Floors").size();
    dataSet = defaults;
    configureStatuses();
    configureTechniques();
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
    if(testing || previewCatalog) dataSet=defaults;
    auto base = fs::path(getenv("APPDATA"));
    userDir = base / "Teensie Dungeons";
    savePath = userDir / "studio.json";
    if (!testing) {
        fs::create_directories(userDir);
        mute = fs::exists(userDir / "muted");
    }
    if (!testing && !previewCatalog && fs::exists(savePath))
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
    if(view==Play)require(saved.at("Dungeon").at(0).at("StackLimit")==goldStackLimit(),"Change gold pile size between runs");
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
    if (!testing && !previewCatalog) {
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
        if(dataSet.at("Statuses")!=saved.at("Statuses"))for(auto &unit:game.u)
            for(int i=0;i<conditions.size();++i)unit.setStatus(i,unit.level(i));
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
        {"RequiredHP","Minimum HP each"},{"Once","Once per run"},{"MysteryText","Fallback text"},{"Gold","Gold reward"},{"Cost","Gold cost"},
        {"ShopWeight","Merchant weight"},{"LootWeight","Loot weight"},{"BossOnly","Boss loot only"},
        {"ShopStart","First shop floor"},{"ShopEnd","Last shop floor"},{"LootStart","First loot floor"},{"LootEnd","Last loot floor"},
        {"FirstRound","First round"},{"Every","Round interval"},{"MinHP","Min acting HP (%)"},{"MaxHP","Max acting HP (%)"},
        {"WoundedOnly","Only wounded, healable targets"},{"AvoidRepeat","Skip targets with this status"},
        {"FirstPath","First path"},{"LastPath","Last path"},{"ExtraHP","Extra health"},{"ExtraArmor","Extra armor"},
        {"BossFight","Boss formation"},{"PreBossCamp","Rest before boss"},{"EndAfterFinal","End run after final boss"},
        {"Front","Front rank bonus"},{"w","Width"},{"h","Height"},{"Price","Buy price"},
        {"CampHeal","Camp healing (%)"},{"Sprite","Portrait ID"},
        {"BossSize","Boss size"},{"Hover","Floating boss"},{"ScalingStarts","HP scaling starts"},{"LargerPack","Bigger backpack"},
        {"CacheGold","Cache gold"},{"StewCost","Stew price"},{"StewHeal","Stew healing"},
        {"FloorHeal","Floor healing"},{"FloorHealth","HP per floor"},{"name","Name"},
        {"desc","Description"},{"Bank","Piggy bank"},{"LongRange","Backline"}};
    auto label=labels.find(key);
    for(auto &v:settings)if(key==v.key)return v.label;
    return label==labels.end()?key:label->second;
}
void optionalNumber(J &o,const string &k,int initial,int lo,int hi){
    int v=o.value(k,initial);
    deskUI::label(fieldName(k));ui::SetNextItemWidth(176);
    if(ui::InputInt(("##"+k).c_str(),&v))o[k]=clamp(v,lo,hi);
}
void number(J &o,const string &k,int lo,int hi){optionalNumber(o,k,0,lo,hi);}
void stringField(J &o,string k) {
    char buf[2048];
    snprintf(buf,sizeof buf,"%s",o.value(k,"").c_str());
    deskUI::label(fieldName(k));
    auto id="##"+k;
    ui::SetNextItemWidth(-1);
    bool multiline=k=="desc" || k=="Text" || (mode==Catalog && section=="Labels");
    if(multiline?ui::InputTextMultiline(id.c_str(),buf,sizeof buf,{-1,78},ImGuiInputTextFlags_CtrlEnterForNewLine)
                :ui::InputText(id.c_str(),buf,sizeof buf))o[k]=buf;
}
void boolField(J &o,string k) {
    bool v=o.value(k,false);
    if(ui::Checkbox(fieldName(k).c_str(),&v))o[k]=v;
}
#include "technique_editor.hpp"
#include "card_text.hpp"
#include "gear_editor.hpp"
#include "status_editor.hpp"
void swapTechniques(J &s,int){swap(s.at("First"),s.at("Second"));}
void setTriple(J &s,bool on){
    if(on && !s.contains("Third"))s["Third"]=techRules().at("NewTechnique");
    s["ThreeTechniques"]=on;
}
namespace deskUI {
VS pages(const J &obj){
    if(mode==Catalog && section=="Statuses")return {"Mechanics","Duration","Display"};
    if(mode==Catalog && section=="Labels")return {"Text overrides"};
    if(obj.contains("Innates"))return {"Profile","Innate skills","Starting gear"};
    if(obj.contains("First")){
        VS tabs={"Details","Technique 1","Technique 2"};
        if(triple(obj))tabs.push_back("Technique 3");
        return tabs;
    }
    if(obj.contains("Skill"))return {"Details","Passives","Technique","Consumable"};
    if(obj.contains("CampHeal"))return {"Floor settings","Encounters","Balance","Routes","Events"};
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
void behaviorEditor(J &obj){
    if(!ui::CollapsingHeader("Combat behavior"))return;
    if(!obj.contains("Behavior")){
        hint("Choose a random legal target each round, in normal technique order.");
        if(action(Add,"Customize behavior"))obj["Behavior"]=J::object();
        return;
    }
    auto &b=obj["Behavior"];
    int policy=indexOf(targetPolicies,b.value("Policy","Random"));
    label("Target priority");
    if(comboBox("##policy",targetPolicies,policy))b["Policy"]=targetPolicies[policy];
    boolField(b,"WoundedOnly");boolField(b,"AvoidRepeat");
    hint("HP limits use the actor or summon owner's health. Set interval to 2 for alternating rounds.");
    optionalNumber(b,"MinHP",0,0,100);optionalNumber(b,"MaxHP",100,0,100);
    optionalNumber(b,"FirstRound",1,1,999);optionalNumber(b,"Every",1,1,99);
    if(action(Restore,"Use default behavior"))obj.erase("Behavior");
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
        if(action(Add,"Add")){i=v.size();v.push_back(techRules().at("NewAction"));}
        ui::EndDisabled();
    }
    ui::Separator();ui::PushID(i);if(!form)behaviorEditor(v[i]);techEditor(v[i]);ui::PopID();
}
#include "floor_editor.hpp"
#include "journey_editor.hpp"
void objectEditor(J &obj,const string &page) {
    if(mode==Catalog && section=="Statuses"){statusEditor(obj,page);return;}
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
    if(page=="Routes"){editRoutes(obj);return;}
    if(page=="Events"){editEvents(obj);return;}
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
            boolField(row,"BossFight");
            if(row.value("BossFight",false)){
                hint("Include the floor boss exactly once, in the desired rank. Major is ignored.");
            }else{
                optionalNumber(row,"FirstPath",1,1,7);
                optionalNumber(row,"LastPath",7,1,7);
            }
            optionalNumber(row,"Weight",1,1,999);
            number(row,"ExtraHP",0,999);number(row,"ExtraArmor",0,99);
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
    else if(page=="Balance"){
        heading("Paths, merchant and rewards");
        hint("Gold is per enemy. Growth applies after Floor 1. The shop has six slots.");
        for(auto &v:settings)number(obj,v.key,v.lo,v.hi);
    }
    else if(page=="Floor settings"){
        heading("Dungeon floors");
        editFloors(obj);
        heading("Recovery and rewards");
        for(string k:{"CampHeal","FloorHeal","FloorHealth","StewCost","StewHeal"})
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
            if(action(Add,"Grant technique")){v=techRules().at("NewAction");}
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
            int duration=indexOf(formDurations,obj.value("FormDuration","Until reverted"));
            label("Form duration");
            if(comboBox("##formDuration",formDurations,duration))obj["FormDuration"]=formDurations[duration];
            hint("Open a technique tab to edit its dice, effects and Runeforge upgrade.");
        }
        if(item){
            stringField(obj,"desc");
            if(blankCardText(obj.value("desc",""))) ui::TextWrapped("Auto: %s",desc(obj).c_str());
            else hint("Clear the description to generate it from the card's effects.");
            heading("Shop and backpack");
            if(record>0 && record!=retiredSword && !obj.value("LargerPack",false) && !obj.value("EmptyFlask",false)){
                bool sell=obj.value("InShop",true),drop=obj.value("InLoot",true);
                if(ui::Checkbox("Merchant stock",&sell))obj["InShop"]=sell;
                ui::SameLine();if(ui::Checkbox("Victory loot",&drop))obj["InLoot"]=drop;
                if(ui::CollapsingHeader("Availability and drop weights")){
                    hint("Higher weights are drawn more often. Last floor 0 means no limit.");
                    if(sell){
                        optionalNumber(obj,"ShopWeight",1,1,999);
                        optionalNumber(obj,"ShopStart",1,1,999);
                        number(obj,"ShopEnd",0,999);
                    }
                    if(drop){
                        optionalNumber(obj,"LootWeight",1,1,999);
                        optionalNumber(obj,"LootStart",1,1,999);
                        number(obj,"LootEnd",0,999);
                        boolField(obj,"BossOnly");
                    }
                }
            }
            number(obj,"Price",1,999);number(obj,"w",1,2);number(obj,"h",1,3);
            if(obj["w"].get<int>()*obj["h"].get<int>()>4)hint("Reduce the footprint to four squares or fewer.");
            if(ui::CollapsingHeader("Special inventory rules")){boolField(obj,"Bank");boolField(obj,"LargerPack");}
        }
        if(obj.contains("First") || (item && !obj["Skill"].is_null())){
            bool spell=obj.value("Spell",false);
            if(ui::Checkbox("Spell (triggers Prism Buckler)",&spell))obj["Spell"]=spell;
        }
        if(obj.contains("Health") && !item){
            if(obj.contains("Power") && !obj.contains("Techniques") && !obj.value("Decoy",false))behaviorEditor(obj);
            heading("Base attributes");
            for(string k:{"Health","Dice","Armor","Power"})if(obj.contains(k))
                number(obj,k,k=="Health" || k=="Dice"?1:0,k=="Dice"?10:999);
            if(obj.contains("Sprite") && !obj.contains("Atlas")){
                if(obj.contains("Innates")){
                    VS opts;for(auto &hero:art::current.heroes)opts.push_back(hero.name);
                    if(record<heroSpriteCount)opts.insert(opts.begin(),"Original portrait");
                    int sprite=obj.value("Sprite",-1)+(record<heroSpriteCount);
                    label("Portrait");
                    if(comboBox("##portrait",opts,sprite))obj["Sprite"]=sprite-(record<heroSpriteCount);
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
    // Keep the six face buttons together below the named requirements.
    VS labels,faces;
    for(auto &rule:rules){
        bool face=rule.size()==1 && rule[0]>='1' && rule[0]<='6';
        (face?faces:labels).push_back(rule);
    }
    int labelRows=(int(labels.size())+4)/5;
    int rows=labelRows+int(!faces.empty());
    float height=156.f+38*rows;
    if(y+height>894)y=max(6.f,focus.y-height-5);
    box({x, y, 248, height}, rgb(0x211d32), gold, 12, 2);
    text("Die " + str(j + 1) + " requirement", x + 124, y + 19, 19, gold);
    auto pick = [&](R r, string label, bool selected) {
        box(r, selected ? gold : over(r) ? rgb(0x605277) : rgb(0x39354e), 0, 6);
        text(label, r.cx(), r.cy(), 17, selected ? brown : cream, r.w - 6);
        return press && over(r);
    };
    bool apply = false;
    auto pickRules=[&](const VS &list,int cols,int start){
        for(int i=0;i<list.size();++i){
            float width=232.f/cols;
            R r={x+10+(i%cols)*width,y+39+38.f*(start+i/cols),width-4,32};
            if(pick(r,list[i],parts[j]==list[i])){
                if(pair)parts={"Any","Any"};
                parts[j]=list[i];
                apply=true;
            }
        }
    };
    pickRules(labels,5,0);pickRules(faces,6,labelRows);
    float controls=y+39+38.f*rows;
    if (pick({x + 10, controls, 228, 32}, "Doubles", pair)) {
        parts = {"Double", "Double"};
        apply = true;
    }
    if (pick({x + 10, controls+38, 228, 32}, parts.size() == 1 ? "+ Add second die" : "Remove this die", false)) {
        if (parts.size() == 1)
            parts.push_back(parts.front());
        else {
            parts = {pair ? "Any" : parts[1 - j]};
            mask = (mask >> (1 - j)) & 1;
        }
        apply = true;
    }
    if (pick({x + 10, controls+76, 228, 32}, locked ? "Unlock this die" : "Lock until Unlock or camp", locked)) {
        mask ^= 1 << j;
        apply = true;
    }
    if (apply) {
        change([&] {
            tech["LockMask"] = mask;
            tech["Rule"] = parts[0] + (parts.size() == 2 ? "&" + parts[1] : "");
        });
        cancel();
    } else if (press && !over({x, y, 248, height}))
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
    if(catalog && section=="Statuses"){deskUI::drawStatusPreview(x,y,obj);return;}
    auto *previous=dl;
    dl=ui::GetWindowDrawList();
    if(catalog && (section=="Labels" || section=="Dungeon")){
        box(center(x,y+322,316,644),deskUI::surface,deskUI::edge,16);
        if(section=="Labels"){
            text("Text overrides",x,y+44,24,gold);
            text(str(obj.size())+" custom labels",x,y+95,21,cream);
        }else{
            text("Adventure",x,y+44,25,gold);
            auto &levels=obj.at("Floors");
            int start=clamp(deskUI::selectedFloor-1,0,max(0,int(levels.size())-4));
            for(int i=start;i<min(start+4,int(levels.size()));++i){
                int n=0;
                if(obj.contains("Encounters"))for(auto &r:obj["Encounters"])if(r["Floor"]==i+1)++n;
                text("Floor "+str(i+1),x,y+97+(i-start)*136,18,mint);
                text(txt(levels[i]),x,y+130+(i-start)*136,24,cream,278);
                text(n?str(n)+" custom encounters":"Random encounters",x,y+160+(i-start)*136,19,deskUI::soft);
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
