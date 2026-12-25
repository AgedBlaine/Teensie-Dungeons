#pragma once
J newPassiveRule(const string &t,const string &e){
    J r={{"Trigger",t},{"Condition",passiveConditions(t).front()},{"Target",passiveTargets(t,e).front()},
         {"Effect",e},{"Amount",1},{"Frequency",passiveFrequencies(t,e).front()}};
    if(t=="Summon falls")r["Source"]="Summon dice";
    if(t=="Health drops")r["Threshold"]=50;
    if(t=="Transform")for(int i=0;i<dataSet.at("Summons").size();++i)
        if(petDef(i).value("Form",false)){r["Form"]=i;break;}
    if(e=="Charge")r.update(J{{"Activation","Hit"},{"Reward","Damage"},{"Power",1},
                              {"Required",1},{"Spend",1},{"Capacity",1},{"Reset","Battle"}});
    return r;
}
void editPassiveRule(J &p){
    auto choice=[&](string field,const VS &choices){
        deskUI::label(field);
        int i=indexOf(choices,p.value(field,choices.front()));
        if(choices.size()==1){ui::TextUnformatted(choices.front().c_str());return false;}
        ui::SetNextItemWidth(-1);
        if(!comboBox("##"+field,choices,i))return false;
        p[field]=choices[i];return true;
    };
    VS triggers;
    for(auto &[k,v]:passiveOptions)triggers.push_back(k);
    if(choice("Trigger",triggers)){
        auto t=txt(p,"Trigger");
        p=newPassiveRule(t,passiveOptions.at(t)[0]);
    }
    auto t=txt(p,"Trigger");
    choice("Condition",passiveConditions(t));
    if(t=="Health drops")number(p,"Threshold",1,100);
    if(t=="Transform"){
        VI ids;VS names;
        for(int i=0;i<dataSet.at("Summons").size();i++)if(petDef(i).value("Form",false)){
            ids.push_back(i);names.push_back(txt(petDef(i)));
        }
        int idx=indexOf(ids,p.value("Form",-1));
        deskUI::label("First form");
        if(comboBox("##form",names,idx))p["Form"]=ids[idx];
    }
    if(choice("Effect",passiveOptions.at(t))){
        auto next=newPassiveRule(t,txt(p,"Effect"));
        next["Condition"]=p["Condition"];
        if(p.contains("Form"))next["Form"]=p.at("Form");
        next["Amount"]=min(p.value("Amount",1),passiveLimit(txt(next,"Effect")));
        p=move(next);
    }
    string e=txt(p,"Effect");
    choice("Target",passiveTargets(t,e));
    if(t=="Summon falls")choice("Source",wardSources);
    int limit=passiveLimit(e);
    if(limit>1)number(p,"Amount",1,limit);
    if(e=="Charge"){
        number(p,"Capacity",0,99);
        deskUI::hint("Capacity 0 allows unlimited charges.");
        number(p,"Required",1,99);
        number(p,"Spend",1,99);
        choice("Activation",activations);
        choice("Reward",rewards);
        number(p,"Power",1,99);
        choice("Reset",resets);
    }
    choice("Frequency",passiveFrequencies(t,e));
}
void passiveEditor(J &g){
    bool custom=g.contains("Passive");
    auto &index=deskUI::session.passiveIndex;
    if(ui::Checkbox("Custom passive",&custom)){
        index=0;
        if(custom){
            auto p=passive(g);
            g["Passive"]=p?*p:newPassiveRule("Attack","Pierce");
            g.erase("Trait");g["desc"]="";
        }else g.erase("Passive");
    }
    if(!custom)return;
    auto &def=g.at("Passive");
    deskUI::label("Copy from");
    ui::SetNextItemWidth(-1);
    if(ui::BeginCombo("##template","Choose equipment...")){
        for(int i=0;i<dataSet.at("Gear").size();++i){
            auto &item=gear(i);
            auto p=passive(item);
            if(!p)continue;
            ui::PushID(i);
            if(gearRow(txt(item,"name"),item,false)){def=*p;index=0;g["desc"]="";}
            if(ui::IsItemHovered())ui::SetTooltip("%s",passiveDescription(*p).c_str());
            ui::PopID();
        }
        ui::EndCombo();
    }
    auto count=[&]{return def.contains("Rules")?int(def.at("Rules").size()):1;};
    auto rule=[&](int i)->J&{return def.contains("Rules")?def.at("Rules").at(i):def;};
    index=clamp(index,0,count()-1);
    VS labels;
    for(int i=0;i<count();i++)labels.push_back(str(i+1)+"   "+txt(rule(i),"Trigger")+" / "+txt(rule(i),"Effect"));
    ui::SetNextItemWidth(-176);
    comboBox("##linked",labels,index);
    ui::SameLine();
    ui::BeginDisabled(count()>=8);
    if(ui::Button("+ Rule")){
        if(!def.contains("Rules"))def=J{{"Rules",J::array({def})}};
        auto &rules=def.at("Rules");
        for(auto &[t,options]:passiveOptions){
            if(any_of(rules.begin(),rules.end(),[&](auto &r){return r.at("Trigger")==t;}))continue;
            rules.push_back(newPassiveRule(t,options.front()));break;
        }
        index=count()-1;
    }
    ui::EndDisabled();ui::SameLine();
    ui::BeginDisabled(count()<2);
    if(ui::Button("Remove")){
        def.at("Rules").erase(index);
        index=min(index,count()-1);
        if(count()==1){J keep=rule(0);def=move(keep);}
    }
    ui::EndDisabled();
    ui::PushID(index);
    editPassiveRule(rule(index));
    ui::PopID();
    try{
        validatePassive(def);
        deskUI::hint(passiveDescription(def));
    }catch(exception &ex){ui::TextWrapped("%s",ex.what());}
}
