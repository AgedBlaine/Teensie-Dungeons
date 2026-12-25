#include "game.hpp"
#include "catalog_api.hpp"
#include "balance_settings.hpp"
// Personal catalogs are snapshots. Append new content, keeping existing IDs and edits.
void migrateFloors(J &catalog){
    auto &d=catalog.at("Dungeon").at(0);
    auto &base=defaults.at("Dungeon").at(0);
    auto &monsters=catalog.at("Monsters");
    while(monsters.size()<defaults.at("Monsters").size())
        monsters.push_back(defaults.at("Monsters").at(monsters.size()));
    for(string key:{"Classes","Skills","Summons","Gear"}){
        auto &entries=catalog.at(key);
        while(entries.size()<defaults.at(key).size())entries.push_back(defaults.at(key).at(entries.size()));
    }
    if(!d.contains("Floors")){
        const VS keys={"Name","GardenName","CryptName","FrostName"};
        d["Floors"]=base.at("Floors");
        d["ScalingStarts"]=base.at("ScalingStarts");
        for(int i=0;i<keys.size() && i<d["Floors"].size();++i){
            auto &level=d["Floors"][i];
            if(d.contains(keys[i]))level["Name"]=d.at(keys[i]);
            if(i) d.erase(keys[i]);
            // Preserve legacy Studio reassignment of individual monsters.
            VI ids=level.at("Roster");
            for(int id=0;id<monsters.size();++id){
                auto &m=monsters[id];
                if(!m.contains("Floor") || id<4 || id==33 || id==39)continue;
                int oldFloor=id<14?1:id<24?2:id<34?3:4;
                if(m["Floor"]==oldFloor)continue;
                if(m["Floor"]!=i+1)erase(ids,id);
                else if(!has(ids,id))ids.push_back(id);
            }
            level["Roster"]=ids;
        }
    }
    for(auto &m:monsters){m.erase("Floor");m.erase("CryptBoss");m.erase("Boss");}
    auto &floors=d.at("Floors");
    for(size_t i=d.value("ShippedFloors",floors.size());i<base.at("Floors").size();++i)
        floors.push_back(base.at("Floors").at(i));
    d["ShippedFloors"]=base.at("Floors").size();
}

void require(bool ok, string message) {
    if (!ok)
        throw runtime_error(message);
}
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
void duplicateStatus(const string &source,const string &id){
    auto &statuses=dataSet.at("Statuses");
    auto &defs=dataSet.at("EffectRules");
    require(id.find_first_not_of(" \t\r\n")!=string::npos && id.find_first_of("{}#")==string::npos &&
            !statuses.contains(id) && !defs.contains(id) && !dataSet.at("Glossary").contains(id),"Choose a unique status name");
    auto copy=statuses.at(source);copy["Index"]=statuses.size();copy.erase("Links");
    statuses[id]=move(copy);
    defs[id]={{"Op","Status"},{"Status",id},{"Text",id+" {value}"},{"Friendly",defs.contains(source) && defs.at(source).value("Friendly",false)}};
    for(auto &group:dataSet.at("Effects"))if(group.at(0)=="Conditions"){group.at(1).push_back(id);return;}
    dataSet.at("Effects").push_back(J::array({"Conditions",J::array({id})}));
}
void migrateStatuses(J &catalog){
    auto &statuses=catalog.at("Statuses");
    bool legacy=!catalog.contains("StatusRevision");
    for(auto &[key,base]:defaults.at("Statuses").items()){
        if(!statuses.contains(key)){
            auto added=base;
            // A personal prototype may already occupy the next shipped slot.
            if(!legacy)added["Index"]=statuses.size();
            statuses[key]=move(added);continue;
        }
        if(!legacy)continue;
        auto &d=statuses.at(key);
        for(auto &[field,value]:base.items())if(!d.contains(field))d[field]=value;
        if(d.contains("Cost")){d["Rules"][0]["Value"]=d.at("Cost");d.erase("Cost");}
    }
    if(legacy){
        for(string key:{"Hide","Shame","Quills"})catalog["EffectRules"][key]=defaults.at("EffectRules").at(key);
        for(auto key:{"Heal","Purge"})if(catalog.at("Glossary").contains(key)){
            auto &line=catalog.at("Glossary").at(key);
            if(line=="Restore the full amount up to maximum HP. Wither blocks healing." ||
               line=="Reduce every affliction by X. Clear any that reach zero. Does not remove Empower, Shame or locks.")
                line=defaults.at("Glossary").at(key);
        }
        catalog["StatusRevision"]=1;
    }
}
void migrateTechniqueRules(J &catalog){
    // Old snapshots tracked these behaviors by card index and slot. Convert once,
    // retaining renamed techniques, swapped slots and custom upgrades.
    if(!catalog.contains("TechniqueRevision")){
        auto &martial=catalog.at("Skills").at(15);
        martial.at(martial.value("FlurrySecond",false)?"Second":"First")["PassiveEvent"]="Flurry";
        martial.erase("FlurrySecond");
        catalog.at("Skills").at(19)["FormDuration"]="Next turn";
        catalog["TechniqueRevision"]=1;
    }
    if(!catalog.contains("TechniqueRules"))catalog["TechniqueRules"]=defaults.at("TechniqueRules");
    if(!catalog.contains("EffectRules"))catalog["EffectRules"]=J::object();
    auto &menu=catalog.at("Effects");
    for(auto &group:defaults.at("Effects"))for(auto &entry:group.at(1)){
        auto name=entry.get<string>();
        if(catalog.at("EffectRules").contains(name))continue;
        catalog["EffectRules"][name]=defaults.at("EffectRules").at(name);
        if(any_of(menu.begin(),menu.end(),[&](auto &g){return has(g.at(1),name);}))continue;
        auto it=find_if(menu.begin(),menu.end(),[&](auto &g){return g.at(0)==group.at(0);});
        if(it==menu.end())menu.push_back(J::array({group.at(0),J::array({name})}));
        else it->at(1).push_back(name);
    }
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
                for(int id:defaults["Classes"][valid(defaults.at("Classes"),i)?i:0]["Gear"])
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
    if(!defaults.empty()){
        migrateFloors(catalog);
        for(string key:{"Presentation","Passives","Effects","Statuses","Glossary"})if(!catalog.contains(key))catalog[key]=defaults.at(key);
        migrateTechniqueRules(catalog);
        migrateStatuses(catalog);
        for(auto &[id,p]:defaults.at("Passives").items())if(!catalog.at("Passives").contains(id))catalog["Passives"][id]=p;
        auto &d=catalog.at("Dungeon").at(0);
        for(auto &v:settings)if(!d.contains(v.key))d[v.key]=defaults.at("Dungeon").at(0).at(v.key);
        if(!catalog.at("Gear").at(4).contains("InShop"))catalog["Gear"][4]["InShop"]=false;
        for(auto k:{"PreBossCamp","EndAfterFinal","Routes","MysteryText","Events"})if(!d.contains(k))d[k]=defaults.at("Dungeon").at(0).at(k);
        // Seed the former empty placeholder once. Later deletions are intentional.
        if(!d.contains("MysteryRevision")){
            if(d.at("Events").empty())d["Events"]=defaults.at("Dungeon").at(0).at("Events");
            d["MysteryRevision"]=1;
        }
        for(auto k:{"CacheGold","BossGold","VictoryGold"})d.erase(k);
        catalog["FrostRoster"]=1;
    }
    removeLongsword(catalog);
    if(!defaults.empty())wardRevision(catalog);
    return catalog;
}
