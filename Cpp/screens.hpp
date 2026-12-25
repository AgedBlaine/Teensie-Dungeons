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
        if(operation(e)=="Summon" && petDef(e.value("Creature",0)).value("Form",false))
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
        if(item.value("Kind","")!=*it)clearEffectOptions(item);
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
        t["Friendly"] = effectRule(k).value("Friendly",false);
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
        if(dest=="Enemies" || dest=="Others" || hasOperation(t,"Switch Ranks")) ownSide=false;
    }
    bool ally=ownSide;
    if(parchment) return ally?rgb(0x16643d):rgb(0xa32029);
    return ally?mint:rgb(0xff8585);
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
        auto add=[&](string k){if(!has(keys,k) && dataSet.at("Glossary").count(k)) keys.push_back(k);};
        for(auto &e:t["Effects"]){
            string k=txt(e,"Kind");
            if(definition(e).contains("Splash") && txt(e,"Target")=="Others") k="Splash";
            if(operation(e)=="Summon"){
                auto &pet=petDef(e.value("Creature",0));
                if(pet.value("Form",false)) k="Become";
                if(pet.value("Decoy",false)) k="Decoy";
            }
            add(k);
            if(operation(e)=="Combo") add(e.value("BonusKind","Damage"));
        }
        if(t.value("LockMask",0)) add("Lock");
        keywordTip(keys);
    }
    Ink color=techniqueInk(t,parchment);
    formula(info(t,extra),x,y,width,color,values,size);
    Ink subdued=(color&0x00ffffffu)|(((color>>24)*4/5)<<24);
    text(targetLine(t,enemy),x,y+size+1,size-1,subdued,width);
}
#include "hero_selection.hpp"
#include "backpack.hpp"
#include "paths.hpp"
