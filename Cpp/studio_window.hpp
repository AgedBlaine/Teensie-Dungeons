#pragma once
namespace deskUI {
void entryArt(const J &entry,int id,float x,float y,float size){
    if(section=="Statuses"){
        auto &s=statusCatalog.entries.at(id);
        if(s.display=="Badge")icon(s.icon,x,y,size);
        else sprite("status",s.icon,center(x,y,size,size),0,s.display=="Hidden"?rgb(0xafa5c8,100):0xffffffff);
    }else if(section=="Classes")portrait(id,x,y,size);
    else if(entry.contains("Atlas"))creature(entry.at("Atlas"),x,y,size,0,0xffffffff,1);
    else if(section=="Monsters")icon(4+id,x,y,size,0,true);
    else if(entry.value("Decoy",false))portrait(entry.value("Sprite",23),x,y,size);
    else icon(entry.value("Art",entry.value("art",entry.value("Sprite",6))),x,y,size);
}
void titleAt(float x,float y,const string &s,float size,Ink tint,float limit=600){
    auto p=ui::GetWindowPos();
    float w=title->CalcTextSizeA(size,10000,0,s.c_str()).x;
    if(w>limit)size*=limit/w;
    ui::GetWindowDrawList()->AddText(title,size,{p.x+x,p.y+y-size*.5f},tint,s.c_str());
}
bool nav(const string &s,bool selected,float w,int art=-1){
    auto p=ui::GetCursorScreenPos();
    ui::PushStyleColor(ImGuiCol_Button,selected?rgb(0x285653):rgb(0x302b46));
    ui::PushStyleColor(ImGuiCol_ButtonHovered,selected?rgb(0x326862):rgb(0x48405f));
    bool hit=ui::Button("##tab",{w,40});
    ui::PopStyleColor(2);
    auto old=dl;dl=ui::GetWindowDrawList();
    bool picture=symbols && art>=0;
    if(picture){
        if(art==999)symbol(dl,Type,{p.x+21,p.y+20},gold);
        else icon(art,p.x+21,p.y+20,28);
    }
    text(s,p.x+w*.5f+(picture?14:0),p.y+20,20,selected?accent:cream,w-(picture?44:14));
    if(selected)line(p.x+12,p.y+39,p.x+w-12,p.y+39,accent,2);
    dl=old;
    return hit;
}
void library(bool ctrl){
    static char filter[96]{};
    if(!editingObject)filter[0]=0;
    for(int i=0;i<sections.size();++i){
        const int art[]={1,6,8,10,57,11,20,999};
        ui::SetCursorPos({212.f+145*i,16});ui::PushID(i);
        if(nav(sections[i],section==sections[i],138,art[i]) && section!=sections[i]){
            if(dirty())toast("Save or revert your changes before switching.");
            else {section=sections[i];record=0;editingObject=nullptr;filter[0]=0;}
        }
        ui::PopID();
    }
    ui::SetCursorPos({16,76});
    ui::BeginChild("library",{289,646},ImGuiChildFlags_Borders);
    if(section!="Labels"){
        auto &records=dataSet[section];
        record=clamp(record,0,int(records.size())-1);
        if(symbols){
            auto p=ui::GetCursorScreenPos();
            symbol(ui::GetWindowDrawList(),Search,{p.x+9,p.y+16},soft);
            ui::Dummy({19,33});ui::SameLine();
        }
        if(ctrl && IsKeyPressed(KEY_F))ui::SetKeyboardFocusHere();
        ui::SetNextItemWidth(filter[0]?-40.f:-1.f);
        bool filtering=ui::InputTextWithHint("##find","Search    Ctrl+F",filter,sizeof filter);
        if(filter[0]){
            ui::SameLine();
            if(ui::Button("X",{31,33})){filter[0]=0;filtering=true;}
        }
        ui::Separator();
        ui::BeginChild(section.c_str());
        if(ui::IsWindowAppearing() || filtering)ui::SetScrollY(0);
        int found=0;
        for(int j=0;j<records.size();++j){
            if(section=="Gear" && j==retiredSword)continue;
            bool status=section=="Statuses";
            auto &entry=status?records.at(conditions.at(j)):records.at(j);
            if(filter[0] && !(status?match(conditions[j],filter):matchesEntry(entry,filter)))continue;
            ++found;
            ui::PushID(j);
            auto p=ui::GetCursorScreenPos();
            float width=ui::GetContentRegionAvail().x;
            if(ui::Selectable("##entry",record==j,0,{0,38}) && record!=j){
                if(dirty())toast("Save or revert your changes before switching.");
                else {record=j;editingObject=nullptr;}
            }
            if(ui::IsItemVisible()){
                auto old=dl;dl=ui::GetWindowDrawList();
                entryArt(entry,j,p.x+19,p.y+19,36);
                string name=status?conditions.at(j):txt(entry,section=="Gear"?"name":"Name");
                float sz=19;
                float len=title->CalcTextSizeA(sz,10000,0,name.c_str()).x;
                if(len>width-48)sz*=(width-48)/len;
                dl->AddText(title,sz,{p.x+44,p.y+19-sz*.5f},record==j?accent:cream,name.c_str());
                dl=old;
            }
            ui::PopID();
        }
        if(!found)hint("No matches. Try another name or technique.");
        ui::EndChild();
    }else{
        heading("Game text");
        hint("Click text in the game to edit it. Restore a label here to use the original wording.");
    }
    ui::EndChild();
    if(!editingObject){
        editingObject=section=="Labels"?&dataSet["Labels"]:section=="Statuses"?&dataSet.at(section).at(conditions.at(record)):&dataSet[section][record];
        draftObject=*editingObject;
        session={};
    }
}
void saveDraft(bool catalog){
    auto previous=*editingObject;
    try{
        *editingObject=draftObject;
        persist();
    }catch(exception &e){
        *editingObject=move(previous);
        checkCatalog();
        session.error=e.what();
        session.discard=false;
        return;
    }
    session.error.clear();
    session.discard=false;
    if(!catalog)cancel();
    toast("Studio saved");
}
void window(){
    Theme theme;
    bool catalog=mode==Catalog;
    bool ctrl=IsKeyDown(KEY_LEFT_CONTROL)||IsKeyDown(KEY_RIGHT_CONTROL);
    bool textInput=ui::GetIO().WantTextInput;
    bool browse=catalog && !linked();
    float w=browse?1392.f:1092.f;
    float left=browse?317.f:17.f;
    ui::SetNextWindowPos({720-w*.5f,47});
    ui::SetNextWindowSize({w,806});
    ui::Begin("Studio",nullptr,ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_NoResize|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoScrollbar|ImGuiWindowFlags_NoScrollWithMouse);
    auto origin=ui::GetWindowPos();
    if(linked()){
        ui::SetCursorPos({17,15});
        if(action(Back,"Back to class",186,42)){
            requestClose();
            ui::End();return;
        }
        titleAt(222,36,txt(parentClass.draft)+"    /    "+section,23,gold,800);
    }else{
        titleAt(24,35,catalog?"Game catalog":"Edit card",29,gold);
        if(catalog)library(ctrl);
        else titleAt(199,36,"Teensie Dungeons    /    Workshop",20,soft);
    }
    bool labels=catalog && section=="Labels";
    string name=labels?"Labels":catalog && section=="Statuses"?conditions.at(record):draftObject.value("Name",draftObject.value("name",section));
    bool direct=!catalog && !draftObject.contains("Skill");
    VS tabs=direct?VS{"Technique"}:pages(draftObject);
    session.tab=clamp(session.tab,0,int(tabs.size())-1);
    titleAt(left+5,96,name.empty()?"Untitled":name,29,cream,404);
    ui::SetCursorPos({left+426,78});
    ui::BeginDisabled(session.undo.empty());
    bool undo=action(Undo,"Undo",125);
    ui::EndDisabled();ui::SameLine();
    ui::BeginDisabled(session.redo.empty());
    bool redo=action(Redo,"Redo",125);
    ui::EndDisabled();
    if(undo || (ctrl && !textInput && IsKeyPressed(KEY_Z)))session.restore(draftObject,false);
    if(redo || (ctrl && !textInput && IsKeyPressed(KEY_Y)))session.restore(draftObject,true);
    tabs=direct?VS{"Technique"}:pages(draftObject);
    session.tab=clamp(session.tab,0,int(tabs.size())-1);
    ui::PushID(catalog?section.c_str():"inline");
    ui::PushID(catalog?record:-1);
    if(tabs.size()>1){
        float width=(711-9*(tabs.size()-1))/float(tabs.size());
        for(int i=0;i<tabs.size();++i){
            string label=tabs[i];
            if(i && draftObject.contains("First")){
                auto key=i==1?"First":i==2?"Second":"Third";
                if(draftObject.contains(key))label=str(i)+"  "+txt(draftObject[key]);
            }
            ui::PushID(i);
            ui::SetCursorPos({left+i*(width+9),125});
            if(nav(label,i==session.tab,width))session.tab=i;
            ui::PopID();
        }
    }
    float top=tabs.size()>1?176.f:126.f;
    ui::SetCursorPos({left,top});
    ui::PushID(session.tab);
    ui::BeginChild("fields",{711,722-top},ImGuiChildFlags_Borders);
    if(ui::IsWindowAppearing() || session.jump)ui::SetScrollY(0);
    ui::PushItemWidth(330);
    J before=draftObject;
    if(!direct)objectEditor(draftObject,tabs[session.tab]);
    else{
        bool innate=false;
        for(auto &s:dataSet["Skills"])for(auto k:{"First","Second","Third"})
            if(s.contains(k) && editingObject==&s[k])innate=true;
        techEditor(draftObject,innate);
    }
    session.jump=false;
    ui::PopItemWidth();
    ui::EndChild();
    ui::PopID();ui::PopID();ui::PopID();
    studioPreview(origin.x+left+891,origin.y+77,draftObject,catalog);
    session.track(move(before),draftObject,ui::IsAnyItemActive());
    if(linkedChoice>=0){
        openChoice(linkedChoice,linkedGear);
        linkedChoice=-1;
        ui::End();return;
    }
    bool changed=dirty();
    if(!changed)session.discard=false;
    if(!session.error.empty()){
        titleAt(22,762,session.error,20,peach,w-635);
        ui::SetCursorPos({w-584,741});
        if(action(Restore,"Revert",136,42)){draftObject=*editingObject;session={};}
    }else if(session.discard){
        titleAt(22,762,"Discard your unsaved changes?",23,peach);
    }else{
        titleAt(22,762,changed?"Unsaved changes":"No pending edits",20,changed?gold:accent);
        ui::SetCursorPos({223,741});
        if(changed && action(Restore,"Revert",125,42)){
            session.undo.push_back(draftObject);session.redo.clear();draftObject=*editingObject;
        }
        if(catalog && !labels){
            ui::SetCursorPos({365,741});
            bool status=section=="Statuses";
            if((status?defaults.at(section).contains(conditions.at(record)):valid(defaults[section],record)) && action(Restore,"Defaults",146,42)){
                session.undo.push_back(draftObject);session.redo.clear();
                draftObject=status?defaults.at(section).at(conditions.at(record)):defaults.at(section).at(record);
            }
            if(!linked() && section!="Dungeon" && section!="Monsters" && !changed){
                ui::SetCursorPos({530,741});
                if(status){
                    static char key[72]{};
                    if(action(Copy,"Duplicate",150,42)){key[0]=0;ui::OpenPopup("New status");}
                    if(ui::BeginPopup("New status")){
                        ui::InputTextWithHint("##name","New status name",key,sizeof key);
                        string id=key;
                        bool taken=dataSet.at("EffectRules").contains(id) || dataSet.at("Statuses").contains(id) || dataSet.at("Glossary").contains(id);
                        if(taken)hint("That name is already used.");
                        ui::BeginDisabled(taken || blankCardText(id));
                        if(ui::Button("Create status")){
                            auto before=dataSet;
                            try{
                                duplicateStatus(conditions.at(record),id);persist();
                                record=statusId(id);editingObject=nullptr;toast("Status created");
                            }catch(exception &e){
                                dataSet=move(before);checkCatalog();editingObject=&dataSet.at(section).at(conditions.at(record));session.error=e.what();
                            }
                            ui::CloseCurrentPopup();
                        }
                        ui::EndDisabled();ui::EndPopup();
                    }
                }else if(action(Copy,"Duplicate",150,42)){
                    auto copy=draftObject;
                    string key=section=="Gear"?"name":"Name";
                    copy[key]=txt(copy,key)+" II";
                    if(section=="Classes" && copy["Sprite"]==-1)copy["Sprite"]=record;
                    int next=dataSet[section].size();
                    dataSet[section].push_back(copy);
                    try{persist();record=next;editingObject=nullptr;toast("Copy saved");}
                    catch(exception &e){dataSet[section].erase(next);editingObject=&dataSet[section][record];session.error=e.what();}
                    ui::End();return;
                }
            }
        }
    }
    ui::SetCursorPos({w-416,739});
    bool close=false,save=false;
    if(session.discard){
        if(action(Back,"Keep editing",185,46))session.discard=false;
        ui::SameLine();close=action(Close,"Discard edits",191,46);
    }else{
        if(!linked() && action(Close,"Close",145,46)){session.error.clear();close=requestClose();}
        if(linked())ui::SetCursorPos({w-260,739});else ui::SameLine();
        save=action(Save,"Save changes",229,46,true) || (ctrl && IsKeyPressed(KEY_S));
        if(ui::IsItemHovered())ui::SetTooltip("Save and apply   Ctrl+S");
    }
    ui::End();
    if(close && linked())backToClass();
    else if(close)cancel();
    else if(save)saveDraft(catalog);
}
}

