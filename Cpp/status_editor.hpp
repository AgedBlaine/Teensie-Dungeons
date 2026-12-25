#pragma once
void statusArt(int icon,int value,float x,float y,float side,float time);

namespace deskUI {
void statusEditor(J &d,const string &page){
    auto select=[&](string label,string key,const VS &options){
        int i=indexOf(options,txt(d,key));
        deskUI::label(label);
        if(!comboBox("##"+key,options,i))return false;
        d[key]=options[i];return true;
    };
    if(page=="Mechanics"){
        heading("While active");
        auto &list=d.at("Rules");
        int remove=-1;
        auto newRule=[](int i){
            auto op=StatusOp(i);
            J r={{"Op",statusOps[i]}};
            if(numeric(op))r["Value"]=op==StatusOp::DivideDice?2:1;
            if(scalable(op))r["PerStack"]=true;
            return r;
        };
        auto used=[&](string name){
            return any_of(list.begin(),list.end(),[&](auto &r){return r.at("Op")==name;});
        };
        for(int j=0;j<list.size();++j){
            ui::PushID(j);
            auto &r=list.at(j);
            label("Effect "+str(j+1));
            if(ui::BeginCombo("##op",txt(r,"Op").c_str())){
                for(int i=0;i<statusOps.size();++i)if(!used(statusOps[i]) || r.at("Op")==statusOps[i])
                    if(ui::Selectable(statusOps[i].c_str(),r.at("Op")==statusOps[i]) && r.at("Op")!=statusOps[i])r=newRule(i);
                ui::EndCombo();
            }
            ui::SameLine();ui::BeginDisabled(list.size()==1);
            if(action(Remove,"Remove"))remove=j;
            ui::EndDisabled();
            auto op=StatusOp(indexOf(statusOps,txt(r,"Op")));
            if(numeric(op)){
                int lo=op==StatusOp::DieCost?0:op==StatusOp::DivideDice?2:1;
                int hi=op==StatusOp::StartingFace || op==StatusOp::GoldenDice?6:99;
                number(r,"Value",lo,hi);
                if(scalable(op)){
                    ui::SameLine();bool scale=r.value("PerStack",false);
                    if(ui::Checkbox("Per stack",&scale))r["PerStack"]=scale;
                }
            }
            ui::PopID();
        }
        if(remove>=0)list.erase(remove);
        if(list.size()<statusOps.size() && action(Add,"Add effect",155)){
            for(int i=0;i<statusOps.size();++i)if(!used(statusOps[i])){list.push_back(newRule(i));break;}
        }
        heading("Stacks");
        select("Reapply","Stack",statusStacking);
        number(d,"Cap",0,999);
        hint("A cap of 0 allows unlimited stacks. Recovery rolls need a cap of 1 to 6.");
        boolField(d,"Purgeable");
        if(d.contains("Links")){
            heading("Equipment interactions");
            for(auto &link:d.at("Links"))hint(link.get<string>());
        }
    }else if(page=="Duration"){
        heading("Turn end");
        if(select("Recovery","Recovery",statusRecovery) && d.at("Recovery")=="Decay" && !d.contains("Decay"))d["Decay"]=1;
        if(d.at("Recovery")=="Decay")number(d,"Decay",1,999);
        if(d.at("Recovery")=="Roll")hint("Clear on a D6 roll equal to or above the current stack count.");
        heading("Other expiration");
        select("Clear on","Expiry",statusExpiry);
        for(auto [key,title]:{pair{"ClearStart","Clear at battle start"},{"ClearBattle","Clear at battle end"},{"ClearForm","Clear on transformation"}}){
            bool v=d.at(key);if(ui::Checkbox(title,&v))d[key]=v;
        }
    }else{
        heading("Combat appearance");
        if(select("Show as","Display",statusDisplay))d["Icon"]=0;
        if(d.at("Display")=="Badge")number(d,"Icon",0,int(art::current.icons.size())-1);
        if(d.at("Display")=="Counter"){
            for(int i=0;i<8;++i){
                ui::PushID(i);
                if(i)ui::SameLine();
                auto p=ui::GetCursorScreenPos();
                if(ui::Selectable("##counter",d.at("Icon")==i,0,{62,62}))d["Icon"]=i;
                auto old=dl;dl=ui::GetWindowDrawList();
                sprite("status",i,center(p.x+31,p.y+31,52,52));
                dl=old;ui::PopID();
            }
            stringField(d,"Color");
            hint("Use six hexadecimal digits for the combat feedback color.");
        }
    }
}
void drawStatusPreview(float x,float y,const J &d){
    auto old=dl;dl=ui::GetWindowDrawList();
    box(center(x,y+322,316,644),surface,edge,16);
    text("LIVE PREVIEW",x,y+33,16,gold);
    int level=min(3,d.value("Cap",0)?d.value("Cap",0):3);
    int iconId=d.at("Icon");
    if(d.at("Display")=="Badge")icon(iconId,x,y+119,108);
    else if(d.at("Display")=="Counter")statusArt(iconId,level,x,y+119,112,now);
    else text("Hidden in combat",x,y+119,21,soft);
    text(conditions.at(record),x,y+207,26,cream,282);
    text(str(level)+(level==1?" stack":" stacks"),x,y+241,19,accent);
    dl=old;
    ui::SetCursorScreenPos({x-136,y+277});
    ui::BeginChild("status-preview",{272,343});
    ui::TextWrapped("%s",statusHelp(d,level).c_str());
    ui::EndChild();
}
}
