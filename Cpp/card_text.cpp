#include "game.hpp"
#include "card_text.hpp"
string bonuses(const J &g) {
    string out;
    for (int i = 0; i < bonusKeys.size(); ++i) {
        int n = g.value(bonusKeys[i], 0);
        if (n)
            out += string(out.empty() ? "" : ", ") + (n > 0 ? "+" : "") + str(n) + " " +
                   (abs(n)!=1 ? bonusNames[i] : i==1 ? "Die per turn" : i==3 ? "Reroll per turn" : i==4 ? "Path die" : bonusNames[i]);
    }
    return out;
}
bool blankCardText(const string &s) {
    return s.find_first_not_of(" \t\r\n\f\v")==string::npos;
}
string desc(const J &g);
string targetLine(const J &t,bool enemy){
    bool self=false, single=false, team=false, group=false, others=false;
    for(auto &e:t.at("Effects")){
        auto dest=txt(e,"Target");
        self|=dest=="Self"; single|=dest=="Target";
        team|=dest=="Allies"; group|=dest=="Enemies"; others|=dest=="Others";
    }
    string range=t.value("Melee",false)?"Frontline ":t.value("LongRange",false)?"Backline ":"";
    string foe=enemy?"Ally":"Enemy", ally=enemy?"Enemy":"Ally";
    string foes=enemy?"ALL allies":"ALL enemies", allies=enemy?"ALL enemies":"ALL allies";
    if(givesDie(t)) return "Any Ally";
    if(hasEffect(t,"Swap Allies")) return "Two "+string(enemy?"Enemies":"Allies");
    if(hasEffect(t,"Swap")) return "Another "+ally;
    if(hasEffect(t,"Switch Ranks")) return enemy?"Two Allies":"Two Enemies";
    string label;
    if(single) label=friendly(t)?"Any "+ally:(range.empty()?"Any ":range)+foe;
    if(team) label+=(label.empty()?"":", ")+allies;
    if(group) label+=(label.empty()?"":", ")+(range.empty()?foes:"All "+range.substr(0,range.size()-1));
    if(label.empty() && others) label=enemy?"Other allies":"Other enemies";
    if(label.empty() && self) label="Self";
    return label;
}
string info(J &t,int extra){
    string result=t.value("Caption","");
    if(!blankCardText(result)){
        for(size_t p;(p=result.find("{die}"))!=string::npos;) result.replace(p,5,"?");
        return result;
    }
    result.clear();
    bool mixed=false;
    for(auto &e:t["Effects"]) mixed|=e["Target"]!="Self";
    for(auto &e:t["Effects"]){
        string k=txt(e,"Kind"),to=txt(e,"Target");
        int n=e.value("Amount",0)+extra;
        extra=0;
        string amt=e.value("Dice",false)?string(txt(t,"Rule").find('&')==string::npos?"?":"?+?")+
            (n?(n>0?"+":"")+str(n):""):str(n);
        string who=mixed && to=="Self"?"Self ":"";
        string term=amt+" "+who+(k=="Heal"?"Healing":k);
        bool splash=k=="Damage" && to=="Others";
        if(splash) term="+"+amt+" Splash";
        else if(k=="Break Defense") term="Break "+amt+" "+who+"Armor";
        else if(k=="Multi Hit") term=amt+" Damage "+str(e.value("Hits",2))+" Times";
        else if(k=="Pierce") term=amt+" Piercing Damage";
        else if(has(conditions,k)) term=k+" "+amt;
        else if(k=="Lose Health") term="Lose "+amt+" Health";
        else if(k=="Gold") term="+"+amt+" Gold";
        else if(k=="Golden Six") term="Gain "+amt+" golden "+(n==1?"6":"sixes")+" this turn";
        else if(k=="Midas") term="Spend all remaining dice for "+amt+" gold each";
        else if(k=="Sneak Attack") term="+"+amt+" Sneak Attack";
        else if(k=="Combo") term="+"+amt+" Combo "+e.value("BonusKind","Damage");
        else if(k=="Summon"){
            auto &pet=petDef(e.value("Creature",0));
            term=(pet.value("Form",false)?"Become ":"Summon ")+txt(pet);
        }
        else if(k=="Push" || k=="Pull" || k=="Purge" || k=="Advance" || k=="Retreat") term=k+" "+amt;
        else if(k=="Shame") term="Roll Only 1s Next Turn";
        else if(k=="Hide") term="Vanish Until Next Turn";
        else if(k=="Switch Ranks") term="Switch Positions";
        else if(k=="Revert") term="Return to Normal";
        else if(k=="Unlock") term="Unlock Die";
        else if(k=="Refund and Reroll" || k=="Give" || k=="Reroll and Give" || k=="Give Reroll" || k=="Share Skill" || k.starts_with("Swap")) term=k;
        else if(k.ends_with(" Refund")) term=k.substr(0,k.size()-7)+" & Refund";
        if(!result.empty())result+=splash?" ":", ";
        result+=term;
    }
    return result;
}
vector<J> effectGroups(const J &t,bool enemy){
    // Keep splash attached to the main hit. Each other destination gets a column.
    if(blankCardText(t.value("Caption","")) && t.at("Effects").size()>1){
        VS labels;
        vector<J> groups;
        for(auto &effect:t["Effects"]){
            J part=t;
            part["Effects"]=J::array({effect});
            string label=targetLine(part,enemy);
            if(txt(effect,"Target")=="Others" && txt(effect,"Kind")=="Damage" && !groups.empty())
                label=labels.front();
            int i=indexOf(labels,label);
            if(i<0){labels.push_back(label);groups.push_back(part);}
            else groups[i]["Effects"].push_back(effect);
        }
        return groups;
    }
    return {};
}
string skillPassive(const J &g){
    string s=bonuses(g);
    if(auto rule=passive(g);rule && (g.contains("Passive") || g.value("Trait","")=="Front Pierce")){
        if(!s.empty())s+=", ";
        s+=passiveDescription(*rule);
    }
    return s;
}
// A blank override stays blank in the catalog so later edits update the card.
string generatedDescription(const J &g) {
    string out;
    auto append=[&](string line){
        if(blankCardText(line)) return;
        if(!out.empty()) out+=" ";
        out+=line;
        if(out.back()!='.' && out.back()!='!' && out.back()!='?') out+=".";
    };
    auto describe=[&](J t){
        if(t.at("Effects").empty()) return;
        auto groups=effectGroups(t,false);
        if(groups.empty()) groups.push_back(t);
        for(auto &part:groups){
            string effect=info(part);
            for(size_t p;(p=effect.find('?'))!=string::npos;) effect.replace(p,1,"Die");
            append(targetLine(part)+": "+effect);
        }
    };
    if(!g.at("Use").empty())
        describe(J{{"Effects",g.at("Use")},{"Friendly",consumableSide(g.at("Use"))==1},
                   {"LongRange",g.value("LongRange",false)},{"Melee",g.value("Melee",false)}});
    if(!g.at("Skill").is_null()) describe(g.at("Skill"));
    string trait=g.value("Trait","");
    if(auto rule=passive(g))append(passiveDescription(*rule));
    else if(!trait.empty()) for(auto &entry:defaults.at("Gear"))
        if(entry.value("Trait","")==trait){append(txt(entry,"desc"));break;}
    append(bonuses(g));
    if(g.value("Bank",false)) append("Save 2 gold per battle");
    if(g.value("LargerPack",false)) append("Expand your backpack to 4×4");
    if(g.value("EmptyFlask",false)) append("Sell for "+str(g.value("Price",0)/2)+" gold each");
    return out.empty()?"No effects.":out;
}
string desc(const J &g) {
    auto s = g.value("desc","");
    if(blankCardText(s)) s=generatedDescription(g);
    replace(s.begin(), s.end(), '\n', ' ');
    return s;
}
