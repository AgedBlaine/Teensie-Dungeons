#include "game.hpp"

void Game::enterMystery(){
    phase=Mystery;
    mystery=nullptr;
    vector<const J*> pool;
    int total=0;
    for(auto &row:dungeon().at("Events")){
        if(row.value("Floor",0) && row.at("Floor")!=floor)continue;
        if(row.value("Once",false) && visitedEvents.count(txt(row)))continue;
        pool.push_back(&row);
        total+=row.value("Weight",1);
    }
    // An empty event pool keeps the original encounter and consumes no random numbers.
    if(!total)return;
    int draw=uniform_int_distribution<int>(0,total-1)(rng);
    for(auto row:pool){
        draw-=row->value("Weight",1);
        if(draw>=0)continue;
        mystery=*row;
        if(row->value("Once",false))visitedEvents.insert(txt(*row));
        return;
    }
}

// The same transaction powers availability previews and host-authorized Next commands.
// Validate every cost and reward on a copy so a full pack can never eat a payment.
bool Game::resolveChoice(int index,bool commit){
    if(phase!=Mystery || mystery.is_null() || !valid(mystery.at("Choices"),index))return false;
    auto &c=mystery.at("Choices")[index];
    int needs=c.value("Needs",-1),cost=c.value("Cost",0),item=c.value("Item",-1);
    if(needs>=0 && none_of(party.begin(),party.end(),[&](int id){return u[id].item(needs)>=0;}))return false;
    auto next=u;
    for(int id:party){
        auto &h=next[id];
        if(h.hp && h.hp<c.value("RequiredHP",0))return false;
        int paid=min(h.funds(),cost);
        if(paid && !h.money(-paid))return false;
        cost-=paid;
    }
    if(cost)return false;
    if(item>=0){
        bool placed=false;
        for(int id:party)if(auto slot=next[id].fit(item)){
            next[id].bag.push_back(*slot);
            next[id].refresh();placed=true;break;
        }
        if(!placed)return false;
    }
    int gold=c.value("Gold",0);
    for(int id:party){
        auto &h=next[id];
        if(gold){
            // Gold occupies single cells. Fill partial stacks and open cells only.
            int room=h.size()*h.size()*goldStackLimit();
            for(auto &p:h.bag)if(!p.worn())
                room-=coin(p.id)?p.stored:p.w()*p.h()*goldStackLimit();
            int amount=min(gold,max(room,0));
            if(amount && !h.money(amount))return false;
            gold-=amount;
        }
        int hp=c.value("Health",0);
        if(hp>0)h.heal(hp);
        if(hp<0 && h.hp)h.hp=max(1,h.hp+hp);
        auto status=c.value("Status","");
        if(h.hp && !status.empty())h.addStatus(statusId(status),c.value("Stacks",1));
    }
    if(gold)return false;
    if(!commit)return true;
    u=move(next);
    int fight=c.value("Fight",0);
    if(fight)battle(fight==2);else advance();
    return true;
}

string Game::choiceSummary(const J &c)const{
    string line;
    auto add=[&](string s){if(!line.empty())line+="   /   ";line+=s;};
    if(int v=c.value("Cost",0))add("Pay "+str(v)+" gold");
    if(int v=c.value("RequiredHP",0))add("Need "+str(v)+" HP each");
    if(int v=c.value("Needs",-1);v>=0)add("Need "+txt(gear(v),"name"));
    if(int v=c.value("Gold",0))add("Gain "+str(v)+" gold");
    if(int v=c.value("Item",-1);v>=0)add("Gain "+txt(gear(v),"name"));
    if(int v=c.value("Health",0))add((v>0?"Heal ":"Lose ")+str(abs(v))+" HP each");
    if(auto name=c.value("Status","");!name.empty())add(name+" "+str(c.value("Stacks",1))+" each");
    if(int v=c.value("Fight",0))add(routeNames[v-1]);
    return line;
}
