#pragma once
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
