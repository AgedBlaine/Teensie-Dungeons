#pragma once
// The decorative layer is optional. Each action remains labeled in text.
namespace deskUI {
constexpr bool symbols=true;
enum Sign { Add, Remove, Up, Down, Undo, Redo, Save, Close, Copy, Restore, PlaySound, Search, Back, Type, Library };
constexpr Ink surface=rgb(0x242138),deep=rgb(0x19172a),edge=rgb(0x453e5c),soft=rgb(0xc6bed7),accent=rgb(0x83e4c5);
void symbol(ImDrawList *d,Sign sign,P p,Ink c){
    auto stroke=[&](float x,float y,float a,float b){d->AddLine({p.x+x,p.y+y},{p.x+a,p.y+b},c,2);};
    switch(sign){
        case Type:stroke(-7,-6,7,-6);stroke(0,-6,0,6);stroke(-4,6,4,6);break;
        case Library:for(int i:{-6,0,6}){stroke(-7,i,-5,i);stroke(-2,i,7,i);}break;
        case Add:stroke(0,-7,0,7);[[fallthrough]];
        case Remove:stroke(-7,0,7,0);break;
        case Up:case Down:{
            float s=sign==Up?1.f:-1.f;
            stroke(0,7*s,0,-7*s);stroke(-6,-s,0,-7*s);stroke(6,-s,0,-7*s);break;}
        case Close:stroke(-6,-6,6,6);stroke(6,-6,-6,6);break;
        case Copy:d->AddRect({p.x-3,p.y-3},{p.x+7,p.y+7},c,2,0,2);
            stroke(-7,3,-7,-7);stroke(-7,-7,3,-7);break;
        case Save:stroke(-7,0,-2,5);stroke(-2,5,7,-6);break;
        case Search:d->AddCircle({p.x-2,p.y-2},5.5f,c,16,2);stroke(2,2,7,7);break;
        case PlaySound:d->AddTriangleFilled({p.x-5,p.y-7},{p.x+7,p.y},{p.x-5,p.y+7},c);break;
        case Back:stroke(6,0,-6,0);stroke(-6,0,0,6);stroke(-6,0,0,-6);break;
        default:{
            float s=sign==Redo?-1.f:1.f;
            stroke(-7*s,-3,-2*s,-8);stroke(-7*s,-3,-2*s,2);
            d->AddBezierCubic({p.x-7*s,p.y-3},{p.x+9*s,p.y-5},{p.x+9*s,p.y+7},{p.x,p.y+7},c,2);break;}
    }
}
bool action(Sign sign,string label,float width=0,float height=34,bool primary=false){
    ui::PushID(label.c_str());
    if(primary){
        ui::PushStyleColor(ImGuiCol_Button,rgb(0xffc657));
        ui::PushStyleColor(ImGuiCol_ButtonHovered,rgb(0xffdb81));
        ui::PushStyleColor(ImGuiCol_ButtonActive,rgb(0xf3a438));
        ui::PushStyleColor(ImGuiCol_Text,brown);
    }
    ui::PushFont(studioFont);
    auto size=ui::CalcTextSize(label.c_str());
    float gap=symbols?24.f:0.f;
    if(!width)width=size.x+gap+26;
    auto p=ui::GetCursorScreenPos();
    bool clicked=ui::Button("##act",{width,height});
    auto d=ui::GetWindowDrawList();
    Ink color=ui::GetColorU32(ImGuiCol_Text);
    p.x+=roundf((width-size.x-gap)/2);p.y+=height*.5f;
    if(symbols)symbol(d,sign,{p.x+8,p.y},color);
    d->AddText({p.x+gap,p.y-size.y*.5f},color,label.c_str());
    ui::PopFont();
    if(primary)ui::PopStyleColor(4);
    ui::PopID();
    return clicked;
}
void heading(string title){
    ui::PushFont(studioFont);
    ui::PushStyleColor(ImGuiCol_Text,accent);
    ui::SeparatorText(title.c_str());
    ui::PopStyleColor();ui::PopFont();
}
void hint(string s){
    ui::PushStyleColor(ImGuiCol_Text,soft);
    ui::TextWrapped("%s",s.c_str());
    ui::PopStyleColor();
}
void label(string s,float x=184){
    ui::PushFont(studioFont);
    ui::AlignTextToFramePadding();
    ui::TextUnformatted(s.c_str());
    ui::PopFont();ui::SameLine(x);
}
bool match(const string &s,const char *query){
    return !query[0] || search(s.begin(),s.end(),query,query+strlen(query),
        [](unsigned char a,unsigned char b){return tolower(a)==tolower(b);})!=s.end();
}
bool matchesEntry(const J &obj,const char *q){
    if(match(obj.value("Name",obj.value("name","")),q))return true;
    for(auto k:{"First","Second","Third","Skill"})
        if(obj.contains(k) && obj[k].is_object() && (string(k)!="Third" || triple(obj)) && match(txt(obj[k]),q))return true;
    if(obj.contains("Techniques"))for(auto &t:obj["Techniques"])if(match(txt(t),q))return true;
    return false;
}
struct Session {
    vector<J> undo,redo;
    int tab=0,tech=0,previewSlot=0,passiveIndex=0;
    bool jump=false;
    ImGuiID editing=0;
    bool discard=false;
    string error;
    void track(J before,const J &after,ImGuiID active){
        if(before!=after){
            if(!active || active!=editing){
                if(undo.size()==64)undo.erase(undo.begin());
                undo.push_back(move(before));
            }
            redo.clear();error.clear();
        }
        editing=active;
    }
    void restore(J &obj,bool forward){
        auto &stack=forward?redo:undo;
        if(stack.empty())return;
        (forward?undo:redo).push_back(move(obj));
        obj=move(stack.back());stack.pop_back();
        editing=0;error.clear();
    }
};
Session session;
struct ClassReturn {
    int id=-1;
    J draft;
    Session history;
};
ClassReturn parentClass;
int linkedChoice=-1;
bool linkedGear=false;
bool linked(){return parentClass.id>=0;}
void openChoice(int id,bool gear){
    parentClass={record,move(draftObject),move(session)};
    section=gear?"Gear":"Skills";
    record=id;
    editingObject=&dataSet[section][record];
    draftObject=*editingObject;
    session={};
}
void backToClass(){
    section="Classes";record=parentClass.id;
    editingObject=&dataSet[section][record];
    draftObject=move(parentClass.draft);
    session=move(parentClass.history);
    parentClass={};
}
bool dirty(){return (mode==Catalog || mode==Editor) && editingObject && *editingObject!=draftObject;}
bool requestClose(){
    if(!dirty()){if(linked()){backToClass();return false;}return true;}
    session.error.clear();session.discard=!session.discard;
    return false;
}
struct Theme {
    Theme(){
        ui::PushFont(editorBody);
        ui::PushStyleVar(ImGuiStyleVar_WindowPadding,{16,14});
        ui::PushStyleVar(ImGuiStyleVar_FramePadding,{10,7});
        ui::PushStyleVar(ImGuiStyleVar_ItemSpacing,{9,9});
        ui::PushStyleVar(ImGuiStyleVar_FrameRounding,7);
        ui::PushStyleVar(ImGuiStyleVar_ChildRounding,13);
        ui::PushStyleVar(ImGuiStyleVar_SeparatorTextPadding,{0,6});
        ui::PushStyleColor(ImGuiCol_WindowBg,rgb(0x171526));
        ui::PushStyleColor(ImGuiCol_ChildBg,surface);
        ui::PushStyleColor(ImGuiCol_Border,edge);
        ui::PushStyleColor(ImGuiCol_FrameBg,rgb(0x141324));
        ui::PushStyleColor(ImGuiCol_Text,rgb(0xfff6e5));
        ui::PushStyleColor(ImGuiCol_TextDisabled,soft);
        ui::PushStyleColor(ImGuiCol_Separator,edge);
        ui::PushStyleColor(ImGuiCol_Button,rgb(0x413958));
        ui::PushStyleColor(ImGuiCol_ButtonHovered,rgb(0x594f72));
        ui::PushStyleColor(ImGuiCol_ButtonActive,rgb(0x316b6c));
        ui::PushStyleColor(ImGuiCol_Header,rgb(0x305a60));
        ui::PushStyleColor(ImGuiCol_HeaderHovered,rgb(0x48405e));
        ui::PushStyleColor(ImGuiCol_CheckMark,accent);
        ui::PushStyleColor(ImGuiCol_Tab,rgb(0x39334e));
        ui::PushStyleColor(ImGuiCol_TabHovered,rgb(0x456265));
        ui::PushStyleColor(ImGuiCol_TabSelected,rgb(0x276259));
        ui::PushStyleColor(ImGuiCol_TabDimmed,rgb(0x39334e));
        ui::PushStyleColor(ImGuiCol_TabDimmedSelected,rgb(0x276259));
    }
    ~Theme(){ui::PopStyleColor(18);ui::PopStyleVar(6);ui::PopFont();}
};
}

