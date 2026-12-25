#pragma once
namespace lab {
bool opened=false;
int depth=1,kind=0,seed=31,count=2;
array<int,4> opponents{4,5,6,7};
PartyLineup party=originalParty;
array<int,4> extras{-1,-1,-1,-1};
string message;
bool allowed(){
    return !lobby->multiplayer() && !lobby->pending && !lobby->creating && !lobby->offlineCatalog &&
        (view==Home || view==Play || view==Choose) && mode==None && !studio;
}
void start(){
    Game next;
    next.tracePassives=true;
    for(int i=0;i<4;i++)next.u[i].kit.choose(party[i]);
    next.floor=depth;
    next.begin(seed);
    for(int i=0;i<4;i++)if(extras[i]>=0){
        auto &h=next.u[i];
        auto p=h.fit(extras[i]);
        require(p.has_value(),"No room for extra item on "+h.name());
        h.bag.push_back(*p);h.refresh();h.hp=h.maximum;
    }
    if(kind!=4){
        next.leg=kind==2?bossLeg(depth):0;
        next.battle(kind==1,kind==3?VI(opponents.begin(),opponents.begin()+count):VI{});
    }
    resetInput();cancel();queued.reset();studio=false;inspectOpen=false;boardFlip=0;previewUnit=-1;
    game=move(next);view=Play;journey::step=journey::Idle;lastPhase=Draft;lastTurn=lastRoll=-1;
    rollingTray::tracks.clear();combatFx::events.clear();opened=false;
}
void reload(bool catalog){
    // Stage GPU resources between frames. Keep the last working set on failure.
    auto oldTextures=textures;
    auto oldStamps=sheets::stamps;
    auto oldHeroCount=heroSpriteCount;
    auto oldStatuses=statusCatalog;auto oldNames=conditions;
    auto oldOptions=passiveOptions;
    auto oldEffects=effects,oldRules=rules;auto oldMasks=dieMasks;
    auto oldWeather=weatherTypes;auto oldGroups=effectGroupsMenu;
    auto oldRegistry=art::current;
    auto oldLayouts=sheets::layouts;
    auto oldEnemies=sheets::enemies;
    auto oldDefaults=defaults,oldData=dataSet,oldRelease=releaseCatalog,oldSaved=saved;
    bool oldPreview=previewCatalog;
    try{
        if(catalog){
            sheets::enemies.clear();sheets::layouts=sheets::builtins;
            defaults=J{};previewCatalog=true;loadData();checkCatalog();
        }
        if(catalog){textures.clear();sheets::stamps.clear();}
        for(auto &file:fs::directory_iterator("data/Art")){
            if(file.path().extension()!=".png")continue;
            if(catalog || !sheets::stamps.count(file.path()) || sheets::stamps.at(file.path())!=file.last_write_time())
                sheets::load(file.path());
        }
        if(!catalog)for(auto &[key,t]:oldTextures)if(key!="font")require(textures.count(key),"Missing texture "+key);
        for(auto &[key,t]:textures)SetTextureFilter(t,TEXTURE_FILTER_TRILINEAR);
    }catch(...){
        for(auto &[key,t]:textures)if(!oldTextures.count(key) || oldTextures.at(key).id!=t.id)UnloadTexture(t);
        statusCatalog=move(oldStatuses);conditions=move(oldNames);
        passiveOptions=move(oldOptions);
        effects=move(oldEffects);rules=move(oldRules);dieMasks=move(oldMasks);
        weatherTypes=move(oldWeather);effectGroupsMenu=move(oldGroups);
        art::current=move(oldRegistry);heroSpriteCount=oldHeroCount;
        sheets::stamps=move(oldStamps);textures=move(oldTextures);sheets::layouts=move(oldLayouts);sheets::enemies=move(oldEnemies);
        defaults=move(oldDefaults);dataSet=move(oldData);releaseCatalog=move(oldRelease);saved=move(oldSaved);
        previewCatalog=oldPreview;throw;
    }
    textures["font"]=oldTextures.at("font");
    for(auto &[key,t]:oldTextures)if(!textures.count(key) || textures.at(key).id!=t.id)UnloadTexture(t);
    if(catalog){
        resetInput();cancel();game=Game{};view=Home;lastPhase=Draft;studio=false;
        party=startingParty();extras.fill(-1);opponents.fill(0);depth=1;
    }
}
bool panel(){
    if(!allowed()){opened=false;return false;}
    if(!testing && IsKeyPressed(KEY_F2)){
        opened=!opened;message.clear();
        if(opened){
            depth=view==Play?game.floor:1;
            party=startingParty();
            if(view!=Home)for(int i=0;i<4;i++)party[i]=game.u[i].kit.animal;
        }
    }
    if(!opened)return false;
    bool art=false,catalog=false;
    ui::SetNextWindowPos({720,450},ImGuiCond_Always,{.5f,.5f});
    ui::SetNextWindowSize({880,735});
    ui::Begin("Combat sandbox    /    F2",&opened,ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoCollapse);
    ui::TextUnformatted("Solo testing    /    Starting a new test replaces the current run.");
    if(game.tracePassives){
        if((game.phase==Battle || game.phase==Enemy) && ui::CollapsingHeader("Test status effects")){
            static int unit=0,status=0,amount=1;
            VI ids=game.living(game.party);auto foes=game.living(game.foes);
            ids.insert(ids.end(),foes.begin(),foes.end());
            VS names;for(int i:ids)names.push_back(game.u[i].name()+"  "+str(i+1));
            if(!ids.empty()){
                unit=clamp(unit,0,int(ids.size())-1);status=clamp(status,0,int(conditions.size())-1);
                ui::SetNextItemWidth(202);comboBox("##unit",names,unit);ui::SameLine();
                ui::SetNextItemWidth(172);comboBox("##status",conditions,status);ui::SameLine();
                ui::SetNextItemWidth(124);ui::InputInt("##stacks",&amount);amount=clamp(amount,1,999);
                auto &h=game.u[ids[unit]];
                ui::SameLine();if(ui::Button("Apply"))h.addStatus(status,amount);
                ui::SameLine();if(ui::Button("Clear"))h.setStatus(status,0);
                ui::SameLine();ui::Text("%d stacks",h.level(status));
                ui::TextWrapped("Roll effects apply on the next eligible roll.");
            }
        }
        ui::SeparatorText("Passive history    /    Newest first");
        if(ui::SmallButton("Clear history"))game.passiveLog.clear();
        ui::BeginChild("##passive-log",{0,116},ImGuiChildFlags_Borders);
        if(game.passiveLog.empty())ui::TextUnformatted("No passive events recorded yet.");
        for(auto it=game.passiveLog.rbegin();it!=game.passiveLog.rend();++it)ui::TextWrapped("%s",it->c_str());
        ui::EndChild();
    }
    ui::SeparatorText("Adventure");
    ui::SetNextItemWidth(310);
    if(ui::BeginCombo("Floor", (str(depth)+"   "+txt(floorDef(depth))).c_str())){
        for(int i=1;i<=floorCount();i++)if(ui::Selectable((str(i)+"   "+txt(floorDef(i))).c_str()))depth=i;
        ui::EndCombo();
    }
    ui::SameLine();ui::SetNextItemWidth(200);ui::InputInt("Seed",&seed);
    comboBox("Encounter",{"Minor","Major","Boss","Custom","Start at paths"},kind);
    if(kind==3){
        ui::SliderInt("Enemy count",&count,1,4);
        for(int i=0;i<count;i++){
            ui::PushID(400+i);ui::SetNextItemWidth(280);comboBox("Enemy",names("Monsters"),opponents[i]);ui::PopID();
            if(i%2==0 && i+1<count)ui::SameLine();
        }
    }
    ui::SeparatorText("Party    /    Extra gear or consumable");
    auto items=names("Gear");items.insert(items.begin(),"No extra item");
    for(int i=3;i>=0;--i){
        ui::PushID(i);ui::SetNextItemWidth(290);
        comboBox(i==3?"Front":i==0?"Rear ":"     ",names("Classes"),party[i]);
        ui::SameLine(395);ui::SetNextItemWidth(340);int item=extras[i]+1;
        if(comboBox("##gear",items,item))extras[i]=(item-1==retiredSword || item==1)?-1:item-1;
        ui::PopID();
    }
    if(ui::Button("Start new test",{220,39}))try{start();}catch(exception &e){message=e.what();}
    ui::SameLine();if(ui::Button("Resume",{150,39}))opened=false;
    if(view==Play && game.phase==Battle && !game.awaitingRoll && !rollingTray::active() && game.target<0){
        ui::SeparatorText("Override unspent dice this turn");
        for(int i=0;i<game.dice.size();i++)if(game.loose(i)){
            ui::PushID(700+i);ui::SetNextItemWidth(108);
            if(ui::SliderInt("##die",&game.dice[i],1,6)){
                game.dice[i]=clamp(game.dice[i],1,6);rollingTray::tracks.clear();
            }
            ui::PopID();if(i%6!=5 && i+1<game.dice.size())ui::SameLine();
        }
        ui::NewLine();
    }
    ui::SeparatorText("Reload synced files    /    F8 captures the current screen");
    art=ui::Button("Refresh art");
    ui::SameLine();catalog=ui::Button("Reload base catalog and return to menu");
    ui::TextWrapped("Catalog preview skips personal saves until restart. Art refresh keeps your run.");
    ui::TextWrapped("%s",message.c_str());
    ui::End();
    endUI();
    if(art || catalog)try{reload(catalog);message="Reloaded successfully.";}catch(exception &e){message=e.what();}
    return true;
}
}
