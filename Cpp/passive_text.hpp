#pragma once
// Used by both the Studio preview and cards with a blank description.
string passiveDescription(const J &p){
    if(p.contains("Rules")){
        string out;
        auto &rules=p.at("Rules");
        if(all_of(rules.begin(),rules.end(),[](auto &r){return r.at("Trigger")=="Transform" && r.at("Condition")=="Always";})){
            for(auto &r:rules){
                if(!out.empty())out+=", ";
                out+=txt(petDef(r.at("Form")))+" +"+str(r.at("Amount"))+" "+txt(r,"Effect");
            }
            return "First form each battle gives "+out;
        }
        for(auto &r:rules){
            if(!out.empty())out+=". ";
            out+=passiveDescription(r);
        }
        return out;
    }
    string t=txt(p,"Trigger"),e=txt(p,"Effect"),c=txt(p,"Condition"),f=txt(p,"Frequency"),n=str(p.at("Amount"));
    string target=p.value("Target",passiveTargets(t,e).front());
    string line="+"+n+" "+(e=="Pierce"?"Piercing Damage":e);
    if(t=="Attack")line+=f=="Per hit"?" per hit":" once per target per technique";
    else if(t=="Turn start")line+=" at turn start";
    else if(t=="Battle start")line+=" at battle start";
    else if(t=="Initiative")line+=" on initiative rolls";
    else if(t=="Shopping")line="Pay "+n+" less gold, minimum 1";
    else if(e=="Fixed die")line="Roll one extra die showing "+n;
    else if(e=="Golden die")line="Gain "+n+" golden "+(n=="1"?"die":"dice")+" at turn start";
    else if(e=="Bypass defense")line="Your first attack each battle ignores Armor and Ward";
    else if(e=="Rage die")line="When a hit drops you below "+str(p.at("Threshold"))+"% HP, gain a Rage die for this battle";
    else if(e=="Reroll dice")line="Automatically reroll once if all starting dice are "+string(c=="All odd"?"odd":"even");
    else if(e=="Charge"){
        int cap=p.at("Capacity");
        line=t=="Armor block"?"Fully block a hit with Armor":t=="Advance"?"Move forward":"Use an HP-cost technique";
        line+=" to store "+n+(n=="1"?" charge":" charges");
        if(cap)line+=" (max "+str(cap)+")";
        if(p.at("Reset")=="Turn")line+=" this turn";
        string hit=p.at("Activation")=="Hit"?"hit":"spell hit",power=str(p.at("Power"));
        if(cap==1)line+=". Your next "+hit;
        else {
            if(p.at("Required")!=p.at("Spend"))line+=". At "+str(p.at("Required"))+" or more, your next "+hit;
            else line+=". Your next "+hit;
            line+=" spends "+str(p.at("Spend"))+" and";
        }
        line+=p.at("Reward")=="Break armor"?" breaks "+power+" Armor before damage":
              p.at("Reward")=="Piercing hit"?" adds a separate "+power+" piercing hit":" deals +"+power+" damage";
    }
    else if(e=="Refund die")line=(t=="Spend doubles"?string("Spend doubles"):string("Break the last Armor"))+
        " to refund the "+(target=="First spent"?"first":"lowest")+" spent die as a "+n;
    else if(e=="Decoy")line="Spend doubles to give "+string(target=="Wearer"?"yourself":"the lowest HP uncovered ally")+" a "+n+" HP Decoy";
    else if(e=="Act immediately")line="A newly deployed summon acts immediately";
    else if(e=="Empty flask")line="Gain "+n+" empty flask"+(n=="1"?"":"s")+" when anyone in the party drinks a potion";
    else if(e=="Set dice")line="Lock a die to set all loose dice to "+n;
    else if(t=="Transform")line="If your first form is "+txt(petDef(p.at("Form")))+", gain "+n+" "+e;
    else if(t=="Summon falls")line="When your summon falls, "+string(target=="Wearer"?"gain ":"the protected ally gains ")+
        (p.at("Source")=="Summon dice"?n+" Ward per summon die":n+" Ward");
    else if(e=="Burn all")line="Lock a die to inflict Burn "+n+" on all enemies";
    else if(e=="Transfer poison")line="When a poisoned enemy falls, transfer up to "+n+" Poison to a random living enemy";
    else if(t=="Swap allies")line="Swapping allies gives both "+n+" "+e;
    else if(t=="Ally spends loan")line="An ally spending your shared die gains "+n+" Ward";
    else if(t=="Unlock die" || t=="Purge ally")line=t+" to grant that ally "+n+" "+e;
    else if(t=="Push or pull")line="Push or pull an enemy to break "+n+" Armor";
    else if(t=="Apply poison")line="Inflict "+n+" extra Poison when applying Poison";
    else if(techRules().at("PassiveEvents").contains(t))line="Use a "+t+" technique to gain "+n+" "+e;
    else if(t=="Spend a six")line="Spend a 6 to gain "+n+" Ward";
    else if(t=="Flip refund")line="Flip Refund grants "+n+" reroll"+(n=="1"?"":"s");
    else if(t=="Pull closer")line="Pull an enemy closer to gain "+n+" Ward";
    else if(t=="Pull to front")line="Pull an enemy into the front rank to gain "+n+" gold";
    else line=t+" - "+line;
    if(c=="Front rank")line+=" while in the front rank";
    if(c=="Rear rank")line+=" behind the front rank";
    if(c=="Opening round")line+=" on the first round";
    if(c=="First purchase")line+=" on the first purchase";
    if(f=="Per round")line+=", once per round";
    if(f=="Per turn" && t!="Turn start")line+=", once per turn";
    if(f=="Per battle" && t!="Battle start" && t!="First attack" && t!="Health drops")line+=", once per battle";
    return line;
}
