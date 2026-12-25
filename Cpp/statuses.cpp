#include "game.hpp"
#include "catalog_api.hpp"

void configureStatuses(){
    const auto &source=dataSet.at("Statuses");
    require(source.is_object() && !source.empty(),"Missing status definitions");
    VS names(source.size());
    StatusCatalog next;
    next.entries.resize(names.size());
    for(auto &[name,d]:source.items()){
        int id=d.at("Index");
        require(!name.empty() && d.at("Index").is_number_integer() && valid(names,id) && names[id].empty(),"Invalid status index for "+name);
        names[id]=name;
        auto &s=next.entries[id];
        s.stack=txt(d,"Stack");s.recovery=txt(d,"Recovery");s.expiry=txt(d,"Expiry");s.display=txt(d,"Display");
        require(has(statusStacking,s.stack) && has(statusRecovery,s.recovery) && has(statusExpiry,s.expiry) &&
            has(statusDisplay,s.display),"Invalid stacking, recovery or display for "+name);
        for(auto key:{"Purgeable","ClearBattle","ClearForm","ClearStart"})
            require(d.at(key).is_boolean(),"Invalid "+string(key)+" on "+name);
        s.purgeable=d.at("Purgeable");s.clearBattle=d.at("ClearBattle");s.clearForm=d.at("ClearForm");s.clearStart=d.at("ClearStart");
        s.cap=d.at("Cap");s.decay=d.value("Decay",1);s.icon=d.at("Icon");
        require(d.at("Cap").is_number_integer() && s.cap>=0 && (s.recovery!="Roll" || (s.cap && s.cap<=6)),
            name+" needs a cap of 1 to 6 for D6 recovery");
        require(s.decay>0 && (!d.contains("Decay") || d.at("Decay").is_number_integer()),"Invalid decay for "+name);
        require(d.at("Icon").is_number_integer() && s.icon>=0 && (s.display=="Badge" || s.icon<8),"Invalid status icon for "+name);
        auto color=txt(d,"Color");
        require(color.size()==6 && color.find_first_not_of("0123456789abcdefABCDEF")==string::npos,"Use six hex digits for "+name);
        s.color=stoul(color,nullptr,16);
        for(auto &link:d.value("Links",VS{}))
            require(has(statusLinks,link) && next.links.emplace(link,id).second,"Invalid or duplicate passive link "+link);
        auto &rules=d.at("Rules");
        require(rules.is_array() && !rules.empty(),"Add a mechanic to "+name);
        set<int> seen;
        for(auto &r:rules){
            int index=indexOf(statusOps,txt(r,"Op"));
            require(index>=0 && seen.insert(index).second,"Unknown or duplicate mechanic for "+name);
            auto op=StatusOp(index);
            int value=r.value("Value",1);
            for(auto &[key,v]:r.items())require(key=="Op" || (key=="Value" && numeric(op)) ||
                (key=="PerStack" && scalable(op) && v.is_boolean()),"Unsupported "+key+" on "+name);
            bool scale=r.value("PerStack",false);
            require(!scale || scalable(op),"Invalid scaling for "+name);
            if(numeric(op)){
                int low=op==StatusOp::DieCost?0:op==StatusOp::DivideDice?2:1;
                int high=op==StatusOp::StartingFace?6:99;
                require(r.at("Value").is_number_integer() && value>=low && value<=high,"Invalid value for "+name);
            }
            if(op==StatusOp::GoldenDice)require(value<=6 && (!scale || (s.cap && s.cap<=10/value)),"Limit extra golden dice to 10");
            next.modifiers[index].push_back({id,value,scale});
        }
    }
    for(auto &link:statusLinks)require(next.links.count(link),"Missing passive link "+link);
    statusCatalog=move(next);conditions=move(names);
}

// Modifiers are indexed once when the catalog changes. No JSON lookups during rolls.
int Unit::power(StatusOp op,bool giftsOnly)const{
    int result=0;
    for(auto &m:statusCatalog.forOp(op)){
        int n=level(m.id);
        if(giftsOnly)n=valid(gifted,m.id)?min(n,gifted[m.id]):0;
        if(n<=0)continue;
        int value=m.value*(m.perStack?n:1);
        if(op==StatusOp::DivideDice || op==StatusOp::StartingFace)result=max(result,value);
        else result+=value;
    }
    return result;
}
void Unit::setStatus(int id,int amount){
    if(status.size()<conditions.size())status.resize(conditions.size());
    int cap=statusCatalog.entries.at(id).cap;
    status.at(id)=max(0,cap?min(cap,amount):amount);
    if(valid(gifted,id))gifted[id]=min(gifted[id],status[id]);
}
void Unit::addStatus(int id,int amount,bool gift){
    auto &s=statusCatalog.entries.at(id);
    int old=level(id);
    int next=s.stack=="Add"?old+amount:s.stack=="Highest"?max(old,amount):amount;
    setStatus(id,s.cap?max(1,next):next);
    if(s.stack=="Replace" && valid(gifted,id))gifted[id]=0;
    if(gift && level(id)>0){
        gifted.resize(conditions.size());
        gifted[id]+=max(0,level(id)-(s.stack=="Replace"?0:old));
    }
}
void Unit::purge(int strength){
    for(int i=0;i<conditions.size();++i)
        if(level(i) && statusCatalog.entries[i].purgeable)setStatus(i,level(i)-max(0,strength));
}
void Unit::expireStatuses(const string &event){
    for(int i=0;i<conditions.size();++i)if(level(i)){
        auto &s=statusCatalog.entries[i];
        if(s.expiry==event || (event=="Battle end" && s.clearBattle) ||
           (event=="Battle start" && s.clearStart) || (event=="Transform" && s.clearForm))setStatus(i,0);
    }
}
void Unit::finish(mt19937 &rng){
    hp=max(0,hp-power(StatusOp::EndDamage));
    // Roll in stable index order. Keep lethal stacks intact for death transfers.
    for(int i=0;i<conditions.size();++i)if(level(i)){
        auto &s=statusCatalog.entries[i];
        if(s.recovery=="Clear" || (s.recovery=="Roll" && Toss(rng()).face>=level(i)))setStatus(i,0);
        else if(s.recovery=="Decay" && hp)setStatus(i,level(i)-s.decay);
    }
}
bool Game::burning(int i)const{
    if(!valid(burnRanks,i))return false;
    for(auto &m:statusCatalog.forOp(StatusOp::DieCost))if(markedDie(i,m.id))return true;
    return false;
}
int Game::dieCost(int i)const{
    if(!valid(burnRanks,i))return 0;
    int cost=0;
    for(auto &m:statusCatalog.forOp(StatusOp::DieCost))if(markedDie(i,m.id))cost+=m.value;
    return cost;
}
string statusHelp(const J &d,int level){
    string out;
    for(auto &r:d.at("Rules")){
        auto op=StatusOp(indexOf(statusOps,txt(r,"Op")));
        int value=r.value("Value",1);
        bool scale=r.value("PerStack",false);
        string n=str(scale && level?value*level:value);
        string per=scale && !level?" per stack":"";
        switch(op){
            case StatusOp::PreventActions:out+="No dice or actions this turn.";break;
            case StatusOp::LowerHighest:out+="Reduce the highest die by "+n+per+" on each roll, minimum 1.";break;
            case StatusOp::EndDamage:out+="Lose "+n+" HP"+per+" at turn end, ignoring defense.";break;
            case StatusOp::MoveDamage:out+="Lose "+n+" HP"+per+" when moved or swapped.";break;
            case StatusOp::DivideDice:out+="Divide starting dice by "+n+", rounded down, before bonuses and locks.";break;
            case StatusOp::GoldenDice:out+="Gain "+n+" golden "+(n=="1"?"die":"dice")+per+" each turn.";break;
            case StatusOp::PreventHealing:out+="Blocks healing, including potions and rest.";break;
            case StatusOp::DieCost:out+=(level?"Mark up to "+str(level)+(level==1?" die.":" dice."):"Mark one die per stack.")+string(" Lose ")+n+" HP per marked die spent.";break;
            case StatusOp::Untargetable:out+="Opponents cannot target or hit you.";break;
            case StatusOp::StartingFace:out+="Starting dice show "+n+". Rerolls work normally.";break;
            case StatusOp::Retaliate:out+="Return "+n+" piercing damage"+per+" on each direct hit, even if blocked.";break;
            default:break;
        }
        out+=" ";
    }
    if(d.at("Recovery")=="Roll")out+="At turn end, roll "+(level?str(level)+"+":string("the stack count or higher"))+" on a D6 to clear. ";
    if(d.at("Recovery")=="Clear")out+="Clears at turn end. ";
    if(d.at("Recovery")=="Decay")out+="Remove "+str(d.value("Decay",1))+(d.value("Decay",1)==1?" stack":" stacks")+" at turn end. ";
    if(d.at("Expiry")=="Turn start")out+="Clears at your next turn start. ";
    if(d.at("Expiry")=="After roll")out+="Clears after the starting roll. ";
    if(d.at("ClearBattle")==true && d.at("Expiry")=="None")out+="Clears after combat. ";
    if(d.at("Stack")=="Add" && d.at("Cap")!=1)out+=d.at("Cap")==0?"Stacks without a limit. ":"Stacks up to "+str(d.at("Cap"))+". ";
    if(d.at("Stack")=="Replace")out+="Replaces previous stacks. ";
    if(d.at("Stack")=="Highest")out+="Keeps the higher amount. ";
    if(d.at("Purgeable")==true)out+="Purge X removes up to X stacks.";
    if(d.at("ClearForm")==true)out+=" Cleared by transformation.";
    return out;
}
