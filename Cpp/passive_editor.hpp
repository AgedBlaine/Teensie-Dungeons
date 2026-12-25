#pragma once
void passiveEditor(J &g){
    bool custom=g.contains("Passive");
    if(ui::Checkbox("Custom passive",&custom)){
        if(custom){
            if(auto p=passive(g))g["Passive"]=*p;
            else g["Passive"]=dataSet.at("Passives").at("Front Pierce");
            g.erase("Trait");g["desc"]="";
        }else g.erase("Passive");
    }
    if(!custom)return;
    auto &p=g.at("Passive");
    auto choice=[&](string field,const VS &choices){
        int i=indexOf(choices,txt(p,field));
        deskUI::label(field);
        if(!comboBox("##"+field,choices,i))return false;
        p[field]=choices[i];return true;
    };
    VS triggers;
    for(auto &[k,v]:passiveOptions)triggers.push_back(k);
    if(choice("Trigger",triggers)){
        string trigger=txt(p,"Trigger");
        p["Effect"]=passiveOptions.at(trigger)[0];p["Condition"]="Always";
        p["Frequency"]=passiveFrequencies(trigger,txt(p,"Effect"))[0];
        if(trigger=="Roll")p["Amount"]=min(6,p.value("Amount",1));
    }
    string trigger=txt(p,"Trigger");
    choice("Condition",passiveConditions(trigger));
    if(choice("Effect",passiveOptions.at(trigger)))p["Frequency"]=passiveFrequencies(trigger,txt(p,"Effect"))[0];
    number(p,"Amount",1,trigger=="Roll"?6:99);
    choice("Frequency",passiveFrequencies(trigger,txt(p,"Effect")));
    ui::TextWrapped("%s",passiveDescription(p).c_str());
}
