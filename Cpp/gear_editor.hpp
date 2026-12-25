#pragma once
#include "passive_editor.hpp"
void gearEffects(J &g) {
    if (!g["Use"].empty()){
        deskUI::hint("This item is consumed on use. Edit its effects on the Consumable tab.");
        return;
    }
    deskUI::heading("Passive ability");
    passiveEditor(g);
    if(!g.contains("Passive")){
    string trait=g.value("Trait","");
    auto label=[&](const J &entry){return txt(entry,"name");};
    string chosen="None";
    for(auto &entry:defaults["Gear"]) if(!trait.empty() && entry.value("Trait","")==trait) chosen=label(entry);
    if(ui::BeginCombo("##ability",chosen.c_str())){
        if(ui::Selectable("None",trait.empty()) && !trait.empty()){
            g.erase("Trait");g["desc"]="";
        }
        for(auto &entry:defaults["Gear"]) if(entry.contains("Trait")){
            if(gearRow(label(entry),entry,entry["Trait"]==trait) && entry["Trait"]!=trait){
                g["Trait"]=entry["Trait"];g["desc"]="";
            }
            if(ui::IsItemHovered()) ui::SetTooltip("%s",txt(entry,"desc").c_str());
        }
        ui::EndCombo();
    }
    if(auto p=passive(g))deskUI::hint(passiveDescription(*p));
    }
    deskUI::heading("Attribute bonuses");
    for (int i = 0; i < bonusKeys.size(); ++i) {
        auto key = bonusKeys[i];
        int v = g.value(key, 0);
        if (!v) continue;
        ui::PushID(i);
        ui::SetNextItemWidth(205);
        if (ui::BeginCombo("##bonus", bonusNames[i].c_str())) {
            for (int j = 0; j < bonusKeys.size(); ++j)
                if (!g.value(bonusKeys[j], 0) && ui::Selectable(bonusNames[j].c_str())) {
                    g[key] = 0;
                    g[bonusKeys[j]] = clamp(v, j == 1 || j == 4 ? -5 : 1, j == 1 || j == 4 ? 10 : 999);
                }
            ui::EndCombo();
        }
        ui::SameLine();
        ui::SetNextItemWidth(125);
        if (ui::InputInt("##amount", &v))
            g[key] = clamp(v, i == 1 || i == 4 ? -5 : 0, i == 1 || i == 4 ? 10 : 999);
        ui::SameLine();
        if (deskUI::action(deskUI::Remove,"Remove")) g[key] = 0;
        ui::PopID();
    }
    if (ui::BeginCombo("##addBonus", "+ Add equipment effect")) {
        for (int i = 0; i < bonusKeys.size(); ++i)
            if (!g.value(bonusKeys[i], 0) && ui::Selectable(bonusNames[i].c_str()))
                g[bonusKeys[i]] = 1;
        ui::EndCombo();
    }

}
void gearButton(J &g, float x, float y) {
    if (!studio || mode != None) return;
    R b = center(x, y, 40, 23);
    box(b, rgb(0x43335a), gold, 5);
    text("FX", x, y, 15, gold);
    if (mark(b)) {
        editingObject = &g;
        draftObject = g;
        deskUI::session={};
        mode = Editor;
    }
}
void iconPicker(J &value){
    auto tile=[](int id){
        ui::PushID(id);
        auto pos=ui::GetCursorScreenPos();
        bool clicked=ui::Button("##icon",{44,44});
        auto previous=dl;
        dl=ui::GetWindowDrawList();
        icon(id,pos.x+22,pos.y+22,38);
        dl=previous;
        ui::PopID();
        return clicked;
    };
    if(tile(value.get<int>())) ui::OpenPopup("Choose icon");
    ui::SameLine();
    ui::TextUnformatted("Choose icon");
    if(ui::BeginPopup("Choose icon")){
        for(int id=0;id<art::current.icons.size();++id){
            if(id%11) ui::SameLine();
            if(tile(id)){value=id;ui::CloseCurrentPopup();}
        }
        ui::EndPopup();
    }
}
