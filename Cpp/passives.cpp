#include "game.hpp"

const J *passive(const J &g){
    if(g.contains("Passive"))return &g.at("Passive");
    const auto &defs=dataSet.at("Passives");
    auto it=defs.find(g.value("Trait",""));
    return it==defs.end()?nullptr:&*it;
}
string passiveDescription(const J &p){
    string effect=txt(p,"Effect"),condition=txt(p,"Condition"),trigger=txt(p,"Trigger");
    string line="+"+str(p.at("Amount"))+" "+(effect=="Pierce"?"Piercing Damage":effect);
    if(condition=="Front rank")line+=" while in the front rank";
    if(condition=="Rear rank")line+=" while behind the front rank";
    if(condition=="Opening round")line+=" on the first round";
    if(condition=="First purchase")line+=" on the first purchase";
    if(trigger=="Attack")line+=p.at("Frequency")=="Per hit"?" per hit":" once per target per technique";
    if(trigger=="Turn start")line+=" at turn start";
    else if(trigger=="Battle start")line+=" at battle start";
    else if(trigger!="Attack" && trigger!="Initiative" && trigger!="Shopping" && trigger!="Roll"){
        line=trigger+" — "+line;
        if(p.at("Frequency")=="Per round")line+=" once per round";
        if(p.at("Frequency")=="Per turn")line+=" once per turn";
        if(p.at("Frequency")=="Per battle")line+=" once per battle";
    }
    return line;
}
int Game::bonusFor(int id,const string &trigger,const string &effect,bool firstHit)const{
    int amount=0;
    if(id<0 || id>=4)return 0;
    for(auto &piece:u[id].bag){
        auto p=passive(gear(piece.id));
        if(!p || p->at("Trigger")!=trigger || p->at("Effect")!=effect)continue;
        auto &condition=p->at("Condition");
        if((condition=="Front rank" && !frontmost(id)) || (condition=="Rear rank" && frontmost(id)) ||
           (condition=="Opening round" && round>1) || (condition=="First purchase" && !firstPurchase) ||
           (!firstHit && p->at("Frequency")=="Per target"))continue;
        // Identical bonuses previously behaved as a single equipped trait.
        amount=max(amount,p->at("Amount").get<int>());
    }
    return amount;
}
void Game::grantPassives(int id,const string &trigger){
    auto &h=u[id];
    if(!h.hp)return;
    h.armor+=bonusFor(id,trigger,"Armor");
    if(int ward=bonusFor(id,trigger,"Ward"))h.grantWard(id,ward);
    if(int heal=bonusFor(id,trigger,"Heal"))h.heal(heal);
    h.extra+=bonusFor(id,trigger,"Reroll");
}
