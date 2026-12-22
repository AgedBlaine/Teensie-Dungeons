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
    if(game.itemSide(id)) itemAim=id;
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
    image("hall", {-641, 0, 2722, 900});
    box({0, 0, 1440, 900}, rgb(0x0a071c, 203), 0, 0);
}
void popup(string title, float w = 660, float h = 430, bool dim = true) {
    if (dim) box({0, 0, 1440, 900}, rgb(0x070516, 183), 0, 0);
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
void menu() {
    image("menu", {0, 0, 1440, 900});
    for (auto [id, x, y, w] : array<array<int, 4>, 4>{
             {{1, 1216, 686, 296}, {7, 790, 707, 256}, {0, 1008, 783, 318}, {3, 1250, 813, 219}}}) {
        dl->AddEllipseFilled({float(x), y - 5.f}, {w * .45f, 24}, rgb(0x10091e, 170));
        portrait(id, x, y - w * .5f - 3 * sinf(now * 3 + id), w, .02f * sinf(now + id), 1, 0xffffffff,
                 id == 1 || id == 3);
    }
    if (view == Home) {
        int i = 0;
        for (auto s : {"Solo Play", "Host Game", "Join Game", "Settings", "Quit"}) {
            R b = {167, 389 + i * 86.f, 367, 67};
            if (button(b, s, !i, true, 32)) {
                if (!i)
                    lobby->solo();
                if (i == 1)
                    lobby->open(true);
                if (i == 2)
                    view = Join;
                if (i == 3)
                    view = Settings;
                if (i == 4)
                    exitGame = true;
            }
            if (studio)
                field(b, dataSet["Labels"].value(s, string(s)),
                      [s](string val) { dataSet["Labels"][s] = val; });
            i++;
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
        popup("Join a Steam party");
        text("Accept a friend’s invite or paste their Steam lobby ID.", 720, 372, 22);
        text("Use the same release as the host. Co-op uses its shared rules.", 720, 412, 18, peach);
        if (button(center(720, 501, 295, 54), "Paste lobby ID & join", true)) {
            auto clip = GetClipboardText();
            try {
                lobby->open(false, stoull(clip ? clip : ""));
            } catch (...) {
                toast("Copy the numeric lobby ID first");
            }
        }
        if (button(center(720, 579, 175, 47), "Back"))
            view = Home;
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
    if(!result.empty()){
        for(size_t p;(p=result.find("{die}"))!=string::npos;) result.replace(p,5,"?");
        return result;
    }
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
void techniqueText(J &t,float x,float y,float width,bool parchment,VI values={},float size=18,int extra=0,bool enemy=false){
    // Keep splash attached to the main hit. Each other destination gets a column.
    if(t.value("Caption","").empty() && t["Effects"].size()>1){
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
        if(groups.size()>1){
            float cell=width/groups.size();
            for(int i=0;i<int(groups.size());++i)
                techniqueText(groups[i],x-width/2+cell*(i+.5f),y,cell-5,parchment,values,size,i?0:extra,enemy);
            return;
        }
    }
    if(over(center(x,y+size*.5f,width,2*size+3)) && !guide && !studio && drag<0 && !(parchment && bagOpen)){
        VS keys;
        auto add=[&](string k){if(!has(keys,k) && glossary.count(k)) keys.push_back(k);};
        for(auto &e:t["Effects"]){
            string k=txt(e,"Kind");
            if(k=="Damage" && txt(e,"Target")=="Others") k="Splash";
            if(k=="Summon" && petDef(e.value("Creature",0)).value("Form",false)) k="Become";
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
string desc(J &g) {
    auto s = txt(g, "desc");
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
void choiceTools(bool innate) {
    auto &c = cls(game.u[editing].kit.animal);
    string key = innate ? "Innates" : "Gear";
    VI ids = c[key];
    auto labels = names(innate ? "Skills" : "Gear");
    for (bool add : {true, false}) {
        VI pool;
        VS options;
        for (int i = innate ? 0 : 2; i < labels.size(); i++)
            if (add != has(ids, i)) {
                pool.push_back(i);
                options.push_back(labels[i]);
            }
        R r = center((innate ? 362 : 753) + (add ? 0 : 177), 820, 168, 47);
        bool enabled = !pool.empty() && (add || ids.size() > 2);
        button(r, string(add ? "+ Add " : "− Remove ") + (innate ? "innate" : "gear"), false, enabled, 18);
        if (enabled)
            option(r, options, [=, &c](int j) mutable {
                if (add) {
                    ids.push_back(pool[j]);
                    (innate ? innatePage : gearPage) = (ids.size() - 1) / (innate ? 4 : 8);
                } else
                    erase(ids, pool[j]);
                c[key] = ids;
            });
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
void choose() {
    backdrop();
    if (button({34, 24, 152, 52}, "‹  Menu"))
        home();
    if (lobby->id) {
        if (button({1050, 24, 166, 52}, "Copy ID"))
            copyRoom();
        if (button({1230, 24, 175, 52}, "Invite"))
            invite();
    }
    bool build = view == Build;
    text(build ? "Build your hero" : "Choose your heroes", 720, studio ? 62 : 51, studio ? 34 : 43, gold, 650,
         true);
    for (int i = 0; i < 4; i++) {
        auto &k = game.u[i].kit;
        float x = 43 + i * 341;
        R r = {x, 90, 329, 112};
        box(r, editing == i ? rgb(0x503c37) : rgb(0x27273d), editing == i ? gold : rgb(0x63566b), 15, 3);
        portrait(k.animal, x + 46, 146, 76);
        text(txt(cls(k.animal)), x + 199, 113, 23, cream, 233);
        string role = i == 0 ? "Rear" : i == 3 ? "Front" : "Rank " + str(4 - i);
        if (lobby->id)
            role += string("  •  ") + (lobby->seat() == i ? "You"
                                       : lobby->mine(i)   ? "Open"
                                       : lobby->ready[i]  ? "Ready"
                                                          : "Choosing");
        auto next = editing == i ? previewKit(k) : k;
        vector<pair<string,int>> bonuses;
        if (next.items != k.items) {
            for (auto [key,label] : map<string,string>{{"BattleArmor","Armor"},{"Armor","Armor/turn"},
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
        if (lobby->mine(i) && (click(r) || mark(center(x + 46, 146, 76, 76)))) {
            editing = i;
            innatePage = gearPage = 0;
        }
        prop(center(x + 199, 113, 223, 26), cls(k.animal), "Name");
        prop(center(a + 43, 174, 49, 28), cls(k.animal), "Health");
        prop(center(a + 68 + n * pitch / 2, 173, n * pitch, 28), cls(k.animal), "Dice");
    }
    auto &kit = game.u[editing].kit;
    static float selectedAt=-1;
    if (!build) {
        int total = dataSet["Classes"].size();
        pager(rosterPage, total, 20, 720, 77, 300);
        for (int i = 0; i < 20 && rosterPage * 20 + i < total; i++) {
            int id = rosterPage * 20 + i;
            R r = {43.f + i % 5 * 169, 215.f + i / 5 * 164, 158, 153};
            box(r,
                id == kit.animal ? rgb(0x775131)
                : over(r)        ? rgb(0x403951)
                                 : rgb(0x282539),
                id == kit.animal ? gold : rgb(0x64516a), 16, 3);
            portrait(id, r.cx(), r.cy() - 12, over(r) ? 128 : 116);
            text(txt(cls(id)), r.cx(), r.cy() + 56, 18, id == kit.animal ? gold : cream, 146);
            prop(center(r.cx(), r.cy() + 56, 148, 21), cls(id), "Name");
            if (click(r) || mark(center(r.cx(), r.cy() - 15, 140, 110))) {
                kit.choose(id);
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
        if (button({916, 793, 477, 62}, "Choose skills & gear  »", true, true, 27))
            view = Build;
        return;
    }
    auto &c=cls(kit.animal);
    for (bool innate : {true, false}) {
        string key = innate ? "Innates" : "Gear";
        VI ids = c[key];
        VI &picks = innate ? kit.skills : kit.items;
        int per = innate ? 4 : 8;
        int &page = innate ? innatePage : gearPage;
        float x = innate ? 375 : 1065;
        pager(page, ids.size(), per, x, 235, 261);
        text(string(innate ? "Innate skills" : "Starting gear") + "    •    " +
                 str(2 - count(picks.begin(), picks.end(), -1)) + " / 2",
             x, 235, 29, gold);
        if (studio)
            choiceTools(innate);
        for (int j = 0; j < per && page * per + j < ids.size(); j++) {
            int slot = page * per + j, id = ids[slot];
            bool selected = has(picks, id), compact = ids.size() > 6;
            R r = innate ? R{42.f + j % 2 * 336, 271.f + j / 2 * 236, 324, 223}
                         : gearBounds(j,compact);
            float cx = r.cx(), cy = r.cy();
            box(r,
                selected  ? rgb(0x3c3943)
                : over(r) ? rgb(0x403951)
                          : rgb(0x28253b),
                selected ? gold : rgb(0x62516a), 15, selected ? 3 : 2);
            if (click(r)) {
                togglePick(picks,id);
                if (!innate) clickedGear=id;
            }
            if (selected) {
                float mx = innate ? r.x + r.w - 20 : r.x + 19;
                circle(mx, r.y + 19, 12, gold);
                line(mx - 6, r.y + 19, mx - 2, r.y + 23, brown, 3);
                line(mx - 2, r.y + 23, mx + 6, r.y + 14, brown, 3);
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
                for (int n = 0; n < 2; n++) {
                    auto &t = d[n ? "Second" : "First"];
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
                    if (!bonuses(g).empty())
                        text(bonuses(g), cx + 18, y + (compact?32:36), compact?12:14, mint, 220);
                }
            }
        }
    }
    if (button({42, 790, 225, 62}, "‹  Classes"))
        view = Choose;
    bool ready = true;
    for (int i = 0; i < 4; i++)
        ready &= game.u[i].kit.ok() && (lobby->mine(i) || lobby->ready[i]);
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
    for (int j = 0; j < n * n; j++)
        box({x + j % n * cell, y + j / n * cell, cell - 1, cell - 1}, rgb(0x181322), rgb(0x48394e), 9);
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
    bool rotate = IsKeyPressed(KEY_R) && !studio && !blockMark;
    auto draw = [&](Piece p, bool ghost) {
        R r = p.worn() ? shop ? center(906, 318, 69, 69) : center(425, 239, 65, 65)
                       : R{x + p.x * cell + 2, y + p.y * cell + 2, p.w() * cell - 4, p.h() * cell - 4};
        if (!ghost && (click(r,false) || mark(r))) {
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
        text("Right-click to cancel",915,511,17,peach);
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
                rotate |= button({798, 531, 234, 51}, "Rotate   (R)",false,true,22,false);
            if (g.value("Bank", false) &&
                button({798, 592, 234, 51}, "Break   +" + str(stored) + " gold", true))
                send({BreakBank, p.id, packSeat});
            if (!g["Use"].empty() && button({798, 592, 234, 51}, "Use item", true,
                                            game.phase == Battle && game.actor == packSeat)) {
                resetInput();
                startItem(p.id);
            }
        }
        text("Drag to rearrange. Press R to rotate.", 720, 690, 21);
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
        if (release || moving < 0) {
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
    if (hot && (click(r) || mark(r))) {
        bagOpen = true;
        packStarted = now;
        packSeat = seat;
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
    box({0,0,1440,900}, rgb(0x070516, int(183*ease)), 0, 0);
    if (t >= 1) {
        if(press && !over(center(720,450,760,555)) && mode==None) {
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
void paths() {
    corridor(1, false, true);
    box({0,0,1440,900},rgb(0x080419,143),0,0);
    text("FLOOR " + str(game.floor) + "     •     LEG " + str(game.leg + 1) + " OF 4", 720, 129, 23, gold);
    text("Choose your path", 720, 192, 57, cream, 800, true);
    text(lobby->owner() ? "Pick a die to lead the party onward" : "Recommend a route • The host chooses", 720,
         250, 23);
    int count = game.paths.size();
    float spacing = min(370.f, 1360.f / count), radius = min(126.f, spacing * .365f);
    float t = clamp(rollAge()/pathTumble, 0.f, 1.f);
    int frame = int(t*144);
    VI order(count);
    iota(order.begin(),order.end(),0);
    stable_sort(order.begin(),order.end(),[&](int a,int b) {
        return motion[a].centers[frame].z < motion[b].centers[frame].z;
    });
    for (int i : order) {
        int n = game.paths[i], kind = n <= 10 ? 0 : n <= 13 ? 1 : n <= 16 ? 2 : n <= 18 ? 3 : 4;
        Ink tint =
            array<Ink, 5>{rgb(0x379bc9), rgb(0xe95246), rgb(0x9865d8), rgb(0xe98b34), rgb(0x48b68c)}[kind];
        float x = 720 + (i - (count - 1) * .5f) * spacing;
        auto &roll = motion.at(i);
        float settle = clamp((t-.78f)/.22f,0.f,1.f);
        settle *= settle*(3-2*settle);
        float unit = min(144.f, 670.f/max(1.7f,.96f*count));
        float px = 720+roll.centers[frame].x*unit, py = 448+roll.centers[frame].y*unit;
        px += (x-px)*settle;
        py += (440-py)*settle;
        float size = .66f*unit*(1-settle)+radius*settle;
        float lift = roll.lift[frame]*(1-settle);
        R r = center(x, 494, spacing * .92f, 392);
        bool hot = over(r) && rollAge() > pathTumble;
        if (hot) {
            box(r, rgb(0xfff8d6, 30), gold, 28, 3);
            if (click(r))
                send({lobby->owner() ? PickPath : Vote, i, lobby->seat()});
        }
        dl->AddEllipseFilled({px,py+size*.96f}, {size*.92f, 21}, rgb(0, int(118-70*lift)));
        d20(px, py - 62*lift - (hot ? 15 : 0),
            size*(1+.12f*lift+(hot ? .07f : 0)), roll.frames[frame],
            t == 1 ? tint : rgb(0x9877ef));
        if (t < 1)
            continue;
        box(center(x, 631, spacing * .87f, 87), rgb(0x211b33), hot ? gold : tint, 17, 3);
        if (count <= 4) {
            float ix = x - spacing * .32f;
            if (kind == 3)
                bogrin(ix, 631, 57);
            else if (kind == 2)
                text("?", ix, 631, 48, gold);
            else
                icon(kind == 0 ? 11 : kind == 1 ? 10 : 2, ix, 631, 56);
        }
        float cx = x + (count <= 4 ? 29 : 0);
        text(VS{"Minor encounter", "Major encounter", "Mystery", "Bogrin merchant", "Campsite"}[kind], cx,
             617, 25, cream, spacing * .66f);
        text(VS{"1–3 goblins", "Elite patrol", "Unknown event", "Buy & sell gear",
                "Heal " + str(dungeon()["CampHeal"]) + "% HP • Unlock dice"}[kind],
             cx, 648, 17, peach, spacing * .64f);
        for (int j = 0; j < 4; j++)
            if (game.votes[j] == i)
                portrait(game.u[j].kit.animal, x + 45 * (j - 1), 706, 47);
    }
    text(str(count) + " path dice    •    The Goblin King awaits after four legs", 720, 764, 20, cream);
    if (button({35, 35, 139, 45}, "Menu"))
        guide = true;

}
