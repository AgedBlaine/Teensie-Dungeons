#pragma once
#include "studio.hpp"
int page = 0, innatePage = 0, gearPage = 0, rosterPage = 0, picked = -1, packSeat = 3, chosen = -1, drag = -1;
bool bagOpen = false, guide = false, quitCheck = false;
float packStarted = -1;
R packPreview() { return {1051, 480.f, 179, 75}; }
P origin;
float rolledAt, enemyAt, hitAt = -5, slideAt = -5, spinAt = -5;
double rollStarted = 0;
float rollAge() { return testing ? now - rolledAt : float(GetTime() - rollStarted); }
constexpr float pathTumble = 1.35f;
int moving = -1, rotation = 0, lastMoved = -1;
vector<Toss> motion;
optional<Cmd> queued;
void send(Cmd c) { queued = c; }
int itemAim=-1, pile=-1, coinsHeld=0;
float coinAt=0;
bool coinDown=false;
int shapeArt(int pet){
    switch(pet){case 5:return 59; case 6:return 69; case 7:return 60; default:return 27;}
}
int formIcon(const J &tech){
    for(auto &e:tech.at("Effects"))
        if(e.at("Kind")=="Summon" && petDef(e.value("Creature",0)).value("Form",false))
            return shapeArt(e.value("Creature",0));
    return -1;
}
void startItem(int id){
    if(game.itemSide(id)){
        for(int i=0;i<game.u.size();++i)if(game.validItemTarget(id,i)){itemAim=id;return;}
        toast("No valid target");
    }
    else send({Use,id,game.actor});
}
void resetInput() {
    itemAim=pile=-1;
    drag = chosen = moving = -1;
    bagOpen = false;
    page = 0;
    guide = quitCheck = false;
}
void home() {
    lobby->leave();
    resetInput();
    cancel();
    studio = false;
    view = Home;
}
void backdrop() {
    image(floorScene(), {-641, 0, 2722, 900});
    box({-margin,-padY,1440+2*margin,900+2*padY}, rgb(0x0a071c, 203), 0, 0);
}
void popup(string title, float w = 660, float h = 430, bool dim = true) {
    if (dim) box({-margin,-padY,1440+2*margin,900+2*padY}, rgb(0x070516, 183), 0, 0);
    box(center(720, 450, w, h), rgb(0x302940), rgb(0xcf9158), 21, 4);
    text(title, 720, 500 - h / 2, 34, gold, w - 50);
}
void fullScreen() { ToggleBorderlessWindowed(); }
void flipMute() {
    mute = !mute;
    if (mute && IsAudioDeviceReady())
        fx::close();
    if (!testing) {
        if (mute)
            ofstream(userDir / "muted") << "1";
        else
            fs::remove(userDir / "muted");
    }
}
void invite() {
    if (lobby->id)
        SteamFriends()->ActivateGameOverlayInviteDialog(lobby->id);
}
void copyRoom() {
    SetClipboardText(to_string(lobby->id).c_str());
    toast("Steam lobby ID copied");
}
#include "local_play.hpp"
string roomDigits;
// Steam can take exclusive control of an XInput pad. For local sessions
// with a controller, wait until the player requests online play.
void enableOnlinePlay(){
    if(testing || studio || lobby->steam || !SteamAPI_IsSteamRunning() || !SteamAPI_Init())return;
    lobby->steam=true;
    padUI::steamInput=SteamInput() && SteamInput()->Init(false);
}
void menu() {
    // Anchor the painted logo above the buttons and let the walls fill wide windows.
    float height=max(900+2*padY,(1440+2*margin)/3.f);
    float left=clamp(350.f-750.f*height/724.f,1440+margin-3*height,-margin);
    image("menu", {left,450-height*.5f,3*height,height});
    for (auto [id, x, y, w] : array<array<int, 4>, 4>{
             {{1, 1216, 686, 296}, {7, 790, 707, 256}, {0, 1008, 783, 318}, {3, 1250, 813, 219}}}) {
        dl->AddEllipseFilled({float(x), y - 5.f}, {w * .45f, 24}, rgb(0x10091e, 170));
        portrait(id, x, y - w * .5f - 3 * sinf(now * 3 + id), w, .02f * sinf(now + id), 1, 0xffffffff,
                 id == 1 || id == 3);
    }
    if(view==LocalJoin){padUI::setup();return;}
    if (view == Home) {
        int i = 0;
        for (auto s : {"Solo Play", "Local Multiplayer", "Host Game", "Join Game", "Settings", "Quit"}) {
            R b = {167, 383 + i * 77.f, 367, 61};
            if (button(b, s, !i, true, 32)) {
                if (!i)
                    lobby->solo();
                if(i==1){
                    padUI::joined.clear();
                    padUI::toggle(padUI::active);
                    view=LocalJoin;
                }
                if(i==2){enableOnlinePlay();lobby->open(true);}
                if(i==3){enableOnlinePlay();roomDigits.clear();view=Join;}
                if(i==4)view=Settings;
                if(i==5)exitGame=true;
            }
            if (studio)
                field(b, dataSet["Labels"].value(s, string(s)),
                      [s](string val) { dataSet["Labels"][s] = val; });
            i++;
        }
        if(padUI::active){
            box(center(928,850,610,52),rgb(0x211d31,235),gold,14);
            padUI::hints(680,850);
            text("D-pad   Snap     •     Left stick   Move     •     Menu   Controls",928,800,19,cream,580,true);
        }
    } else if (view == Settings) {
        popup("Settings");
        if (button(center(720, 391, 360, 58), mute ? "Sound off" : "Sound on"))
            flipMute();
        if (button(center(720, 473, 360, 58), "Fullscreen    •    F11"))
            fullScreen();
        if (button(center(720, 574, 240, 55), "Back", true))
            view = Home;
    } else if (view == Join) {
        popup("Join a Steam party",720,640);
        text("Accept an invite or enter the host’s Steam lobby ID.",720,236,21);
        box(center(720,300,532,61),ink,rgb(0x62516a),12);
        text(roomDigits.empty()?"Lobby ID":roomDigits,720,300,29,roomDigits.empty()?peach:cream,500);
        for(int j=0;j<10;j++){
            string digit=str((j+1)%10);
            if(button(center(516+j%5*102,384+j/5*71,91,58),digit,false,true,27) && roomDigits.size()<20)roomDigits+=digit;
        }
        if(button(center(553,528,164,46),"Clear"))roomDigits.clear();
        if(button(center(720,528,146,46),"Paste")){
            auto clip=GetClipboardText();
            string raw=clip?clip:"";
            if(!raw.empty() && raw.size()<=20 && raw.find_first_not_of("0123456789")==string::npos)roomDigits=raw;
            else toast("Copy a numeric Steam lobby ID first");
        }
        if(button(center(887,528,164,46),"Erase",false,!roomDigits.empty()))roomDigits.pop_back();
        text("Use the same release as the host.",720,590,18,peach);
        if(button(center(592,670,235,54),"Back"))view=Home;
        if(button(center(850,670,235,54),"Join party",true,!roomDigits.empty())){
            try{lobby->open(false,stoull(roomDigits));}
            catch(const out_of_range &){toast("Check the lobby ID");}
        }
    } else {
        popup("Steam party");
        text(lobby->id && lobby->seat() >= 0 ? "Ready • Waiting for the host" : "Connecting to Steam…", 720,
             404, 25);
        if (lobby->id && lobby->seat() >= 0 && button(center(720, 494, 254, 48), "Edit choices"))
            lobby->submit(false);
        if (button(center(720, 573, 205, 49), "Leave"))
            home();
    }
}
string targetLine(const J &t,bool enemy=false){
    bool self=false, single=false, team=false, group=false, others=false;
    for(auto &e:t.at("Effects")){
        auto dest=txt(e,"Target");
        self|=dest=="Self"; single|=dest=="Target";
        team|=dest=="Allies"; group|=dest=="Enemies"; others|=dest=="Others";
    }
    string range=t.value("Melee",false)?"Frontline ":t.value("LongRange",false)?"Backline ":"";
    string foe=enemy?"Ally":"Enemy", ally=enemy?"Enemy":"Ally";
    string foes=enemy?"ALL allies":"ALL enemies", allies=enemy?"ALL enemies":"ALL allies";
    if(givesDie(t)) return "Any Ally";
    if(hasEffect(t,"Swap Allies")) return "Two "+string(enemy?"Enemies":"Allies");
    if(hasEffect(t,"Swap")) return "Another "+ally;
    if(hasEffect(t,"Switch Ranks")) return enemy?"Two Allies":"Two Enemies";
    string label;
    if(single) label=friendly(t)?"Any "+ally:(range.empty()?"Any ":range)+foe;
    if(team) label+=(label.empty()?"":", ")+allies;
    if(group) label+=(label.empty()?"":", ")+(range.empty()?foes:"All "+range.substr(0,range.size()-1));
    if(label.empty() && others) label=enemy?"Other allies":"Other enemies";
    if(label.empty() && self) label="Self";
    return label;
}
string info(J &t,int extra=0){
    string result=t.value("Caption","");
    if(!blankCardText(result)){
        for(size_t p;(p=result.find("{die}"))!=string::npos;) result.replace(p,5,"?");
        return result;
    }
    result.clear();
    bool mixed=false;
    for(auto &e:t["Effects"]) mixed|=e["Target"]!="Self";
    for(auto &e:t["Effects"]){
        string k=txt(e,"Kind"),to=txt(e,"Target");
        int n=e.value("Amount",0)+extra;
        extra=0;
        string amt=e.value("Dice",false)?string(txt(t,"Rule").find('&')==string::npos?"?":"?+?")+
            (n?(n>0?"+":"")+str(n):""):str(n);
        string who=mixed && to=="Self"?"Self ":"";
        string term=amt+" "+who+(k=="Heal"?"Healing":k);
        bool splash=k=="Damage" && to=="Others";
        if(splash) term="+"+amt+" Splash";
        else if(k=="Break Defense") term="Break "+amt+" "+who+"Armor";
        else if(k=="Multi Hit") term=amt+" Damage "+str(e.value("Hits",2))+" Times";
        else if(k=="Pierce") term=amt+" Piercing Damage";
        else if(has(conditions,k)) term=k+" "+amt;
        else if(k=="Lose Health") term="Lose "+amt+" Health";
        else if(k=="Gold") term="+"+amt+" Gold";
        else if(k=="Golden Six") term="Gain "+amt+" golden "+(n==1?"6":"sixes")+" this turn";
        else if(k=="Midas") term="Spend all remaining dice for "+amt+" gold each";
        else if(k=="Sneak Attack") term="+"+amt+" Sneak Attack";
        else if(k=="Combo") term="+"+amt+" Combo "+e.value("BonusKind","Damage");
        else if(k=="Summon"){
            auto &pet=petDef(e.value("Creature",0));
            term=(pet.value("Form",false)?"Become ":"Summon ")+txt(pet);
        }
        else if(k=="Push" || k=="Pull" || k=="Purge" || k=="Advance" || k=="Retreat") term=k+" "+amt;
        else if(k=="Shame") term="Roll Only 1s Next Turn";
        else if(k=="Hide") term="Vanish Until Next Turn";
        else if(k=="Switch Ranks") term="Switch Positions";
        else if(k=="Revert") term="Return to Normal";
        else if(k=="Unlock") term="Unlock Die";
        else if(k=="Refund and Reroll" || k=="Give" || k=="Reroll and Give" || k=="Give Reroll" || k=="Share Skill" || k.starts_with("Swap")) term=k;
        else if(k.ends_with(" Refund")) term=k.substr(0,k.size()-7)+" & Refund";
        if(!result.empty())result+=splash?" ":", ";
        result+=term;
    }
    return result;
}
#include <regex>
// Parse the short formulas displayed by the cards. Unrecognized prose is a display override.
void editFormula(J &t, string s) {
    auto lower = [](string x) {
        for (char &a : x)
            if (a >= 'A' && a <= 'Z')
                a += 'a' - 'A';
        return x;
    };
    J list = J::array();
    static const regex pattern(
        R"(^\s*(\?\s*(?:\+\s*\?\s*)?(?:\+\s*\d+)?|\+?\d+)\s+(?:(self|all enemies|all allies|team|all|splash|target)\s+)?([a-z ]+?)\s*$)");
    string normalized=regex_replace(lower(s),regex(R"(([^, ]) ([+]\d+ splash))"),"$1, $2");
    for (auto part : split(normalized, ',')) {
        part=regex_replace(part,regex(R"(^\s*break (.+) armor$)"),"$1 break defense");
        part=regex_replace(part,regex(R"( piercing damage$)")," pierce");
        part=regex_replace(part,regex(R"(^\s*(push|pull|advance|retreat|purge|poison|stun|chilly|bleed|empower|enfeeble|wither|burn) (.+)$)"),"$2 $1");
        part = lower(part);
        smatch m;
        if (!regex_match(part, m, pattern)) {
            list.clear();
            break;
        }
        string a = m[1], to = m[2], tag = m[3];
        if (tag == "splash") {
            tag = "dmg";
            to = "splash";
        }
        if (tag == "hp" || tag=="healing")
            tag = "heal";
        if (tag == "dmg")
            tag = "damage";
        int pos = list.size();
        const auto &prev = t["Effects"];
        auto it = find_if(effects.begin(), effects.end(), [&](const string &k) { return lower(k) == tag; });
        if (it == effects.end()) {
            list.clear();
            break;
        }
        auto at = a.find_first_of("0123456789");
        int amount = at == string::npos ? 0 : stoi(a.substr(at));
        require(amount <= 198, "Amounts must be 0 to 198");
        string dest = to == "self"                         ? "Self"
                      : to == "splash"                     ? "Others"
                      : to == "team" || to == "all allies" ? "Allies"
                      : to == "all" || to == "all enemies" ? "Enemies"
                                                           : valid(prev,pos) ? txt(prev[pos],"Target") : "Target";
        J item = valid(prev, pos) ? prev[pos] : J{{"Hits", 2}, {"BonusKind", "Damage"}, {"Creature", 0}};
        item["Kind"] = *it;
        item["Target"] = dest;
        item["Amount"] = amount;
        item["Dice"] = a.find('?') != string::npos;
        list.push_back(item);
    }
    if (list.empty()) {
        t["Caption"] = s;
        return;
    }
    string k = txt(list[0], "Kind");
    if (k != t["Effects"][0]["Kind"] && list[0]["Target"] == "Target")
        t["Friendly"] = k == "Heal" || k == "Armor" || k == "Empower";
    t["Caption"] = "";
    t["Effects"] = list;
}
void formula(string s, float x, float y, float width, Ink color, VI values = {}, float size = 18) {
    float full = title->CalcTextSizeA(size, 10000, 0, s.c_str()).x +
        count(s.begin(), s.end(), '?') * (size * 1.28f-title->CalcTextSizeA(size,10000,0,"?").x);
    if (full > width) {
        size *= width / full;
        full = width;
    }
    x -= full / 2;
    int j = 0;
    while (!s.empty()) {
        auto p = s.find('?');
        auto word = s.substr(0, p);
        float w = title->CalcTextSizeA(size, 10000, 0, word.c_str()).x;
        text(word, x + w * .5f, y, size, color);
        x += w;
        if (p == string::npos)
            break;
        float cx = x + size * .64f;
        int v = values.empty() ? 0 : values[(j++) % values.size()];
        box(center(cx, y, size + 2, size + 2), v ? gold : cream, color, 4);
        text(v ? str(v) : "?", cx, y, size - 1, ink);
        x += size * 1.28f;
        s = s.substr(p + 1);
    }
}
// Color follows the acting side. Target labels stay player-relative.
Ink techniqueInk(const J &t,bool parchment){
    const auto &effects=t.at("Effects");
    bool ownSide=friendly(t);
    if(!effects.empty()){
        auto dest=txt(effects.front(),"Target");
        if(dest=="Self" || dest=="Allies") ownSide=true;
        if(dest=="Enemies" || dest=="Others" || hasEffect(t,"Switch Ranks")) ownSide=false;
    }
    bool ally=ownSide;
    if(parchment) return ally?rgb(0x16643d):rgb(0xa32029);
    return ally?mint:rgb(0xff8585);
}
vector<J> effectGroups(const J &t,bool enemy){
    // Keep splash attached to the main hit. Each other destination gets a column.
    if(blankCardText(t.value("Caption","")) && t.at("Effects").size()>1){
        VS labels;
        vector<J> groups;
        for(auto &effect:t["Effects"]){
            J part=t;
            part["Effects"]=J::array({effect});
            string label=targetLine(part,enemy);
            if(txt(effect,"Target")=="Others" && txt(effect,"Kind")=="Damage" && !groups.empty())
                label=labels.front();
            int i=indexOf(labels,label);
            if(i<0){labels.push_back(label);groups.push_back(part);}
            else groups[i]["Effects"].push_back(effect);
        }
        return groups;
    }
    return {};
}
void techniqueText(J &t,float x,float y,float width,bool parchment,VI values={},float size=18,int extra=0,bool enemy=false){
    auto groups=effectGroups(t,enemy);
    if(groups.size()>1){
            float cell=width/groups.size();
            for(int i=0;i<int(groups.size());++i)
                techniqueText(groups[i],x-width/2+cell*(i+.5f),y,cell-5,parchment,values,size,i?0:extra,enemy);
            return;
    }
    if(over(center(x,y+size*.5f,width,2*size+3)) && !guide && !studio && drag<0 && !(parchment && bagOpen)){
        VS keys;
        auto add=[&](string k){if(!has(keys,k) && glossary.count(k)) keys.push_back(k);};
        for(auto &e:t["Effects"]){
            string k=txt(e,"Kind");
            if(k=="Damage" && txt(e,"Target")=="Others") k="Splash";
            if(k=="Summon"){
                auto &pet=petDef(e.value("Creature",0));
                if(pet.value("Form",false)) k="Become";
                if(pet.value("Decoy",false)) k="Decoy";
            }
            add(k);
            if(k=="Combo") add(e.value("BonusKind","Damage"));
        }
        if(t.value("LockMask",0)) add("Lock");
        keywordTip(keys);
    }
    Ink color=techniqueInk(t,parchment);
    formula(info(t,extra),x,y,width,color,values,size);
    Ink subdued=(color&0x00ffffffu)|(((color>>24)*4/5)<<24);
    text(targetLine(t,enemy),x,y+size+1,size-1,subdued,width);
}
string skillPassive(const J &g){
    string s=bonuses(g);
    if(g.value("Trait","")=="Front Pierce"){
        if(!s.empty())s+=", ";
        s+="+2 Piercing Damage in front rank";
    }
    return s;
}
// A blank override stays blank in the catalog so later edits update the card.
string generatedDescription(const J &g) {
    string out;
    auto append=[&](string line){
        if(blankCardText(line)) return;
        if(!out.empty()) out+=" ";
        out+=line;
        if(out.back()!='.' && out.back()!='!' && out.back()!='?') out+=".";
    };
    auto describe=[&](J t){
        if(t.at("Effects").empty()) return;
        auto groups=effectGroups(t,false);
        if(groups.empty()) groups.push_back(t);
        for(auto &part:groups){
            string effect=info(part);
            for(size_t p;(p=effect.find('?'))!=string::npos;) effect.replace(p,1,"Die");
            append(targetLine(part)+": "+effect);
        }
    };
    if(!g.at("Use").empty())
        describe(J{{"Effects",g.at("Use")},{"Friendly",consumableSide(g.at("Use"))==1},
                   {"LongRange",g.value("LongRange",false)},{"Melee",g.value("Melee",false)}});
    if(!g.at("Skill").is_null()) describe(g.at("Skill"));
    string trait=g.value("Trait","");
    if(!trait.empty()) for(auto &entry:defaults.at("Gear"))
        if(entry.value("Trait","")==trait){append(txt(entry,"desc"));break;}
    append(bonuses(g));
    if(g.value("Bank",false)) append("Save 2 gold per battle");
    if(g.value("LargerPack",false)) append("Expand your backpack to 4×4");
    if(g.value("EmptyFlask",false)) append("Sell for "+str(g.value("Price",0)/2)+" gold each");
    return out.empty()?"No effects.":out;
}
string desc(const J &g) {
    auto s = g.value("desc","");
    if(blankCardText(s)) s=generatedDescription(g);
    replace(s.begin(), s.end(), '\n', ' ');
    return s;
}
void pager(int &page, int count, int per, float x, float y, float spread) {
    int n = max(1, (count + per - 1) / per);
    page = clamp(page, 0, n - 1);
    if (n < 2)
        return;
    for (int sign : {-1, 1}) {
        R r = center(x + sign * spread, y, 93, 36);
        if (button(r, sign < 0 ? "‹" : str(page + 1) + "/" + str(n) + "  ›", false, true, 18) || mark(r))
            page = (page + sign + n) % n;
    }
}
struct ChoiceDrag {
    int from=-1, animal=-1;
    bool innate=false, moving=false;
    P start{};
    int arrow=0;
    float entered=0;
} choiceDrag;
bool addingInnate=false;
int addPage=0,addAnimal=0;
void addChoice(bool innate) {
    int animal=game.u[editing].kit.animal;
    bool available=cls(animal)[innate?"Innates":"Gear"].size()<dataSet[innate?"Skills":"Gear"].size()-(innate?0:1);
    R r=center(innate?549:1239,235,42,36);
    button(r,"+",true,available,28);
    if(available && mark(r)){
        addingInnate=innate;addAnimal=animal;addPage=0;
        mode=AddStartingChoice;fresh=false;
    }
}
void startingPicker(){
    bool innate=addingInnate;
    string key=innate?"Innates":"Gear";
    auto &c=cls(addAnimal);
    VI ids=c[key],pool;
    auto labels=names(innate?"Skills":"Gear");
    for(int i=0;i<labels.size();++i) if((innate || i!=retiredSword) && !has(ids,i))pool.push_back(i);
    int pages=max(1,(int(pool.size())+23)/24);
    R panel=center(720,450,1200,680);
    box({0,0,1440,900},rgb(0x08051a,208),0,0);
    box(panel,rgb(0x231f36),gold,22,3);
    text(innate?"Add innate":"Add gear",720,151,32,gold);
    auto hit=[](R r){if(!press || !over(r))return false;press=false;return true;};
    R close=center(1271,152,54,43);
    button(close,"X");
    if(hit(close)||(press&&!over(panel))){press=false;cancel();return;}
    for(int j=0;j<24 && addPage*24+j<pool.size();++j){
        int id=pool[addPage*24+j];
        float x=291+286*(j%4),y=235+84*(j/4);
        R tile=center(x,y,278,76);
        box(tile,rgb(over(tile)?0x534055:0x353148),over(tile)?gold:rgb(0x62516a),12,2);
        icon(innate?int(skill(id)["Art"]):int(gear(id)["art"]),x-102,y,54);
        text(labels[id],x+31,y,20,cream,196);
        if(hit(tile)){
            change([&]{c[key].push_back(id);});
            if(has(cls(addAnimal)[key].get<VI>(),id)){
                (innate?innatePage:gearPage)=ids.size()/(innate?4:8);
                toast("Added "+labels[id]);
            }
            return;
        }
    }
    if(pages>1){
        text(str(addPage+1)+" / "+str(pages),720,740,22,cream);
        for(int sign:{-1,1}){
            R r=center(720+sign*144,740,125,43);
            button(r,sign<0?"Back":"Next");
            if(hit(r))addPage=(addPage+sign+pages)%pages;
        }
    }
}
int partyCardStat(const Kit &kit, const string &key) {
    return view == Build ? kit.stat(key) : cls(kit.animal).value(key, 0);
}
void useMarker(J &tech, float x, float y, int casts = -1) {
    int uses = tech.value("Uses", 1);
    if (studio)
        casts = 0; // Show the configured limit even on spent cards.
    if (!studio && (uses == 1 || (uses == 2 && casts >= 2)))
        return;
    if (casts >= 0)
        box(center(x, y, 32, 22), rgb(0x30283e), 0, 7);
    if (mark(center(x, y, 34, 23)))
        pendingUseCycle = &tech;
    if (uses != 0)
        text(uses == 1 || casts == 1 ? "x1" : "x2", x, y, 19, gold, 28);
    else if (uses == 0) {
        // Draw a continuous infinity loop even when the title font lacks the glyph.
        for (float sign : {-1.f, 1.f})
            dl->AddBezierCubic({x, y}, {x + sign * 14, y - 17}, {x + sign * 14, y + 17},
                               {x, y}, gold, 3.2f, 24);
    }
}
R gearBounds(int j, bool compact) {
    return {727.f + j % 2 * 341, 271.f + j / 2 * (compact ? 123 : 157), 329, compact ? 114.f : 144.f};
}
void togglePick(VI &picks, int id) {
    if (has(picks, id))
        picks[indexOf(picks, id)] = -1;
    else if (has(picks, -1))
        picks[indexOf(picks, -1)] = id;
    else
        picks = {picks[1], id};
}
int clickedGear = -1;
Kit previewKit(const Kit &kit) {
    Kit next = kit;
    if (view == Build && !studio) {
        const auto &ids = cls(kit.animal)["Gear"];
        for (int j = 0; j < 8 && gearPage * 8 + j < ids.size(); ++j) {
            if (!over(gearBounds(j, ids.size() > 6)))
                continue;
            int id = ids[gearPage * 8 + j];
            if (clickedGear == id && !press)
                return next;
            togglePick(next.items, id);
            break;
        }
    }
    clickedGear = -1;
    return next;
}
Ink changeColor(int delta) { return delta > 0 ? rgb(0x7fff9b) : rgb(0xff8080); }
string signedChange(int delta) { return (delta > 0 ? "+" : "") + str(delta); }
bool manageParty=false;
void assignments(int hero,float x,float y){
    int n=0;for(int s=0;s<4;s++)n+=lobby->occupied(s);
    int j=0;
    for(int i=3;i>=0;--i)if(lobby->occupied(i)){
        float cx=x+(j-(n-1)*.5f)*50;
        bool selected=lobby->controller(hero)==i;
        auto b=center(cx,y,46,30);
        box(b,selected?gold:over(b)?rgb(0x695585):rgb(0x302940),lobby->seat()==i?mint:ink,10);
        Ink col=selected?brown:cream;
        circle(cx-8,y-5,4,col);box(center(cx-8,y+4,14,7),col,0,3);
        text(str(++j),cx+8,y,17,col);
        if(click(b))lobby->assign(hero,i);
    }
}
// Keep class IDs stable for kits, art, saves and network messages.
VI rosterOrder(){
    int count=int(dataSet.at("Classes").size());
    VI order;
    vector<bool> seen(count);
    auto add=[&](int id){
        if(valid(seen,id) && !seen[id]){
            seen[id]=true;
            order.push_back(id);
        }
    };
    if(auto it=dataSet.find("RosterOrder");it!=dataSet.end() && it->is_array())
        for(auto &id:*it)if(id.is_number_integer())add(id.get<int>());
    for(int id=0;id<count;++id)add(id);
    return order;
}
R rosterTile(int i){return {43.f+i%5*169,215.f+i/5*109,158,103};}
struct RosterDrag {
    int from=-1;
    P start{};
    bool moving=false;
    int arrow=0;
    float entered=0;
} rosterDrag;
int reorderRoster(VI &order){
    auto &d=rosterDrag;
    if(!studio || mode!=None || blockMark || guide || rightPress || (!testing && !IsWindowFocused())){
        d={};
        return -1;
    }
    int first=rosterPage*30, count=min(30,int(order.size())-first);
    if(press && !release){
        for(int i=0;i<count;++i)if(over(rosterTile(i))){
            d={first+i,mouse};
            press=false;
            break;
        }
    }
    if(!valid(order,d.from))return -1;
    d.moving|=hypotf(mouse.x-d.start.x,mouse.y-d.start.y)>6;
    if(!d.moving){
        if(release){d={};press=true;}
        return -1;
    }
    if(order.size()>30 && !release){
        int arrow=0;
        for(int sign:{-1,1})if(over(center(1154+sign*165,755,93,36)))arrow=sign;
        if(arrow!=d.arrow){d.arrow=arrow;d.entered=now;}
        if(arrow && now-d.entered>.5f){
            int pages=(int(order.size())+29)/30;
            rosterPage=(rosterPage+pages+arrow)%pages;
            d.entered=now;
            return d.from;
        }
    }
    // Use the original tile midpoints so the live preview never moves the hit targets.
    int dest=d.from;
    if(over({35,210,850,float((count+4)/5*109)})){
        int row=int(mouse.y-210)/109, col=0;
        while(col<5 && mouse.x>=rosterTile(col).cx())++col;
        int gap=first+min(count,row*5+col);
        dest=gap-(gap>d.from);
        int held=order[d.from];
        order.erase(order.begin()+d.from);
        order.insert(order.begin()+dest,held);
    }
    if(release){
        if(dest!=d.from)change([&]{dataSet["RosterOrder"]=order;});
        d={};
        return -1;
    }
    return dest;
}
void startingPartyControls(){
    PartyLineup selected{};
    for(int i=0;i<selected.size();++i)selected[i]=game.u[i].kit.animal;
    auto current=startingParty();
    bool same=selected==current;
    auto action=[](R r,string label,bool enabled,bool primary){
        button(r,label,primary,enabled,21);
        return enabled && !guide && rosterDrag.from<0 && mark(r);
    };
    if(action({916,793,281,62},same?"Current default party":"Save as default party",!same,!same)){
        change([&]{dataSet["StartingParty"]=selected;});
        if(startingParty()==selected)toast("Default party saved");
    }
    if(action({1209,793,184,62},"Restore original",current!=originalParty,false)){
        change([]{dataSet.erase("StartingParty");});
        if(startingParty()!=originalParty)return;
        for(int i=0;i<originalParty.size();++i)
            if(selected[i]!=originalParty[i])game.u[i].kit.choose(originalParty[i]);
        innatePage=gearPage=0;
        toast("Original starting party restored");
    }
}
void choose() {
    if(view!=Choose)rosterDrag={};
    backdrop();
    if (lobby->id) {
        text(to_string(lobby->id),175,23,18,peach,280);
        if (button({994, 9, 160, 40}, "Copy ID"))
            copyRoom();
        if (button({1165, 9, 144, 40}, "Invite"))
            invite();
    }
    bool build = view == Build;
    if(lobby->couch && !studio)text("P"+str(4-lobby->seat())+"   •   Select your hero",183,24,18,mint);
    if(lobby->multiplayer())for(int i=0;i<4;i++)assignments(i,204+i*341,71);
    text(build ? "Build your hero" : "Choose your heroes", 720, lobby->multiplayer()?27:studio ? 62 : 51, studio ? 34 : 43, gold, 650,
         true);
    for (int i = 0; i < 4; i++) {
        auto &k = game.u[i].kit;
        float x = 43 + i * 341;
        R r = {x, 90, 329, 112};
        box(r, editing == i ? rgb(0x503c37) : rgb(0x27273d), editing == i ? gold : rgb(0x63566b), 15, 3);
        portrait(k.animal, x + 46, 146, 76);
        text(txt(cls(k.animal)), x + 199, 113, 23, cream, 233);
        string role = i == 0 ? "Rear" : i == 3 ? "Front" : "Rank " + str(4 - i);
        if(lobby->couch)role+="   •   P"+str(4-lobby->controller(i));
        else if (lobby->id)
            role += string("  •  ") + (lobby->mine(i) ? "You"
                                       : lobby->mine(i)   ? "Open"
                                       : lobby->ready[i]  ? "Ready"
                                                          : "Choosing");
        auto next = editing == i ? previewKit(k) : k;
        vector<pair<string,int>> bonuses;
        if (next.items != k.items) {
            for (auto [key,label] : map<string,string>{{"Armor","Armor"},
                    {"Rerolls","Rerolls"},{"PathDice","Path dice"},{"LargerPack","Pack"}}) {
                auto value = [&](const Kit &kit) {
                    if (key != "LargerPack") return kit.stat(key);
                    for (int id : kit.items)
                        if (id >= 0 && gear(id).value(key,false)) return 4;
                    return 3;
                };
                int after = value(next), delta = after - value(k);
                if (delta)
                    bonuses.emplace_back(label + " " + (key=="LargerPack" ? str(after)+"×"+str(after) : signedChange(delta)),delta);
            }
        }
        if (bonuses.empty())
            text(k.ok() ? role : !k.space() ? "Gear won't fit" : "Finish choices", x + 199, 139, 17, gold);
        else {
            float width = 230.f / bonuses.size();
            for (int j=0;j<bonuses.size();++j)
                text(bonuses[j].first,x+84+(j+.5f)*width,139,17,changeColor(bonuses[j].second),width-4);
        }
        int n = partyCardStat(next, "Dice"), diceDelta = n-partyCardStat(k,"Dice");
        int hp = partyCardStat(next,"Health"), hpDelta = hp-partyCardStat(k,"Health");
        float extra = (hpDelta ? 39 : 0) + (diceDelta ? 32 : 0);
        float pitch = min(26.f, (153.f-extra) / n), a = x + 199 - (n * pitch + 70 + extra) / 2;
        icon(2, a + 12, 174, 26);
        text(str(hp), a + 43, 174, 19, hpDelta ? changeColor(hpDelta) : peach, 35);
        if (hpDelta) {
            text(signedChange(hpDelta), a+82,174,17,changeColor(hpDelta),37);
            a += 39;
        }
        for (int j = 0; j < n; j++)
            die(a + 68 + (j + .5f) * pitch, 173, pitch * .79f, 6,{},false,classHue(k.animal));
        if (diceDelta)
            text(signedChange(diceDelta),a+84+n*pitch,174,18,changeColor(diceDelta),31);
        if(lobby->couch)padUI::focus(r);
        if (lobby->mine(i) && (click(r) || mark(center(x + 46, 146, 76, 76)))) {
            editing = i;
            innatePage = gearPage = 0;
        }
        prop(center(x + 199, 113, 223, 26), cls(k.animal), "Name");
        prop(center(a + 43, 174, 49, 28), cls(k.animal), "Health");
        prop(center(a + 68 + n * pitch / 2, 173, n * pitch, 28), cls(k.animal), "Dice");
    }
    if(lobby->couch && !lobby->mine(editing)){
        // Keep the current loadout visible until a player explicitly selects
        // their own portrait. Prevent edits to another seat's build.
        if(!studio && press && mouse.y>202){
            press=false;toast("P"+str(4-lobby->seat())+"   •   Select your hero first");
        }
    }
    if(!lobby->couch && !lobby->mine(editing)){text("Select a player above a hero to take control",720,415,29,gold);if(lobby->owner() && button(center(720,515,320,55),"Start run"))lobby->start();return;}
    auto &kit = game.u[editing].kit;
    static float selectedAt=-1;
    if (!build) {
        VI order=rosterOrder();
        int total = int(order.size());
        rosterPage=clamp(rosterPage,0,(total-1)/30);
        pager(rosterPage, total, 30, 1154, 755, 165);
        int heldSlot=reorderRoster(order);
        for (int i = 0; i < 30 && rosterPage * 30 + i < total; i++) {
            int slot=rosterPage*30+i, id=order[slot];
            R r=rosterTile(i);
            if(slot==heldSlot){
                box(r,rgb(0x203e40),mint,16,3);
                portrait(id,r.cx(),r.cy()-11,80,0,1,rgb(0xffffff,88));
                text("Drop here",r.cx(),r.cy()+37,17,mint);
                continue;
            }
            bool hot=heldSlot<0 && over(r);
            box(r,
                id == kit.animal ? rgb(0x775131)
                : hot            ? rgb(0x403951)
                                 : rgb(0x282539),
                id == kit.animal ? gold : rgb(0x64516a), 16, 3);
            portrait(id, r.cx(), r.cy() - 11, hot ? 88 : 80);
            text(txt(cls(id)), r.cx(), r.cy() + 37, 18, id == kit.animal ? gold : cream, 146);
            if(heldSlot>=0)continue;
            prop(center(r.cx(), r.cy() + 37, 148, 21), cls(id), "Name");
            if (click(r) || mark(center(r.cx(), r.cy() - 11, 140, 80))) {
                kit.choose(id);
                lobby->preview(editing);
                selectedAt=now;
                innatePage = gearPage = 0;
            }
        }
        auto &c=cls(kit.animal);
        box({916, 215, 477, 562}, rgb(0x231f32, 242), rgb(0x82624b), 20, 3);
        text(txt(c), 1154, 262, 36, gold, 451);
        prop(center(1154, 262, 438, 39), c, "Name");
        text(txt(c, "Title"), 1154, 303, 22);
        prop(center(1154, 303, 421, 27), c, "Title");
        portrait(kit.animal, 1154, 456, 259-34*powf(1-clamp((now-selectedAt)/.22f,0.f,1.f),3), .02f * sinf(now * 3));
        text(str(c["Health"]) + " base HP", 1070, 624, 22);
        text(str(c["Dice"]) + " base dice", 1260, 624, 22);
        prop(center(1070, 624, 170, 28), c, "Health");
        prop(center(1260, 624, 167, 28), c, "Dice");
        text("Starting innates", 1155, 682, 18, peach);
        for (int i = 0; i < 2; i++)
            text(kit.skills[i] >= 0 ? txt(skill(kit.skills[i])) : "Choose skill", 1045 + i * 220, 720, 21,
                 cream, 211);
        if(studio && !lobby->id)startingPartyControls();
        else if (button({916, 793, 477, 62}, "Choose skills & gear  »", true, true, 27))
            view = Build;
        if(heldSlot>=0){
            int id=order[heldSlot];
            float x=clamp(mouse.x+18,77.f,1363.f), y=clamp(mouse.y-50,56.f,844.f);
            box(center(x,y,144,102),rgb(0x30283e,242),gold,15,3);
            portrait(id,x,y-11,81);
            text(txt(cls(id)),x,y+36,17,gold,134);
        }
        return;
    }
    auto &c=cls(kit.animal);
    string changedList;
    VI revised;
    // Wait for a click or a drag before letting an inline field consume the press.
    if(!studio || mode!=None || choiceDrag.animal!=kit.animal || rightPress)choiceDrag={};
    if(choiceDrag.from>=0){
        auto &d=choiceDrag;
        if(hypotf(mouse.x-d.start.x,mouse.y-d.start.y)>6)d.moving=true;
        if(release && !d.moving){
            choiceDrag={};
            press=true;
        }
    }
    for (bool innate : {true, false}) {
        string key = innate ? "Innates" : "Gear";
        VI ids = c[key];
        VI &picks = innate ? kit.skills : kit.items;
        int per = innate ? 4 : 8;
        int &page = innate ? innatePage : gearPage;
        float x = innate ? 375 : 1065;
        if(studio)addChoice(innate);
        if(choiceDrag.from>=0 && choiceDrag.innate==innate && ids.size()>per){
            int arrow=0;
            for(int sign:{-1,1})if(over(center(x+sign*261,235,93,36)))arrow=sign;
            if(arrow!=choiceDrag.arrow){choiceDrag.arrow=arrow;choiceDrag.entered=now;}
            if(arrow && now-choiceDrag.entered>.48f){
                int pages=(int(ids.size())+per-1)/per;
                page=(page+arrow+pages)%pages;
                choiceDrag.entered=now;
            }
        }
        pager(page, ids.size(), per, x, 235, 261);
        text(string(innate ? "Innate skills" : "Starting gear") + "    •    " +
                 str(2 - count(picks.begin(), picks.end(), -1)) + " / 2",
             x, 235, 29, gold);

        for (int j = 0; j < per && page * per + j < ids.size(); j++) {
            int slot = page * per + j, id = ids[slot];
            bool selected = has(picks, id), compact = ids.size() > 6;
            R r = innate ? R{42.f + j % 2 * 336, 271.f + j / 2 * 236, 324, 223}
                         : gearBounds(j,compact);
            float cx = r.cx(), cy = r.cy();
            R minus=center(innate?r.x+r.w-19:r.x+18,r.y+17,28,28);
            if(studio){
                selected=slot<2;
                if(mode==None && !blockMark && press && !release && over(r)){
                    press=false;
                    if(over(minus)){
                        if(ids.size()>2){
                            changedList=key;
                            revised=ids;
                            revised.erase(revised.begin()+slot);
                        }
                        toast("Keep at least two choices");
                    }else choiceDrag={slot,kit.animal,innate,false,mouse};
                }
                if(choiceDrag.moving && choiceDrag.innate==innate && over(r) && release){
                    int from=choiceDrag.from;
                    choiceDrag={};
                    if(valid(ids,from) && from!=slot){
                        changedList=key;
                        revised=ids;
                        revised.erase(revised.begin()+from);
                        revised.insert(revised.begin()+slot,ids[from]);
                    }
                }
            }
            box(r,
                selected  ? rgb(0x3c3943)
                : over(r) ? rgb(0x403951)
                          : rgb(0x28253b),
                selected ? gold : rgb(0x62516a), 15, selected ? 3 : 2);
            if (click(r)) {
                togglePick(picks,id);
                lobby->preview(editing);
                if (!innate) clickedGear=id;
            }
            if (selected && !studio) {
                float mx = innate ? r.x + r.w - 20 : r.x + 19;
                float my=r.y+19;
                circle(mx,my+1,12.5f,rgb(0x372236));
                circle(mx,my,12,gold);
                circle(mx,my-1,10.6f,rgb(0xffe58a));
                P check[]={{mx-5.4f,my},{mx-1.5f,my+4},{mx+5.8f,my-4.5f}};
                dl->AddPolyline(check,3,brown,0,3.1f);
                for(P p:check)circle(p.x,p.y,1.55f,brown);
            }
            if (studio)
                option(center(cx - 115, cy - (innate ? 71 : 22), 52, 48), names(innate ? "Skills" : "Gear"),
                       [=, &c](int v) mutable {
                           int old = indexOf(ids, v);
                           if (old >= 0)
                               swap(ids[old], ids[slot]);
                           else
                               ids[slot] = v;
                           c[key] = ids;
                       });
            if (innate) {
                auto &d = skill(id);
                icon(d["Art"], cx - 121, cy - 71, 52);
                text(txt(d), cx + 10, cy - 71, 24, gold, 224);
                prop(center(cx + 10, cy - 71, 219, 27), d, "Name");
                bool three=triple(d);
                for(int n=0;n<(three?3:2);++n){
                    auto &t=d[n==2?"Third":n?"Second":"First"];
                    if(three){
                        float top=cy-46+n*51;
                        box({cx-148,top,296,49},rgb(0x1d1a2d));
                        need(t,cx-123,top+24,txt(t,"Rule").find('&')==string::npos?32:21,true);
                        text(txt(t),cx+10,top+9,17,cream,168);
                        useMarker(t,cx+125,top+10);
                        techniqueText(t,cx+10,top+25,studio?173:214,false,{},13);
                        editTech(t,center(cx+10,top+9,188,17),center(cx+10,top+25,174,15));
                        continue;
                    }
                    float y = cy - 31 + n * 74;
                    box({cx - 148, y - 13, 296, 70}, rgb(0x1d1a2d));
                    float side = txt(t,"Rule").find('&') == string::npos ? 34 : 27;
                    need(t, cx - 122, y + 21, side, true);
                    int shape=formIcon(t);
                    if(shape>=0) icon(shape,cx-80,y+6,34);
                    text(txt(t), cx + 10, y, 21, cream, shape>=0?139:!studio && t.value("Uses", 1) == 1 ? 208 : 188);
                    useMarker(t, cx + 125, y - 4);
                    techniqueText(t,cx+10,y+22, studio ? 174 : 216,
                            false,{},17);
                    editTech(t, center(cx + 10, y, 188, 22), center(cx + 10, y + 22, 174, 20));
                }
            } else {
                auto &g = gear(id);
                icon(g["art"], cx - 112, cy - 24, compact ? 45 : 61);
                gearButton(g, cx + 132, cy - 5);
                footprint(g, r.x + r.w - 11, r.y + 10);
                text(txt(g, "name"), cx + 18, cy - 37, 22, gold, 203);
                prop(center(cx + 18, cy - 37, 207, 25), g, "name");
                auto &t = g["Skill"];
                text(t.is_null() ? g["Use"].empty() ? "Passive" : "Consumable" : txt(t), cx + 18, cy - 7, 20,
                     cream, !t.is_null() && t.value("Uses", 1) != 1 ? 188 : 216);
                if (t.is_null()) {
                    gearText(desc(g), cx + 18, cy + 29, 17, cream, 274,compact?2:3);
                    prop(center(cx + 18, cy + 27, 257, 24), g, "desc");
                } else {
                    float y = cy + (compact ? 13 : 17);
                    float side = txt(t,"Rule").find('&') == string::npos ? 33 : compact ? 21 : 28;
                    need(t, cx - 112, y+10, side, true);
                    useMarker(t, cx + 134, studio ? cy + 20 : cy - 7);
                    techniqueText(t,cx+(studio?-4:18), y, studio ? 158 : 224, false,{},compact?15:17);
                    editTech(t, center(cx + 18, cy - 7, 212, 22), center(cx - 4, y, 158, 22));
                    auto passive=skillPassive(g);
                    if (!passive.empty())
                        text(passive, cx + 18, y + (compact?32:36), compact?12:14, mint, 220);
                }
            }
            if(studio){
                bool enabled=ids.size()>2;
                circle(minus.cx(),minus.cy(),14,ink);
                circle(minus.cx(),minus.cy(),12,enabled?rgb(over(minus)?0xff6259:0xb54151):rgb(0x575268));
                line(minus.cx()-6,minus.cy(),minus.cx()+6,minus.cy(),cream,3);
                padUI::focus(minus);
                if(choiceDrag.moving && choiceDrag.innate==innate){
                    if(slot==choiceDrag.from)box(r,rgb(0x100b22,152),gold,15,2);
                    else if(over(r))box(r,rgb(0x81ffc6,40),mint,15,4);
                }
            }
        }
    }
    if(studio){
        text("Drag to reorder   •   First two are defaults",675,820,22,gold,680);
        if(choiceDrag.moving){
            auto &d=choiceDrag;
            int id=c[d.innate?"Innates":"Gear"].at(d.from);
            auto &obj=d.innate?skill(id):gear(id);
            float x=clamp(mouse.x,140.f,1300.f),y=clamp(mouse.y-48,40.f,860.f);
            box(center(x,y+5,266,64),rgb(0x100b22,185));
            box(center(x,y,266,64),rgb(0x39324a),gold,14,3);
            icon(obj[d.innate?"Art":"art"],x-100,y,44);
            text(txt(obj,d.innate?"Name":"name"),x+24,y,21,cream,193);
        }
        if(release)choiceDrag={};
        if(!changedList.empty())change([&]{c[changedList]=revised;});
    }
    if (button({42, 790, 225, 62}, "‹  Classes"))
        view = Choose;
    bool ready = true;
    for (int i = 0; i < 4; i++)
        ready &= game.u[i].kit.ok() && (!lobby->id || lobby->mine(i) || lobby->ready[i]);
    if (button({1080, 790, 316, 62},
               !lobby->owner() ? "Ready up"
               : ready         ? "Enter dungeon  »"
                               : "Finish choices",
               true, lobby->owner() ? ready : kit.ok(), 25)) {
        resetInput();
        if (lobby->owner())
            lobby->start();
        else
            lobby->submit(true);
    }
}
void pack(bool shop) {
    auto &h = game.u[packSeat];
    int n = h.size();
    float cell = 360.f / n;
    float x = shop ? 956 : 390, y = shop ? 280 : 288;
    if (!shop) {
        popup(h.name() + "’s backpack", 760, 555, false);
        if (button({1035, 193, 41, 40}, "×") || mark({1035, 193, 41, 40})) {
            resetInput();
            return;
        }
    }
    for(int j=0;j<n*n;j++)padUI::focus({x+j%n*cell,y+j/n*cell,cell,cell});
    for (int j = 0; j < n * n; j++)
        box({x + j % n * cell, y + j / n * cell, cell - 1, cell - 1}, rgb(0x181322), rgb(0x48394e), 9);
    if(!shop) for(int i=0;i<4;++i){
        auto b=center(455+i*177,132,170,59);
        box(b,rgb(0x322940),i==packSeat?gold:ink,12);
        portrait(game.u[i].kit.animal,b.x+26,132,47);
        text(game.u[i].name(),b.cx()+21,132,17,cream,110);
        if(i!=packSeat && (click(b) || (release && over(b) && (moving>=0||pile>=0)))){
            int id=pile>=0?pile:moving;
            if(id>=0){
                auto &dst=game.u[i];auto slot=dst.fit(id);
                if(coin(id)){
                    slot=dst.fit(dst.newPile());
                    for(auto q:dst.bag)if(coin(q.id)&&q.stored+coinsHeld<=goldStackLimit)slot=q;
                }
                if(slot)send({Give,id,packSeat,i,slot->x,slot->y,slot->r,coinsHeld});
                else toast("No room in that pack");
            }else packSeat=i;
            picked=moving=pile=-1;return;
        }
    }
    if(moving>=0 && h.item(moving)<0)moving=-1;
    if (h.item(picked) < 0)
        picked = h.bag.empty() ? -1 : h.bag[0].id;
    if(pile>=0 && h.item(pile)<0) pile=-1;
    if(rightPress) pile=-1;
    if(!studio && !shop && over({x,y,360,360})) {
        int col=int((mouse.x-x)/cell), row=int((mouse.y-y)/cell), at=-1;
        for(auto a:h.bag) if(coin(a.id)&&a.x==col&&a.y==row) at=a.id;
        if(press && (pile>=0 || at>=0)) {
            press=false;
            if(pile>=0 && pile!=at) {
                send({Give,pile,packSeat,packSeat,col,row,0,coinsHeld});
                pile=-1;
            } else {
                picked=at;
                sound(fx::liftGold);
                coinsHeld=pile==at?min(coinsHeld+1,h.bag[h.item(at)].stored):1;
                pile=at; coinAt=now;coinDown=true;origin=mouse;
            }
        }
    }
    if(pile>=0 && coinDown) {
        bool dragged=abs(mouse.x-origin.x)+abs(mouse.y-origin.y)>8;
        if(dragged||now-coinAt>.28f) coinsHeld=h.bag[h.item(pile)].stored;
        if(release) {
            coinDown=false;
            if(dragged && over({x,y,360,360})) {
                send({Give,pile,packSeat,packSeat,int((mouse.x-x)/cell),int((mouse.y-y)/cell),0,coinsHeld});
                pile=-1;
            }
        }
    }
    if(rightPress)moving=-1;
    bool rotate = padUI::rotate && !studio && !blockMark;
    auto draw = [&](Piece p, bool ghost) {
        R r = p.worn() ? shop ? center(906, 318, 69, 69) : center(425, 239, 65, 65)
                       : R{x + p.x * cell + 2, y + p.y * cell + 2, p.w() * cell - 4, p.h() * cell - 4};
        if (!ghost && moving<0 && (click(r,false) || mark(r))) {
            picked = p.id;
            if (!p.worn() && !studio) {
                moving = p.id;
                rotation = p.r;
                origin = mouse;
            }
        }
        box(r, ghost ? h.fits(p) ? rgb(0x456654) : rgb(0x963742) : rgb(0x514559),
            p.id == picked ? gold : rgb(0x957463), 11);
        float t = clamp((now - slideAt) / .22f, 0.f, 1.f), a = clamp((now - spinAt) / .2f, 0.f, 1.f);
        float b = p.id == lastMoved ? sinf(t * 2 * PI) * (1 - t) : 0;
        inventoryArt(p,r,(p.r - (p.id == lastMoved ? powf(1 - a, 3) : 0)) * PI / 2,b);
        if(coin(p.id) || gear(p.id).value("EmptyFlask",false)) text(str(p.stored),r.cx(),r.cy()+15,22,cream,45,true);
        if (p.worn())
            text("Worn", r.cx(), r.y + r.h + 12, 15, mint);
    };
    for (auto p : h.bag)
        if (p.id != moving)
            draw(p, false);
    if (picked < 0) {
        text("Empty pack", shop ? 1136 : 916, shop ? 715 : 458);
        return;
    }
    Piece p = h.bag[h.item(picked)];
    auto &g = gear(p.id);
    int stored = p.stored;
    if(coin(p.id)){
        icon(9,915,354,104);
        text(str(p.stored)+" gold",915,440,25,gold);
        text("Click to count, hold for all",915,484,18);
        text(padUI::active?"Press right stick to cancel":"Right-click to cancel",915,511,17,peach);
        if(pile>=0){
            icon(9,mouse.x,mouse.y,48);
            text(str(coinsHeld),mouse.x,mouse.y+12,20,cream,42,true);
        }
        return;
    }
    if (shop) {
        text(txt(g, "name"), 1136, 671, 23, gold);
        prop(center(1136, 671, 240, 26), g, "name");
        string detail = g.value("Bank", false) ? str(stored) + " gold inside • Selling forfeits savings"
                        : g["Skill"].is_null() ? desc(g)
                                               : info(g["Skill"]);
        if(!g["Skill"].is_null()) techniqueText(g["Skill"],1136,699,470,false);
        else text(detail, 1136, 705, 18, cream, 470);
        if (g.value("Bank", false)) {
            if (button(center(1031, 764, 183, 53), "Break +" + str(stored) + " gold", true, true, 19))
                send({BreakBank, p.id, packSeat});
        } else if (p.worn())
            text("Worn • 0 cells", 1031, 764, 18, mint);
        else
            rotate |= button(center(1031, 764, 183, 53), "Rotate  (R)",false,true,22,false);
        if (button(center(1241, 764, 202, 53), "Sell  •  " + str(g.value("Price", 0) / 2) + " gold"))
            send({Sell, p.id, packSeat});
        text("Select an item in the grid to sell it.", 1136, 814, 16, peach);
    } else {
        icon(g["art"], 915, 349, 111);
        footprint(g, 1041, 296);
        text(txt(g, "name"), 915, 429, 24, gold, 280);
        prop(center(915, 429, 270, 27), g, "name");
        if (g["Skill"].is_null()) {
            gearText(desc(g), 915, 483, 19, cream, 294);
            prop(center(915, 469, 292, 26), g, "desc");
        } else {
            auto &t = g["Skill"];
            if (studio) useMarker(t, 1036, 447);
            need(t, 813, 478, 35);
            text(txt(t), 951, 469, 20, cream, 194);
            techniqueText(t,942,493,180,false);
            editTech(t, center(951, 469, 190, 24), center(942, 493, 178, 21));
        }
        if (studio) {
            if(coin(p.id)) return;
            gearButton(g, 915, 588);
            int j = 0;
            for (string key : {"Price"}) {
                R r = center(814 + j % 3 * 103, 542 + j / 3 * 38, 100, 31);
                text(key + " " + str(g[key]), r.cx(), r.cy(), 16, gold, 98);
                prop(r, g, key);
                j++;
            }
        } else {
            if (!p.worn())
                rotate |= button({798, 531, 234, 51}, padUI::active?"Rotate":"Rotate   (R)",false,true,22,false);
            if (g.value("Bank", false) &&
                button({798, 592, 234, 51}, "Break   +" + str(stored) + " gold", true))
                send({BreakBank, p.id, packSeat});
            if (!g["Use"].empty() && button({798, 592, 234, 51}, "Use item", true,
                                            game.phase == Battle && game.actor == packSeat)) {
                resetInput();
                startItem(p.id);
            }
        }
        if(padUI::active)padUI::hints(477,690);else text("Drag to rearrange. Press R to rotate.", 720, 690, 21);
    }
    if (rotate && !p.worn()) {
        lastMoved = p.id;
        spinAt = now;
        rotation = ((moving < 0 ? p.r : rotation) + 1) % 4;
        if (moving >= 0) sound("Rotate item");
    }
    if (moving >= 0 || rotate && !p.worn()) {
        p.r = rotation;
        if (moving >= 0 && (abs(mouse.x - origin.x) + abs(mouse.y - origin.y) > 5)) {
            p.x = roundf((mouse.x - x) / cell - p.w() * .5f);
            p.y = roundf((mouse.y - y) / cell - p.h() * .5f);
        }
        p.x = clamp(p.x, 0, n - p.w());
        p.y = clamp(p.y, 0, n - p.h());
        draw(p, true);
        if ((release && abs(mouse.x-origin.x)+abs(mouse.y-origin.y)>5) || (press && over({x,y,360,360})) || moving < 0) {
            bool turnOnly = moving < 0;
            moving = -1;
            if (h.fits(p)) {
                const auto &old = h.bag[h.item(p.id)];
                bool shifted = old.x != p.x || old.y != p.y;
                if (!shifted && old.r == p.r) return;
                if (turnOnly) sound("Rotate item");
                else if (shifted) sound("Move item");
                send({Move, p.id, packSeat, -1, p.x, p.y, p.r});
                slideAt = now;
                lastMoved = p.id;
            } else
                toast("That space is blocked");
        }
    }
}
void miniPack() {
    int seat = game.phase == Battle && lobby->mine(game.actor) ? game.actor : lobby->seat();
    if (seat < 0)
        return;
    if (bagOpen) return;
    R r = packPreview();
    bool hot = over(r) && drag < 0 && !guide;
    padUI::focus(r);
    if (hot && (click(r) || mark(r))) {
        bagOpen = true;
        packStarted = now;
        picked=moving=pile=-1;packSeat = seat;
    }
    auto &h = game.u[seat];
    box(r, hot ? rgb(0x504162) : rgb(0x312a42), hot ? gold : rgb(0x79677b), 10, hot ? 3 : 2);
    icon(8, r.x + 49, r.cy(), 72);
    int n = h.size();
    float s = 64.f / n;
    for (int i = 0; i < n * n; i++)
        box({r.x + 102 + i % n * s, r.y + 5 + i / n * s, s - 1, s - 1}, rgb(0x171426), 0, 2);
    for (auto p : h.bag)
        if (!p.worn()) {
            R t = {r.x + 102 + p.x * s, r.y + 5 + p.y * s, p.w() * s - 1, p.h() * s - 1};
            box(t, rgb(0x58506b), rgb(0xb69155), 2, 1);
            inventoryArt(p,t,p.r*PI/2);
        }
    if (studio && !hot) mark(r);
}
void openPackPanel() {
    float t = clamp((now - packStarted) / .23f, 0.f, 1.f);
    float ease = 1 - powf(1 - t, 3);
    box({-margin,-padY,1440+2*margin,900+2*padY}, rgb(0x070516, int(183*ease)), 0, 0);
    padUI::stops.clear();
    if (t >= 1) {
        if(press && !over(center(720,132,710,60)) && !over(center(720,450,760,555)) && mode==None) {
            press=false; moving=pile=-1; bagOpen=false; return;
        }
        pack(false);
        return;
    }
    // Animate the live grid and item art together. Ignore panel input until it lands.
    int first = dl->VtxBuffer.Size;
    bool oldBlock = blockMark;
    blockMark = true;
    press = release = false;
    pack(false);
    blockMark = oldBlock;
    R r = packPreview();
    float zoom = .16f + .84f*ease + .042f*sinf(PI*t);
    for (int i = first; i < dl->VtxBuffer.Size; ++i) {
        auto &p = dl->VtxBuffer[i].pos;
        p.x = r.cx() + (720-r.cx())*ease + (p.x-720)*zoom;
        p.y = r.cy() + (450-r.cy())*ease + (p.y-450)*zoom;
    }
}
#include "supplies.hpp"
void corridor(float progress, bool departing, bool stopped);
bool oddsOpen=false;
int forgeHero=-1,forgeKey=-1;
array<int,5> pathOdds(int count){
    static map<int,array<int,5>> cache;
    if(cache.count(count))return cache.at(count);
    array<int,5> hits{};
    int total=1;
    for(int i=0;i<count;i++)total*=6;
    VI roll(count);
    for(int n=0;n<total;n++){
        int m=n;
        for(auto &v:roll){v=1+m%6;m/=6;}
        PathBonuses b(roll);
        hits[0]+=*min_element(roll.begin(),roll.end())<=4;
        hits[1]+=has(roll,5);hits[2]+=has(roll,6);
        hits[3]+=b.merchant;hits[4]+=b.forge;
    }
    for(auto &v:hits)v=int(round(100.*v/total));
    return cache[count]=hits;
}
const VS routes={"Minor encounter","Major encounter","Mystery event","Bogren merchant","Runeforge","Campsite"};
const array<Ink,6> routeInk={rgb(0x64caff),rgb(0xff8574),rgb(0xcda0ff),gold,rgb(0xe7aaff),mint};
void oddsPanel(int n){
    box({-margin,-padY,1440+2*margin,900+2*padY},rgb(0x080419,193),0,0);
    R r=center(720,470,810,570);
    box(r,rgb(0x241e35),gold,23,4);
    text("Path odds   /   "+str(n)+"D6",720,233,36,gold);
    text("Chance of seeing each route at least once",720,273,21,cream);
    auto odds=pathOdds(n);
    VS rule={"1, 2, 3 or 4","5","6","Two matching even dice","Any three odd dice with a pair","Optional on Path 3   /   Always before boss"};
    for(int j=0;j<6;j++){
        float y=331+56*j;
        box(center(720,y,750,49),rgb(j%2?0x332c46:0x19172a),0,9);
        text(routes[j],470,y,23,routeInk[j],227);
        text(rule[j],786,y,21,cream,380);
        text(j==5?"Fixed":str(odds[j])+"%",1040,y,24,routeInk[j]);
    }
    text("Triples count. Bonus routes leave the original choices available.",720,673,20,gold,750);
    text("Click outside to close",720,716,18,cream);
    if(button(center(1080,227,46,42),"X") || (press && !over(r)))oddsOpen=false;
    press=false;
}
void paths(){
    corridor(1,false,true);
    box({-margin,-padY,1440+2*margin,900+2*padY},rgb(0x080419,154),0,0);
    int count=int(game.paths.size());
    text("Choose your path",720,177,53,cream,780,true);
    R summary=center(164,145,249,191);
    auto chances=pathOdds(count);
    box(summary,rgb(0x201b31,236),over(summary)?gold:rgb(0x81718f),14,3);
    text("Path odds   /   "+str(count)+"D6",149,77,21,cream);
    text("+",261,75,26,gold);
    for(int k=0;k<5;k++){
        text(routes[k],130,108+26*k,18,routeInk[k],160);
        text(str(chances[k])+"%",243,108+26*k,18,cream);
    }
    if(!oddsOpen && click(summary))oddsOpen=true;
    float t=clamp(rollAge()/pathTumble,0.f,1.f);
    int frame=int(t*144);
    float spacing=min(356.f+margin*.4f,1350.f/count);
    VI order(count);iota(order.begin(),order.end(),0);
    stable_sort(order.begin(),order.end(),[&](int a,int b){return motion[a].centers[frame].z<motion[b].centers[frame].z;});
    auto choice=[&](int id,int kind,float x,float y,float w,bool hot){
        box(center(x,y,w,74),hot?rgb(0x463550):rgb(0x211b33),hot?cream:routeInk[kind],16,3);
        float left=x-w/2+41;
        if(kind==3)bogrin(left,y,53);
        else if(kind==2)text("?",left,y,41,routeInk[kind]);
        else if(kind==4){
            for(int s:{-1,1}){line(left,y-22,left+s*16,y,routeInk[kind],4);line(left+s*16,y,left,y+22,routeInk[kind],4);}
            line(left,y-9,left,y+9,cream,5);
        }else if(kind==5){
            float spin=clamp((rollAge()-pathTumble)*2,0.f,1.f);
            die(left,y,48,1,QuaternionFromEuler(6.283f*(1-spin),0,-.13f),false,DieHue::Green);
            if(spin>=1)image("fire",center(left,y-2,31,37));
        }
        else icon(kind==0?11:10,left,y,49);
        text(routes[kind],x+26,y,24,cream,w-82);
        for(int j=0;j<4;j++)if(game.votes[j]==id){
            if(lobby->couch)text("P"+str(4-j),x+38*(j-1.5f),y+46,19,gold,37,true);
            else portrait(game.u[j].kit.animal,x+38*(j-1.5f),y+46,38);
        }
    };
    auto select=[&](R r,int id){
        if(!oddsOpen)padUI::focus(r);
        bool hot=!oddsOpen && t>=1 && over(r);
        if(hot && click(r))send({(lobby->couch?lobby->seat()==3:lobby->owner())?PickPath:Vote,id,lobby->seat()});
        return hot;
    };
    PathBonuses bonus(game.paths);
    for(int i:order){
        int face=game.paths[i],kind=face<=4?0:face-4;
        float x=720+(i-(count-1)*.5f)*spacing;
        auto &roll=motion[i];
        float s=clamp((t-.78f)/.22f,0.f,1.f);s*=s*(3-2*s);
        float unit=min(125.f,630.f/max(1.7f,.96f*count));
        float px=720+roll.centers[frame].x*unit,py=412+roll.centers[frame].y*unit;
        px+=(x-px)*s;py+=(389-py)*s;
        float size=unit*(1-s)+min(166.f,spacing*.55f)*s,lift=roll.lift[frame]*(1-s);
        bool hot=select(center(x,436,spacing*.93f,348),i);
        dl->AddEllipseFilled({px,py+size*.69f},{size*.65f,17},rgb(0,110));
        if(t==1 && ((bonus.forge && face%2) || (bonus.merchant && face%2==0 && std::count(game.paths.begin(),game.paths.end(),face)>1))){
            for(int j=1;j<=9;j++)circle(x,389,size*(.63f+.026f*j+.024f*sinf(now*5)),rgb(face%2?0xb066ff:0xffbd34,13));
        }
        if(t==1 && bonus.forge && face%2){
            float a=19+3*sinf(now*4+i);
            for(int sign:{-1,1}){
                line(x,247-a,x+sign*13,247,routeInk[4],4);
                line(x+sign*13,247,x,247+a,routeInk[4],4);
            }
            circle(x,247,5,cream);
        }
        die(px,py-54*lift-(hot?13:0),size*(hot?1.06f:1),face,roll.frames[frame],false,
            t<1?DieHue::Ivory:kind==0?DieHue::Blue:kind==1?DieHue::Red:DieHue::Pink);
        if(t==1)choice(i,kind,x,569,spacing*.9f,hot);
    }
    VI extras;
    for(int id:{merchantRoute,forgeRoute,campRoute})if(game.pathChoice(id))extras.push_back(id);
    if(t==1 && !extras.empty()){
        text("Bonus routes",720,681,25,gold);
        int j=0;
        for(int id:extras){
            float x=720+(j++-(extras.size()-1)*.5f)*352;
            bool hot=select(center(x,757,330,76),id);
            choice(id,id==merchantRoute?3:id==forgeRoute?4:5,x,757,330,hot);
        }
    }
    if(oddsOpen)oddsPanel(count);
}
void runeforge(){
    backdrop();
    int seat=lobby->seat();
    bool done=game.forged[seat];
    text("Runeforge",720,134,52,gold,670,true);
    text(done?"Your choice is sealed":"Upgrade one innate technique for the rest of this run",720,183,23,cream);
    if(forgeHero<0 || !lobby->mine(forgeHero)){
        forgeHero=-1;forgeKey=-1;
        for(int i:game.party)if(lobby->mine(i)){forgeHero=i;break;}
    }
    for(int j=0;j<4;j++){
        int id=game.party[j];float x=300+j*280;
        if(button(center(x,250,260,65),game.u[id].name(),id==forgeHero,lobby->mine(id)&&!done,20)){
            forgeHero=id;forgeKey=-1;
        }
    }
    if(forgeHero>=0){
        auto keys=game.innates(forgeHero);
        int j=0;
        for(int key:keys){
            bool used=game.runes[forgeHero].count(key);
            if(button(center(310,349+j++*66,334,52),txt(technique(key))+(used?"   +":""),forgeKey==key,!used&&!done,21))forgeKey=key;
        }
        if(forgeKey>=0){
            auto &base=technique(forgeKey);
            auto upgrade=runeVersion(base);
            for(int i=0;i<2;i++){
                J &t=i?upgrade:base;float x=708+395*i;
                box(center(x,509,370,372),rgb(0x231c32),i?gold:rgb(0x857797),20,4);
                text(i?"UPGRADED":"CURRENT",x,362,21,i?gold:cream);
                text(txt(t),x,416,30,cream,340);
                techniqueText(t,x,467,341,false,{},21);
                need(t,x,555,46);
                text(VS{"Unlimited","Once per round","Twice per round"}[t.value("Uses",1)],x,613,22,gold);
                text("Front rank bonus   +"+str(t.value("Front",0)),x,654,18,cream);
            }
        }else text(done?"Waiting for the party":"Choose a technique to compare",898,504,29,gold);
    }
    if(lobby->multiplayer()){
        int n=0;
        for(int j=3;j>=0;--j)if(lobby->occupied(j)){
            text("P"+str(n+1)+(game.forged[j]?"   Ready":"   Choosing"),460+n*174,731,18,game.forged[j]?mint:gold);
            n++;
        }
    }
    if(!done){
        if(button(center(310,799,238,58),"Pass"))send({Engrave,-1,seat});
        if(button(center(953,799,346,60),"Apply upgrade",true,forgeKey>=0))send({Engrave,forgeKey,seat,forgeHero});
    }else if(button(center(720,799,354,60),lobby->forgeReady()?"Continue":"Waiting for party",true,lobby->owner()&&lobby->forgeReady()))send({Next});
}
