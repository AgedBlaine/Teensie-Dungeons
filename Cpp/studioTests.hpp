#pragma once
void studioTests(function<void(bool,string)> check,Game &fight,ostream &log){
    using namespace fx;
    for(int id=0;id<heroSpriteCount;++id){
        auto &h=art::current.heroes.at(id);
        for(auto &pose:{h.attack,h.damage}){
            string key=pose.sheet+"/"+str(pose.cell);
            check(textures.count(key) && textures.count(key+"-inactive"),"combat sprite "+key);
        }
    }
    beginUI();
    backdrop();
    for(int i=0;i<5;++i){
        float x=180+270*i;
        box(center(x,450,251,640),rgb(0x282539),gold,16,3);
        text(txt(cls(25+i)),x,175,26,gold,236);
        portrait(25+i,x,302,179);
        portrait(25+i,x-61,434,50);
        portrait(25+i,x,434,50,0,1,0xffffffff,true);
        portrait(25+i,x+61,434,50,0,1,rgb(0x909090));
        icon(120+i,x,532,83);
        text(txt(skill(41+i)),x,598,22,cream,230);
        icon(125+i,x,668,83);
        text(txt(gear(53+i),"name"),x,732,22,mint,230);
    }
    endUI();saveTestFrame("tide-party.png");
    {
        beginUI();
        box(viewportBounds(),rgb(0x211d31),0,0);
        int j=0;
        for(auto &m:dataSet["Monsters"])for(auto &t:m["Techniques"]){
            float x=120+(j%6)*240,y=43+(j/6)*73;
            box(center(x,y,230,65),rgb(0x39334c),0,10);
            enemyIcons::draw(enemyIcons::select(t),x-85,y);
            text(txt(t),x+23,y,20,cream,161);
            ++j;
        }
        endUI();saveTestFrame("enemy-icons.png");
    }
    auto shot = [](const char *name) {
        frame();
        saveTestFrame(name);
    };
    {
        set<int> art;
        beginUI();
        box({0,0,1440,900},rgb(0x161324),0,0);
        for(int i=0;i<84;++i){
            bool innate=i<36;
            auto &row=innate?skill(i):gear(i-36);
            int id=row[innate?"Art":"art"];
            require(id>=0 && id<=108 && art.insert(id).second,"duplicate or missing icon");
            float x=60+120*(i%12),y=64+128*(i/12);
            box(center(x,y,115,122),innate?rgb(0x29273e):rgb(0x392a36),0,10);
            icon(id,x,y-13,83);
            text(txt(row,innate?"Name":"name"),x,y+41,16,cream,112);
        }
        endUI();
        saveTestFrame("catalog-icons.png");
        check(art.size()==84 && formIcon(skill(19)["Second"])==59 &&
              formIcon(skill(33)["First"])==69 && formIcon(skill(33)["Second"])==60,
              "distinct innate, gear and transformation icons");
    }
    until = 0;
    view = Home;
    #include "controller_tests.inl"
    shot("title.png");
    beginUI();
    {
        using namespace pointers::nativeCursor;
        auto arrow=get(false,0),inspect=get(true,0);
        require(arrow && inspect && arrow!=inspect && arrow==get(false,0),"native cursor shapes and reuse");
        auto tagged=get(false,4);
        mouse={1440+margin,900+padY};
        auto corner=get(false,4);
        require(tagged && corner && tagged!=corner && get(true,4),"native cursor player tag at screen edges");
        clear();
        require(get(false,0)!=nullptr,"native cursor cache rebuild");
    }
    endUI();
    beginUI();
    mouse = {306, 416};
    press = true;
    menu();
    endUI();
    require(view == Choose, "solo menu click");
    Kit armored;
    armored.choose(0);
    armored.items = {8, 7};
    for (string key : {"Health", "Dice", "Armor"})
        require(partyCardStat(armored, key) == cls(0).value(key, 0), "gear leaked into hero picker");
    shot("roster.png");
    {
        beginUI();
        box({0,0,1440,900},rgb(0x171426),0,0);
        text("Scrolls & Potions",720,78,48,gold);
        for(int j=0;j<10;++j){
            auto &g=gear(59+j);
            float x=168+276*(j%5),y=298+362*(j/5);
            box(center(x,y,258,332),rgb(0x302940),rgb(0x665674),16);
            icon(g["art"],x,y-60,154);
            text(txt(g,"name"),x,y+53,23,gold,238);
            gearText(desc(g),x,y+109,19,cream,224);
        }
        endUI();saveTestFrame("scrolls-potions.png");
    }
    {
        auto prior=game;
        auto original=dataSet, priorSaved=saved;
        saved=dataSet;
        studio=true;
        auto input=[](float x,float y,bool down,bool up){
            beginUI();mouse={x,y};press=down;release=up;choose();studioUI();endUI();
        };
        auto order=rosterOrder();
        auto kit=game.u[editing].kit;
        input(460,365,true,false);
        input(206,259,false,false);
        saveTestFrame("roster-drag.png");
        require(rosterDrag.moving && rosterOrder()==order,"drag preview leaves catalog untouched");
        input(206,259,false,true);
        VI expected=order;
        rotate(expected.begin()+1,expected.begin()+7,expected.begin()+8);
        auto &current=game.u[editing].kit;
        check(rosterOrder()==expected && saved.at("RosterOrder")==expected && dataSet.at("Classes")==original.at("Classes") &&
              kit.animal==current.animal && kit.skills==current.skills && kit.items==current.items,
              "Studio inserts hero across rows without changing class IDs or party");
        input(291,260,true,false);
        input(545,365,false,true);
        check(rosterOrder()==order,"forward insertion accounts for removed hero");
        input(122,260,true,false);
        input(1170,450,false,true);
        require(rosterOrder()==order && rosterDrag.from<0,"outside drop cancels hero move");
        input(122,260,true,false);
        input(873,802,false,true);
        require(rosterOrder().back()==order.front(),"drop after final hero");
        studio=false;
        input(122,260,true,false);
        require(current.animal==order[1],"normal selection follows Studio order");
        studio=true;
        input(291,260,true,false);
        input(291,260,false,true);
        require(current.animal==order[2],"Studio portrait click still selects");
        saveTestFrame("starting-party.png");
        auto lineup=[](const Game &g){
            PartyLineup ids{};
            for(int i=0;i<4;++i)ids[i]=g.u[i].kit.animal;
            return ids;
        };
        auto selected=lineup(game);
        auto sortedRoster=rosterOrder();
        input(1040,820,true,false);
        require(saved.at("StartingParty")==selected && startingParty()==selected,"Studio saves all four ranks");
        dataSet.erase("RosterOrder");
        Game freshParty;
        check(lineup(freshParty)==selected && freshParty.u[editing].kit.skills==current.skills &&
              freshParty.u[editing].kit.items==current.items,"new party uses saved class IDs independent of grid order");
        dataSet=saved;
        input(1300,820,true,false);
        check(!saved.contains("StartingParty") && lineup(game)==originalParty && lineup(Game{})==originalParty &&
              rosterOrder()==sortedRoster,"restore original party without changing roster order");
        dataSet["StartingParty"]=VI{0,1,2,9999};
        require(lineup(Game{})==originalParty,"invalid saved party falls back safely");
        dataSet=saved;
        input(291,303,true,false);
        input(291,303,false,true);
        require(mode==Field,"Studio name click still edits");
        cancel();studio=false;
        dataSet=original;saved=priorSaved;game=prior;until=0;
    }
    {
        auto original=game;
        game=fight;
        for(int i=0;i<4;++i) game.u[i].kit.choose(20+i);
        game.apply(skill(36)["First"]["Effects"],0);
        game.apply(skill(39)["Third"]["Effects"],3);
        game.u[2].addStatus(statusId("Quills"),2);
        beginUI();stage();desk();endUI();saveTestFrame("recruits-battle.png");
        game=original;
    }
    {
        auto prior=game.u[editing].kit;
        for(int j=0;j<5;++j){
            beginUI();mouse={122.f+j*169,700};press=true;choose();if(mode==AddStartingChoice)startingPicker();endUI();
            require(game.u[editing].kit.animal==20+j,"choose a recruit");
            if(j==1)shot("recruits-roster.png");
            view=Build;
            auto file="recruit-"+str(j)+".png";
            shot(file.c_str());view=Choose;
        }
        game.u[editing].kit=prior;
    }
    guide=quitCheck=true;
    beginUI();help();endUI();
    saveTestFrame("confirm.png");
    guide=quitCheck=false;
    beginUI();
    mouse = {1095, 818};
    press = true;
    choose();
    endUI();
    require(view == Build, "build button");
    for (string key : {"Health", "Dice", "Armor"})
        require(partyCardStat(armored, key) == armored.stat(key), "missing build bonus");
    check(true, "base class stats in picker and equipped stats in build");
    shot("kit.png");
    {
        auto hero=game.u[editing].kit;
        game.u[editing].kit.choose(15);
        shot("class-build.png");
        game.u[editing].kit=hero;
    }
    {
        auto &sample = skill(cls(game.u[editing].kit.animal)["Innates"][0]);
        auto saved = sample;
        sample["First"]["Uses"] = 2;
        sample["Second"]["Uses"] = 0;
        shot("use-markers.png");
        sample = saved;
    }
    beginUI();
    mouse = {800, 480};
    auto original = game.u[editing].kit;
    auto preview = previewKit(original);
    choose();
    endUI();
    saveTestFrame("hover.png");
    check(preview.items == VI{7, 8} && preview.stat("Health") == original.stat("Health") + 20 &&
              preview.stat("Dice") == original.stat("Dice") - 1 &&
              game.u[editing].kit.items == original.items,
          "heavy armor hover previews replacement without changing selection");
    mouse = {1150, 320};
    check(previewKit(original).stat("Armor") == 0, "hover selected shield previews removal");
    studio = true;
    shot("studio.png");
    {
        auto beforeGame=game;
        auto beforeData=dataSet, beforeSaved=saved;
        saved=dataSet;
        auto tap=[](float x,float y){
            beginUI();mouse={x,y};press=true;choose();if(mode==AddStartingChoice)startingPicker();endUI();
            require(!press,"Studio choice button missed");
        };
        auto drop=[](float x,float y){
            beginUI();mouse={x,y};release=true;choose();endUI();
            require(choiceDrag.from<0 && mode==None,"Studio drop ends without opening field");
        };
        for(bool innate:{true,false}){
            auto &kit=game.u[editing].kit;
            auto &picks=innate?kit.skills:kit.items;
            auto other=innate?kit.items:kit.skills;
            string key=innate?"Innates":"Gear";
            auto &options=cls(kit.animal)[key];
            VI initial=options;
            float x=innate?214:910,y=innate?547:463;
            tap(x,y);drop(715,236);
            require(options==initial,"drag outside cancels");
            tap(x,y);drop(innate?550:1251,311);
            require(picks==VI{initial[0],initial[2]},"promote third choice");
            tap(innate?347:745,288);
            require(picks==VI{initial[2],initial[1]} && options.size()==initial.size()-1,"remove default");
            tap(innate?549:1239,235);
            require(mode==AddStartingChoice,"add choice list");
            if(!innate)shot("add-gear.png");
            tap(291,235);
            require(mode==None,"picker closes on selection");
            Kit freshKit;
            freshKit.choose(kit.animal);
            require(options.size()==initial.size() && (innate?freshKit.skills:freshKit.items)==picks &&
                    other==(innate?kit.items:kit.skills),"default order and independent lists");
            if(!innate){
                tap(1239,235);tap(291,235);
                require(options.size()==7 && gearPage==0 && saved==dataSet,"seventh gear visible and saved");
            }
        }
        check(saved==dataSet,"Studio inline card drag, removal, addition and defaults");
        innatePage=gearPage=0;
        game=beforeGame;dataSet=beforeData;saved=beforeSaved;
        chooseOption={};
    }
    beginUI();
    box({0,0,1440,900},rgb(0x211d31));
    for(int id=0;id<27;id++){
        Piece p{id};
        float x=80+160*(id%9),y=131+290*(id/9);
        R tile=center(x,y,69*p.w(),69*p.h());
        box(tile,rgb(0x514559),rgb(0x957463),10);
        inventoryArt(p,tile,0);
        text(txt(gear(id),"name"),x,y+125,17,cream,148);
    }
    endUI();
    saveTestFrame("equipment-scale.png");
    beginUI();
    box({0,0,1440,900},rgb(0x181527),0,0);
    text("Class equipment",720,43,45,gold,690,true);
    for(int j=0;j<20;++j){
        auto &g=gear(j+27);
        float x=161+(j%5)*280,y=177+(j/5)*203;
        box(center(x,y+5,268,190),rgb(0x100c1c),0,18);
        box(center(x,y,268,190),rgb(0x302942),rgb(0x615274),18,2);
        footprint(g,x+121,y-82,11);
        icon(g["art"],x,y-36,102);
        text(txt(g,"name"),x,y+35,23,gold,248);
        text(txt(cls(j)),x,y+64,19,cream,246);
    }
    endUI();
    saveTestFrame("class-equipment.png");
    beginUI();
    box({0,0,1440,900},rgb(0x211d31));
    for(int j=0;j<21;++j){
        Piece p{27+j};
        float x=105+205*(j%7), y=134+294*(j/7);
        R tile=center(x,y,70*p.w(),70*p.h());
        box(tile,rgb(0x514559),rgb(0x957463),10);
        inventoryArt(p,tile,0);
        text(txt(gear(p.id),"name"),x,y+127,19,cream,195);
    }
    endUI();
    saveTestFrame("class-equipment-scale.png");
    {
        auto &t = skill(cls(game.u[editing].kit.animal)["Innates"][0])["First"];
        auto originalTech = t;
        t["Uses"] = 1;
        for (int expected : {2, 0, 1}) {
            beginUI();
            mouse = {329, 347};
            press = true;
            choose();
            endUI();
            beginUI();mouse={329,347};release=true;
            choose();
            studioUI();
            endUI();
            require(mode == None && !press && t.value("Uses", -1) == expected, "Studio use marker click");
        }
        auto slotClick = [&](float x, float y) {
            beginUI();
            mouse = {x, y};
            press = true;
            choose();
            if(choiceDrag.from>=0){
                endUI();beginUI();mouse={x,y};release=true;choose();
            }
            studioUI();
            endUI();
        };
        slotClick(82, 372);
        require(mode == DieMenu && editingObject == &t, "open inline slot menu");
        saveTestFrame("slot-menu.png");
        slotClick(124, 565);
        require(txt(t, "Rule") == "Any&Any", "add second slot");
        slotClick(82, 387);
        slotClick(150, 461);
        require(txt(t, "Rule") == "Any&Even", "second slot parity");
        slotClick(82, 387);
        slotClick(140, 614);
        require(t.value("LockMask", 0) == 2, "lock second slot");
        slotClick(82, 358);
        slotClick(140, 540);
        check(mode == None && txt(t, "Rule") == "Even" && t.value("LockMask", 0) == 1,
              "inline dropdown keeps the remaining die and lock");
        auto &strike=skill(cls(game.u[editing].kit.animal)["Innates"][0])["Second"];
        auto oldStrike=strike;
        slotClick(128,425);
        check(strike.value("Melee",false) && mode==None,"direct Studio melee checkbox");
        strike=oldStrike;
        t = originalTech;
        saved = dataSet;
        check(true, "Studio badge cycles once, twice and unlimited without opening a menu");
    }
    mode = Editor;
    editingObject = &gear(6)["Skill"];
    draftObject = *editingObject;
    draftObject["Sound"] = "Slash";
    frame();
    shot("combat-sound.png");
    cancel();
    mode=Catalog;section="Skills";record=46;editingObject=nullptr;
    frame();shot("bladework.png");
    for(bool down:{false,true,false}){
        beginUI({494,431},down);studioUI();endUI();
    }
    check(draftObject["First"]==skill(46)["Second"] && draftObject["Second"]==skill(46)["First"],
          "Skills Details swap button moves both techniques");
    deskUI::session.restore(draftObject,false);
    require(draftObject==skill(46),"undo technique swap");
    cancel();
    for (auto s : sections) {
        mode = Catalog;
        section = s;
        record = 0;
        editingObject = nullptr;
        frame();
        if(s=="Classes") shot("catalog.png");
        if(s=="Dungeon"){
            shot("studio-floors.png");
            auto original=draftObject;
            for(bool down:{false,true,false}){
                beginUI({409,337},down);studioUI();endUI();
            }
            check(draftObject["Floors"].size()==original["Floors"].size()+1 &&
                  draftObject["Floors"].back()["Roster"]==original["Floors"][0]["Roster"],"Studio adds a floor from the selected template");
            deskUI::session.restore(draftObject,false);
            deskUI::selectedFloor=0;
            check(original==draftObject,"Undo added floor");
        }
        if(s=="Skills"){
            shot("skill-editor.png");
            auto previewInput=[](P pos,bool down){
                beginUI(pos,down);studioUI();endUI();
            };
            // Preview card coordinates in the 1440 x 900 design space.
            previewInput({1232,501},false);previewInput({1232,501},true);
            check(deskUI::session.tab==2,"preview opens second technique");
            previewInput({1232,501},false);previewInput({1112,403},false);previewInput({1112,403},true);
            check(deskUI::session.tab==1 && deskUI::session.previewSlot==0,"preview die opens first technique");
            previewInput({1112,403},false);
            saveTestFrame("preview-rule.png");
            previewInput({900,90},false);previewInput({900,90},true);previewInput({900,90},false);
        }
        for(int tab=1;tab<deskUI::pages(draftObject).size();++tab){
            deskUI::session.tab=tab;
            frame();
            if(s=="Skills" && tab==1)shot("studio-tech.png");
            if(s=="Gear" && tab==1)shot("studio-bonus.png");
            if(s=="Classes" && tab==2)shot("studio-loadout.png");
            if(s=="Monsters" && tab==1)shot("studio-enemy.png");
        }
        check(!deskUI::dirty(),"Studio browsing preserves "+s);
        if(s=="Classes"){
            auto prior=draftObject;
            draftObject["Name"]="Test";
            deskUI::session.track(prior,draftObject,0);
            auto clickPreview=[](P pos){
                for(bool down:{false,false,true,false}){
                    beginUI(pos,down);studioUI();endUI();
                }
            };
            for(bool item:{false,true}){
                clickPreview({1132,item?(prior["Innates"].size()>4?676.f:639.f):529.f});
                check(deskUI::linked() && section==(item?"Gear":"Skills") && record==prior[item?"Gear":"Innates"][0],"class preview opens "+string(item?"gear":"innate"));
                clickPreview({255,82});
                check(!deskUI::linked() && section=="Classes" && draftObject["Name"]=="Test" && deskUI::session.tab==2,"back restores class draft and tab");
            }
            require(!deskUI::requestClose(),"dirty draft protected");
            deskUI::session.restore(draftObject,false);
            require(!deskUI::dirty(),"Studio undo");
            deskUI::session.restore(draftObject,true);
            check(draftObject["Name"]=="Test" && deskUI::matchesEntry(skill(0),txt(skill(0)["First"]).c_str()),"Studio redo and technique search");
            draftObject["Health"]=0;
            deskUI::saveDraft(true);
            check(*editingObject==prior && !deskUI::session.error.empty() && draftObject["Health"]==0,"Studio keeps invalid edits for correction without changing the class");
            draftObject=prior;
            draftObject["Name"]="Test";
            deskUI::saveDraft(true);
            check(cls(0)["Name"]=="Test" && !deskUI::dirty(),"Studio applies validated draft");
            draftObject=prior;
            deskUI::saveDraft(true);
        }
        cancel();
    }
    studio = false;
    beginUI();
    mouse = {1200, 818};
    press = true;
    choose();
    endUI();
    require(view == Play, "enter dungeon button");
}
