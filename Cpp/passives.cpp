#include "game.hpp"
#include "passive_schema.hpp"
#include "passive_text.hpp"

const J *passive(const J &g){
    if(g.contains("Passive"))return &g.at("Passive");
    if(!g.contains("Trait"))return nullptr;
    const auto &defs=dataSet.at("Passives");
    auto it=defs.find(g.at("Trait").get_ref<const string &>());
    return it==defs.end()?nullptr:&*it;
}
template<class F> static void eachRule(const J &p,F visit){
    if(p.contains("Rules"))for(auto &r:p.at("Rules"))visit(r);
    else visit(p);
}
bool addsFixedDie(const J &g){
    bool found=false;
    if(auto p=passive(g))eachRule(*p,[&](auto &r){
        if(r.at("Effect")=="Fixed die")found=true;
    });
    return found;
}
static void recordPassive(VS *log,string line){
    if(!log)return;
    if(log->size()>=50)log->erase(log->begin());
    log->push_back(move(line));
}
void Game::passiveLogMessage(const string &line){recordPassive(trace(),hero().name()+" / "+line);}
static string passiveSource(const Unit &h,const J &rule){
    string label=h.name();
    for(auto &piece:h.bag)if(auto def=passive(gear(piece.id))){
        bool match=false;
        eachRule(*def,[&](auto &r){if(&r==&rule)match=true;});
        if(match)return label+" / "+txt(gear(piece.id),"name");
    }
    return label;
}
static string useKey(const J &p){
    string t=txt(p,"Trigger");
    return t=="Transform"?t:t+"/"+txt(p,"Effect");
}
static int period(const Game &g,const J &p){
    auto &f=p.at("Frequency");
    return f=="Per battle"?0:f=="Per round"?g.round:f=="Per turn"?g.turn:-1;
}
bool Game::ready(int id,const J &p)const{
    auto &h=u[id];
    if(p.at("Trigger")=="First attack")return !h.relics.fired;
    if(p.at("Trigger")=="Health drops")return !h.relics.rage;
    if(h.relics.uses.empty())return true;
    auto it=h.relics.uses.find(useKey(p));
    return it==h.relics.uses.end() || it->second!=period(*this,p);
}
static bool meets(const Game &g,int id,const J &p){
    auto &c=p.at("Condition");
    return !( (c=="Front rank" && !g.frontmost(id)) || (c=="Rear rank" && g.frontmost(id)) ||
              (c=="Opening round" && g.round>1) || (c=="First purchase" && !g.firstPurchase));
}
// Matching effects do not stack. Resolve before spending the shared use, since
// a failed refund or a missing Decoy recipient must leave the ability ready.
const J *Game::findRule(int id,const string &event,const string &effect,int form,bool firstHit,VS *log)const{
    if(id<0 || id>=4)return nullptr;
    const J *best=nullptr;
    for(auto &piece:u[id].bag)if(auto def=passive(gear(piece.id)))eachRule(*def,[&](auto &p){
        if(p.at("Trigger")!=event || (!effect.empty() && p.at("Effect")!=effect) || p.value("Form",-1)!=form)return;
        if(!meets(*this,id,p)){
            if(log)recordPassive(log,passiveSource(u[id],p)+" / "+event+" skipped, needs "+txt(p,"Condition"));
            return;
        }
        if(!ready(id,p) || (!firstHit && p.at("Frequency")=="Per target")){
            if(log)recordPassive(log,passiveSource(u[id],p)+" / "+event+" already used ("+txt(p,"Frequency")+")");
            return;
        }
        if(!best || p.at("Amount")>best->at("Amount"))best=&p;
    });
    return best;
}
int Game::bonusFor(int id,const string &event,const string &effect,bool firstHit)const{
    auto p=findRule(id,event,effect,-1,firstHit,nullptr);
    return p?p->value("Amount",0):0;
}
int Game::activate(int id,const J &p){
    int n=p.at("Amount"),stamp=period(*this,p);
    if(stamp>=0)u[id].relics.uses[useKey(p)]=stamp;
    if(tracePassives){
        string target=p.value("Target",passiveTargets(txt(p,"Trigger"),txt(p,"Effect")).front());
        recordPassive(trace(),passiveSource(u[id],p)+" / "+txt(p,"Trigger")+" -> "+txt(p,"Effect")+" "+str(n)+
                      (p.value("Source","")=="Summon dice"?" per summon die":"")+" ("+target+")");
    }
    return n;
}
int Game::triggerBonus(int id,const string &event,const string &effect,bool firstHit){
    if(auto p=ruleFor(id,event,effect,-1,firstHit))return activate(id,*p);
    return 0;
}
void Game::grantPassives(int id,const string &trigger){
    auto &h=u[id];
    if(!h.hp)return;
    h.armor+=triggerBonus(id,trigger,"Armor");
    if(int ward=triggerBonus(id,trigger,"Ward"))h.grantWard(id,ward);
    if(int heal=triggerBonus(id,trigger,"Heal"))h.heal(heal);
    h.extra+=triggerBonus(id,trigger,"Reroll");
}
void Unit::charge(const J &p,VS *log){
    auto key=txt(p,"Trigger");
    auto &pool=relics.charges[key];
    pool.rule=p;
    pool.count+=p.value("Amount",1);
    if(int cap=p.at("Capacity"))pool.count=min(cap,pool.count);
    if(log)recordPassive(log,passiveSource(*this,p)+" / "+key+" -> "+str(pool.count)+" stored for "+txt(p,"Activation"));
}
void Game::gainCharge(int id,const string &event){
    if(auto p=ruleFor(id,event,"Charge"))u[id].charge(*p,trace());
}
void Unit::onHit(int before,bool blocked,VS *log){
    if(!blocked && (before==hp || relics.rage))return;
    const J *best=nullptr;
    for(auto &piece:bag)if(auto def=passive(gear(piece.id)))eachRule(*def,[&](auto &p){
        if(blocked && p.at("Trigger")=="Armor block" && (!best || p.at("Amount")>best->at("Amount")))best=&p;
        if(!blocked && p.at("Trigger")=="Health drops"){
            int threshold=maximum*p.value("Threshold",50);
            if(before*100>=threshold && hp*100<threshold){
                relics.rage=p.at("Amount");
                if(log)recordPassive(log,passiveSource(*this,p)+" / Health below "+str(p.at("Threshold"))+"% -> Rage die");
            }
        }
    });
    if(best)charge(*best,log);
}
void Game::spendCharges(bool spell,int &damage,int &strip,int &extra){
    for(auto &[event,pool]:hero().relics.charges){
        auto &p=pool.rule;
        if(!pool.count || (!spell && p.at("Activation")=="Spell hit"))continue;
        if(pool.count<p.at("Required")){
            if(tracePassives)recordPassive(trace(),hero().name()+" / "+event+" needs "+str(p.at("Required"))+" charges");
            continue;
        }
        pool.count-=p.value("Spend",1);
        int n=p.at("Power");
        if(p.at("Reward")=="Damage")damage+=n;
        else if(p.at("Reward")=="Break armor")strip+=n;
        else extra+=n;
        if(tracePassives)recordPassive(trace(),hero().name()+" / "+event+" -> "+txt(p,"Reward")+" "+str(n)+" ("+str(pool.count)+" left)");
    }
}
string Game::passiveTag(int id,const J &obj)const{
    if(id<0 || id>=4)return "";
    auto def=passive(obj);
    if(!def)return "Always active";
    auto &h=u[id];
    string tag;
    eachRule(*def,[&](auto &p){
        string t=txt(p,"Trigger"),e=txt(p,"Effect"),line="Ready";
        if(e=="Charge"){
            int n=h.charges(t);
            line=n>=p.at("Required")?str(n)+" stored, ready":str(n)+" of "+str(p.at("Required"))+" stored";
        }else if(e=="Empty flask" && h.pendingFlasks)line=str(h.pendingFlasks)+" waiting for space";
        else if(e=="Rage die" && h.relics.rage)line="Rage active";
        else if(!ready(id,p))line=p.at("Frequency")=="Per round"?"Used this round":
                                  p.at("Frequency")=="Per turn"?"Used this turn":"Used this battle";
        else if(!meets(*this,id,p))line="Needs "+txt(p,"Condition");
        else if(p.at("Frequency")=="Per round")line="1 use this round";
        else if(p.at("Frequency")=="Per turn")line="1 use this turn";
        else if(p.at("Frequency")=="Per battle")line="1 use this battle";
        if(tag.empty())tag=line;
        else if(tag!=line)tag="Some effects ready";
    });
    return tag;
}
