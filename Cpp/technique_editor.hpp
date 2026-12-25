#pragma once
void ruleEditor(J &t) {
    auto slots = split(txt(t, "Rule"), '&');
    auto opts = rules;
    opts.push_back("Doubles");
    for (int j = 0; j < slots.size(); j++) {
        int i = slots[j] == "Double" ? rules.size() : indexOf(rules, slots[j]);
        ui::PushID(j);
        deskUI::label("Die "+str(j+1));
        ui::SetNextItemWidth(145);
        if (comboBox("##rule", opts, i)) {
            if (i == rules.size())
                slots = {"Double", "Double"};
            else {
                if (slots[0] == "Double")
                    slots = {"Any", "Any"};
                slots[j] = opts[i];
            }
        }
        ui::SameLine();
        bool locked = t.value("LockMask", 0) & (1 << j);
        if (ui::Checkbox("Lock until Unlock or camp", &locked))
            t["LockMask"] = t.value("LockMask", 0) ^ (1 << j);
        ui::PopID();
    }
    if (deskUI::action(slots.size()==1?deskUI::Add:deskUI::Remove,slots.size() == 1 ? "Add second die" : "Remove second die")) {
        if (slots.size() == 1)
            slots.push_back(slots[0]);
        else {
            slots.resize(1);
            if (slots[0] == "Double")
                slots[0] = "Any";
            t["LockMask"] = t.value("LockMask", 0) & 1;
        }
    }
    t["Rule"] = slots[0] + (slots.size() == 2 ? "&" + slots[1] : "");
}
// Forms use the existing creature records so edits to stats and Revert stay live.
void clearEffectOptions(J &e){
    for(auto key:{"When","Duration","Step","Count"})e.erase(key);
}
int fxForm(const J &e){
    int id=e.value("Creature",0);
    return operation(e)=="Summon" && petDef(id).value("Form",false) ? id : -1;
}
void selectForm(J &e,int id){
    clearEffectOptions(e);
    e["Kind"]="Summon";
    e["Creature"]=id;
    e["Target"]="Self";
    e["Dice"]=false;
    e["Amount"]=0;
}
void effectEditor(J &list, bool dice, bool consumable=false) {
    for (int j = 0; j < list.size(); j++) {
        ui::PushID(j);
        auto &e = list[j];
        deskUI::heading("Effect "+str(j+1));
        bool npc=mode==Catalog && (section=="Monsters" || (section=="Summons" && !draftObject.value("Form",false)));
        string context=consumable?"Consumable":npc?"NPC":"Hero";
        int form=fxForm(e);
        string action=form>=0 ? txt(petDef(form))+" Form" : txt(e,"Kind");
        ui::SetNextItemWidth(235);
        if(ui::BeginCombo("##action",action.c_str(),ImGuiComboFlags_HeightLarge)){
            static char query[72]{};
            if(ui::IsWindowAppearing()){query[0]=0;ui::SetKeyboardFocusHere();ui::SetScrollY(0);}
            ui::SetNextItemWidth(-1);
            ui::InputTextWithHint("##query","Find an effect",query,sizeof query);
            for(auto &[group,names]:effectGroupsMenu){
                bool heading=false;
                for(auto &name:names){
                    auto &spec=effectRule(name);
                    if(!allowedEffect(spec,context))continue;
                    if(!deskUI::match(name,query))continue;
                    if(!heading){ui::SeparatorText(group.c_str());heading=true;}
                    if(ui::Selectable(name.c_str(),name==action)){
                        if(form>=0){
                            e["Creature"]=0;
                            e["Target"]="Target";
                            e["Amount"]=1;
                        }
                        if(form>=0 || name!=e.at("Kind")){
                            clearEffectOptions(e);
                            if(spec.contains("Hits"))e["Hits"]=spec.at("Hits");
                        }
                        e["Kind"]=name;
                        if(potionDiceEffect(name)){
                            e["Target"]="Self";e["Dice"]=false;e["Amount"]=spec.at("Op")=="Midas"?3:1;
                        }
                        if(spec.at("Op")=="Lend") e["Target"]="Target";
                        if(spec.at("Op")=="Lend" || refundsDice(name)){
                            e["Amount"]=1;e["Dice"]=false;
                        }
                        if(refundsDice(name)) e["Target"]="Self";
                    }
                    if(ui::IsItemHovered()) ui::SetTooltip("%s",keywordHelp(name).c_str());
                }
            }
            if(!npc){
                bool formHeading=false;
                for(int id=0;id<dataSet["Summons"].size();++id){
                    auto &spec=petDef(id);
                    if(!spec.value("Form",false) || !deskUI::match(txt(spec)+" Form",query))continue;
                    if(query[0] && !formHeading){ui::SeparatorText("Forms");formHeading=true;}
                    ui::PushID(id);
                    if(ui::Selectable((txt(spec)+" Form").c_str(),id==form))selectForm(e,id);
                    if(ui::IsItemHovered())ui::SetTooltip("%s",keywordHelp("Become").c_str());
                    ui::PopID();
                }
            }
            ui::EndCombo();
        }
        ui::SameLine();
        form=fxForm(e);
        int to=indexOf(targets,txt(e,"Target"));
        auto &spec=definition(e);
        auto &op=operation(e);
        bool loan=op=="Lend";
        bool refund=refundsDice(txt(e,"Kind"));
        if(form>=0){
            auto &spec=petDef(form);
            ui::TextColored(ui::ColorConvertU32ToFloat4(mint),"%s   /   %d HP   /   %d Armor   /   %d D6",
                to==1?"Self":txt(e,"Target").c_str(),spec.value("Health",0),spec.value("Armor",0),spec.value("Dice",1));
        }else if(potionDiceEffect(txt(e,"Kind"))){
            bool midas=op=="Midas";
            ui::TextUnformatted(midas?"Self • Gold per die":"Self • Golden sixes");
            ui::SameLine();ui::SetNextItemWidth(120);
            int amount=e.value("Amount",1);
            if(ui::InputInt("##amount",&amount))e["Amount"]=clamp(amount,1,midas?99:6);
        }else if(loan || refund){
            ui::TextColored(ui::ColorConvertU32ToFloat4(mint),"%s",loan?"Any Ally":"Self");
        }else{
            ui::SetNextItemWidth(174);
            static const VS normal={"Selected target","Self","All allies","All enemies","Others"};
            static const VS opposed={"Selected target","Self","All enemies","All allies","Others"};
            if(comboBox("##applies",mode==Catalog && section=="Monsters"?opposed:normal,to))
                e["Target"]=targets[to];
            if(spec.value("UsesAmount",true)){
                ui::SameLine();
                ui::AlignTextToFramePadding();ui::TextUnformatted("Amount");ui::SameLine();
                ui::SetNextItemWidth(141);
                int value=e.value("Amount",0);
                if(ui::InputInt("##amount",&value))e["Amount"]=clamp(value,op=="Strike" && dice?-6:0,99);
                if(dice) {
                    bool add=e.value("Dice",false);
                    if(ui::Checkbox("Add slotted dice",&add)) e["Dice"]=add;
                }
            }
        }
        if(ui::IsItemHovered()) ui::SetTooltip("%s",keywordHelp(form>=0?"Become":txt(e,"Kind")).c_str());
        if(op=="Combo"){
            VS bonuses;
            for(auto &v:effects)if(comboBonus(effectRule(v)))bonuses.push_back(v);
            int i=indexOf(bonuses,e.value("BonusKind","Damage"));
            if(comboBox("Bonus",bonuses,i)){clearEffectOptions(e);e["BonusKind"]=bonuses[i];}
        }
        auto &applied=op=="Combo"?effectRule(e.value("BonusKind","Damage")):spec;
        if(applied.contains("Hits")){
            int hits=e.value("Hits",applied.value("Hits",2));
            deskUI::label("Hits");ui::SetNextItemWidth(160);
            if(ui::InputInt("##hits",&hits))e["Hits"]=clamp(hits,1,20);
        }
        if(applied.at("Op")=="Give Reroll"){
            int count=e.value("Count",applied.value("Count",1));
            deskUI::label("Rerolls");ui::SetNextItemWidth(160);
            if(ui::InputInt("##count",&count))e["Count"]=clamp(count,1,99);
        }
        if(spec.value("Mode","")=="Adjust"){
            int step=e.value("Step",spec.value("Step",1));
            deskUI::label("Change die by");ui::SetNextItemWidth(160);
            if(ui::InputInt("##step",&step)){
                if(!step)step=e.value("Step",spec.value("Step",1))<0?1:-1;
                e["Step"]=clamp(step,-5,5);
            }
        }
        if(form>=0){
            VS durations=formDurations;durations.insert(durations.begin(),"Card default");
            int i=indexOf(durations,e.value("Duration","Card default"));
            durations[0]="Card default ("+draftObject.value("FormDuration","Until reverted")+")";
            deskUI::label("Form duration");
            if(comboBox("##duration",durations,i)){if(!i)e.erase("Duration");else e["Duration"]=durations[i];}
        }
        if(applied.at("Op")=="Summon" && form<0){
            VS creatures;
            VI ids;
            for(int id=0;id<dataSet["Summons"].size();++id){
                if(petDef(id).value("Form",false))continue;
                ids.push_back(id);
                creatures.push_back(txt(petDef(id)));
            }
            int i=indexOf(ids,e.value("Creature",0));
            if(comboBox("Creature",creatures,i))e["Creature"]=ids[i];
        }
        if(conditionalOp(op) && !spec.contains("When") && dice){
            VS choices=effectConditions;
            if(npc)erase(choices,"Combo");
            deskUI::label("Condition");
            int i=indexOf(choices,e.value("When","Always"));
            ui::SetNextItemWidth(200);
            if(comboBox("##when",choices,i)){if(!i)e.erase("When");else e["When"]=choices[i];}
            ui::SameLine();
        }
        if (j > 0) {
            if (deskUI::action(deskUI::Up,"Move up"))swap(list[j],list[j-1]);
            ui::SameLine();
        }
        bool remove = deskUI::action(deskUI::Remove,"Remove");
        ui::PopID();
        if (remove) {
            list.erase(j);
            break;
        }
    }
    ui::Spacing();
    if (deskUI::action(deskUI::Add,"Add effect"))
        list.push_back(J{{"Kind", "Damage"},
                         {"Target", "Target"},
                         {"Amount", 1},
                         {"Dice", false},
                         {"Hits", 2},
                         {"Creature", 0},
                         {"BonusKind", "Damage"}});
}
void techEditor(J &t,bool innate=false,string inheritedEvent="") {
    stringField(t,"Name");
    bool enemy=mode==Catalog && section=="Monsters";
    ui::PushFont(studioFont);
    bool open=ui::BeginTabBar("techPages",ImGuiTabBarFlags_FittingPolicyScroll);
    ui::PopFont();
    if(!open)return;
    if(ui::BeginTabItem("Effects",nullptr,deskUI::session.jump?ImGuiTabItemFlags_SetSelected:0)){
        bool target=any_of(t["Effects"].begin(),t["Effects"].end(),[](auto &e){return e.at("Target")=="Target";});
        if(!givesDie(t) && target){
            deskUI::label("Selected target");
            int side=t.value("Friendly",false)?1:0;
            ui::SetNextItemWidth(176);
            if(comboBox("##side",enemy?VS{"Ally","Enemy"}:VS{"Enemy","Ally"},side))t["Friendly"]=side==1;
        }
        if (!friendly(t)) {
            deskUI::label("Range");
            int range=t.value("Melee",false)?1:t.value("LongRange",false)?2:0;
            ui::SetNextItemWidth(222);
            if(comboBox("##range",{"Any rank","Frontline (1-2)","Backline (3-4)"},range)){
                t["Melee"]=range==1;t["LongRange"]=range==2;
            }
        }
        if(!enemy && !(section=="Summons" && !draftObject.value("Form",false))){
            VS events={"None"};
            for(auto &[name,allowed]:techRules().at("PassiveEvents").items())events.push_back(name);
            auto current=t.value("PassiveEvent",inheritedEvent);
            int idx=current.empty()?0:indexOf(events,current);
            deskUI::label("Passive trigger");
            ui::SetNextItemWidth(222);
            if(comboBox("##event",events,idx))t["PassiveEvent"]=idx?events[idx]:"";
        }
        effectEditor(t["Effects"],true);
        if(givesDie(t) && t.value("LockMask",0))deskUI::hint("Clear the lock on the Dice tab to lend a die.");
        ui::EndTabItem();
    }
    if(ui::BeginTabItem("Dice")){
        deskUI::heading("Activation");
        deskUI::label("Uses per round");
        int uses=t.value("Uses",1);
        ui::SetNextItemWidth(176);
        if(comboBox("##uses",{"Unlimited","Once","Twice"},uses))t["Uses"]=uses;
        ruleEditor(t);
        deskUI::heading("Position");
        number(t,"Front",0,99);
        ui::EndTabItem();
    }
    if(ui::BeginTabItem("Sound & text")){
        VS choices = {"Automatic", "Silent"};
        choices.insert(choices.end(), combatPools.begin(), combatPools.end());
        for (const auto &[id, layers] : fx::live.pools)
            if (!has(choices, id))
                choices.push_back(id);
        int index = indexOf(choices, t.value("Sound", "Automatic"));
        deskUI::label("Sound pool");
        ui::SetNextItemWidth(295);
        if (comboBox("##pool", choices, index)) {
            if (index == 0)
                t.erase("Sound");
            else
                t["Sound"] = choices[index];
        }
        ui::SameLine();
        ui::BeginDisabled(index < 2 || mute);
        if (deskUI::action(deskUI::PlaySound,"Preview") && index >= 2)
            sound(choices[index]);
        ui::EndDisabled();
        ui::TextDisabled("Automatic follows the effects. A custom sound plays once.");
        stringField(t, "Caption");
        ui::TextDisabled("Use {die} for live values. Blank uses effect text.");

        ui::EndTabItem();
    }
    if(innate && ui::BeginTabItem("Runeforge")){
        auto &base=t;
        ui::PushID("upgrade");
        bool custom=base.contains("Runeforge");
        if(ui::Checkbox("Custom upgraded technique",&custom)){
            if(custom)base["Runeforge"]=runeVersion(base);
            else base.erase("Runeforge");
        }
        if(custom){
            ui::TextWrapped("This version replaces the basic technique for the rest of the run.");
            techEditor(base["Runeforge"],false,base.value("PassiveEvent",""));
        }else{
            auto t=runeVersion(base);
            ui::TextWrapped("Automatic    %s / %s / %s",txt(t).c_str(),txt(t,"Rule").c_str(),
               t.value("Uses",1)==0?"Unlimited":t.value("Uses",1)==2?"Twice per round":"Once per round");
        }
        ui::PopID();
        ui::EndTabItem();
    }
    ui::EndTabBar();
}
