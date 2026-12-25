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
    if(hasOperation(t,"Swap Allies")) return "Two "+string(enemy?"Enemies":"Allies");
    if(hasOperation(t,"Swap")) return "Another "+ally;
    if(hasOperation(t,"Switch Ranks")) return enemy?"Two Allies":"Two Enemies";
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
        string to=txt(e,"Target");
        int n=e.value("Amount",0)+extra;
        extra=0;
        string amt=e.value("Dice",false)?string(txt(t,"Rule").find('&')==string::npos?"?":"?+?")+
            (n?(n>0?"+":"")+str(n):""):str(n);
        string who=mixed && to=="Self"?"Self ":"";
        const auto &spec=definition(e);
        bool splash=to=="Others" && spec.contains("Splash");
        string term=txt(spec,splash?"Splash":"Text");
        auto fill=[&](string token,string value){
            size_t pos=0;
            while((pos=term.find(token,pos))!=string::npos){term.replace(pos,token.size(),value);pos+=value.size();}
        };
        if(spec.at("Op")=="Summon"){
            auto &pet=petDef(e.value("Creature",0));
            if(pet.value("Form",false)){
                term=txt(spec,"FormText");
                if(e.value("Duration","")=="Next turn")term+=" until next turn";
            }
            fill("{creature}",txt(pet));
        }
        if(spec.at("Op")=="Give Reroll" && e.value("Count",spec.value("Count",1))!=1)
            term="Give "+str(e.value("Count",spec.value("Count",1)))+" Rerolls";
        if(spec.value("Mode","")=="Adjust"){
            int step=e.value("Step",spec.value("Step",1));
            if(e.contains("Step") || abs(step)!=1)term=string("Refund ")+(step>0?"+":"")+str(step);
        }
        fill("{value}",amt);fill("{self}",who);
        if(spec.contains("Hits"))fill("{hits}",str(e.value("Hits",spec.value("Hits",2))));
        if(spec.at("Op")=="Combo")fill("{bonus}",e.value("BonusKind","Damage"));
        fill("{six}",n==1?"6":"sixes");
        if(e.contains("When") && e.at("When")!="Always")term=txt(e,"When")+" - "+term;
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
            if(txt(effect,"Target")=="Others" && definition(effect).contains("Splash") && !groups.empty())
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
    if(auto rule=passive(g)){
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
    if(auto rule=passive(g))append(passiveDescription(*rule));
    append(bonuses(g));
    if(g.value("Bank",false)) append("Save "+str(dungeon().at("BankGold"))+" gold per battle");
    if(g.value("LargerPack",false)) append("Expand your backpack to 4×4");
    if(g.value("EmptyFlask",false)) append("Sell for "+str(salePrice(g.value("Price",0)))+" gold each");
    return out.empty()?"No effects.":out;
}
string desc(const J &g) {
    auto s = g.value("desc","");
    // Preserve custom descriptions. Resolve the original stock text against current prices.
    if(g.value("Bank",false) && s=="Saves 2 gold per fight.")s="Saves "+str(dungeon().at("BankGold"))+" gold per fight.";
    if(g.value("EmptyFlask",false) && s=="Sell for 1 gold each.")s="Sell for "+str(salePrice(g.at("Price")))+" gold each.";
    if(s=="Gain an empty flask whenever an ally drinks a potion. Sell each for 1 gold."){
        for(const auto &flask:dataSet.at("Gear"))if(flask.value("EmptyFlask",false)){
            s="Gain an empty flask whenever an ally drinks a potion. Sell each for "+str(salePrice(flask.at("Price")))+" gold.";break;
        }
    }
    if(blankCardText(s)) s=generatedDescription(g);
    replace(s.begin(), s.end(), '\n', ' ');
    return s;
}
