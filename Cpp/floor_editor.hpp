#pragma once
int selectedFloor=0;
void editFloors(J &obj){
    auto &rows=obj.at("Floors");
    selectedFloor=clamp(selectedFloor,0,int(rows.size())-1);
    VS labels;
    for(int i=0;i<rows.size();++i)labels.push_back(str(i+1)+"  "+txt(rows[i]));
    comboBox("##depth",labels,selectedFloor);
    if(deskUI::action(deskUI::Add,"Add floor")){
        auto copy=rows.at(selectedFloor);
        selectedFloor=int(rows.size());
        copy["Name"]="Floor "+str(selectedFloor+1);
        rows.push_back(copy);
    }
    auto &row=rows.at(selectedFloor);
    stringField(row,"Name");
    VS scenes;
    for(auto &p:fs::directory_iterator("data/Art")){
        auto key=p.path().stem().string();
        if(p.path().extension()==".png" && !sheets::layouts.count(key) && key!="fire")scenes.push_back(key);
    }
    sort(scenes.begin(),scenes.end());
    int scene=indexOf(scenes,txt(row,"Background")),weather=indexOf(weatherTypes,txt(row,"Weather"));
    deskUI::label("Background");
    if(comboBox("##background",scenes,scene))row["Background"]=scenes[scene];
    deskUI::label("Weather");
    if(comboBox("##weather",weatherTypes,weather))row["Weather"]=weatherTypes[weather];
    auto enemies=names("Monsters");
    int boss=row.at("Boss");
    deskUI::label("Boss");
    if(comboBox("##boss",enemies,boss))row["Boss"]=boss;
    number(row,"BossSize",100,260);
    boolField(row,"Hover");
    if(ui::CollapsingHeader("Random enemy pool")){
        ui::TextWrapped("Select regular enemies. The boss only joins random fights if checked here.");
        VI pool=row.at("Roster");
        for(int i=0;i<enemies.size();++i){
            bool on=has(pool,i);
            ui::PushID(i);
            if(ui::Checkbox(enemies[i].c_str(),&on)){
                if(on)pool.push_back(i);else erase(pool,i);
                row["Roster"]=pool;
            }
            ui::PopID();
        }
    }
    number(obj,"ScalingStarts",1,999);
}
