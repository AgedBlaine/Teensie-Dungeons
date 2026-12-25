#pragma once
void editRoutes(J &obj){
    heading("Die destinations");
    hint("Route choices, roll highlights and exact odds all use these rules.");
    VS scope={"Dungeon defaults"};
    for(auto &row:obj.at("Floors"))scope.push_back(txt(row));
    static int depth=0;
    depth=clamp(depth,0,int(scope.size())-1);
    comboBox("##routeScope",scope,depth);
    auto &owner=depth?obj.at("Floors").at(depth-1):obj;
    if(depth){
        bool custom=owner.contains("Routes");
        if(ui::Checkbox("Override routes on this floor",&custom)){
            if(custom)owner["Routes"]=obj.at("Routes");else owner.erase("Routes");
        }
        if(!custom)return;
    }
    auto &r=owner.at("Routes");
    for(int i=0;i<6;i++){
        ui::PushID(i);
        label("Roll "+str(i+1));
        int face=r.at("Faces")[i];
        if(comboBox("##face",routeNames,face))r["Faces"][i]=face;
        ui::PopID();
    }
    hint("Set minimum to zero to disable a bonus. Matching dice must show the same face.");
    for(string k:{"Merchant","Forge"}){
        auto &b=r.at(k);
        ui::PushID(k.c_str());heading(k=="Forge"?"Runeforge":k);
        int parity=indexOf(parityNames,txt(b,"Parity"));
        label("Eligible dice");
        if(comboBox("##parity",parityNames,parity))b["Parity"]=parityNames[parity];
        number(b,"Minimum",0,6);number(b,"Matching",1,6);
        ui::PopID();
    }
}
void eventItem(J &choice,string key){
    VS labels={"None"};VI ids={-1};
    for(int i=0;i<dataSet.at("Gear").size();++i){
        if(i==retiredSword || (key=="Item" && gear(i).value("EmptyFlask",false)))continue;
        labels.push_back(txt(gear(i),"name"));ids.push_back(i);
    }
    label(key=="Needs"?"Required item":"Reward item");
    int n=indexOf(ids,choice.value(key,-1));
    if(comboBox("##"+key,labels,n))choice[key]=ids[n];
}
void editEvents(J &obj){
    heading("Mystery events");
    stringField(obj,"MysteryText");
    hint("Fallback text appears when no events qualify. Floor 0 allows any depth. Players may always leave.");
    auto &rows=obj.at("Events");
    static int selected=0;
    if(action(Add,"Add event")){
        selected=int(rows.size());
        rows.push_back(J{{"Name","Event "+str(selected+1)},{"Text","Something stirs in the dark."},
            {"Choices",J::array({J{{"Label","Investigate"}}})}});
    }
    if(rows.empty())return;
    selected=clamp(selected,0,int(rows.size())-1);
    VS titles;for(auto &row:rows)titles.push_back(txt(row));
    ui::SetNextItemWidth(320);comboBox("##event",titles,selected);ui::SameLine();
    if(action(Remove,"Remove event")){rows.erase(selected);return;}
    auto &row=rows[selected];
    stringField(row,"Name");stringField(row,"Text");
    number(row,"Floor",0,999);optionalNumber(row,"Weight",1,1,999);boolField(row,"Once");
    auto &choices=row["Choices"];
    hint("Requirements check party funds, belongings and each living hero's HP. HP loss is nonlethal. Rewards go to the first pack with space.");
    for(int i=0;i<choices.size();++i){
        auto &c=choices[i];
        ui::PushID(i);
        if(ui::CollapsingHeader(("Choice "+str(i+1)+"   "+txt(c,"Label")+"###choice").c_str())){
            stringField(c,"Label");
            number(c,"Cost",0,999);number(c,"RequiredHP",0,999);eventItem(c,"Needs");
            number(c,"Gold",0,999);eventItem(c,"Item");
            int hp=c.value("Health",0);
            label("HP change each");ui::SetNextItemWidth(176);
            if(ui::InputInt("##eventHP",&hp))c["Health"]=clamp(hp,-999,999);
            VS kinds=conditions;kinds.insert(kinds.begin(),"None");
            int status=indexOf(conditions,c.value("Status",""))+1;
            label("Party status");
            if(comboBox("##eventStatus",kinds,status))c["Status"]=status?kinds[status]:"";
            if(status)optionalNumber(c,"Stacks",1,1,99);
            int fight=c.value("Fight",0);
            label("Follow-up");
            if(comboBox("##fight",{"Continue","Minor encounter","Major encounter"},fight))c["Fight"]=fight;
            if(choices.size()>1 && action(Remove,"Remove choice"))choices.erase(i--);
        }
        ui::PopID();
    }
    if(choices.size()<3 && action(Add,"Add choice"))choices.push_back(J{{"Label","New choice"}});
}
