#pragma once
// Names identify catalog records. Indices only determine storage and stable recovery order.
enum class StatusOp { PreventActions, LowerHighest, EndDamage, MoveDamage, DivideDice,
    GoldenDice, PreventHealing, DieCost, Untargetable, StartingFace, Retaliate, Count };
inline const VS statusOps={"Prevent actions","Lower highest","Turn end damage","Movement damage",
    "Divide dice","Golden dice","Prevent healing","Die cost","Untargetable","Set starting dice","Retaliate"};
inline const VS statusStacking={"Add","Replace","Highest"}, statusRecovery={"Keep","Clear","Decay","Roll"},
    statusExpiry={"None","Turn start","After roll"},statusDisplay={"Counter","Hidden","Badge"};
inline const VS statusLinks={"Apply poison","Transfer poison","Burn all","Quills"};
inline bool scalable(StatusOp op){
    return op==StatusOp::LowerHighest || op==StatusOp::EndDamage || op==StatusOp::MoveDamage ||
           op==StatusOp::GoldenDice || op==StatusOp::Retaliate;
}
inline bool numeric(StatusOp op){
    return scalable(op) || op==StatusOp::StartingFace || op==StatusOp::DivideDice || op==StatusOp::DieCost;
}
struct StatusModifier {int id,value;bool perStack;};
struct StatusSpec {
    int cap,icon,decay;
    unsigned color;
    string stack,recovery,expiry,display;
    bool purgeable,clearBattle,clearForm,clearStart;
};
struct StatusCatalog {
    vector<StatusSpec> entries;
    array<vector<StatusModifier>,int(StatusOp::Count)> modifiers;
    map<string,int> links;
    const auto &forOp(StatusOp op)const{return modifiers[int(op)];}
};
inline StatusCatalog statusCatalog;
inline VS conditions;
inline const J &statusRule(int i){return dataSet.at("Statuses").at(conditions.at(i));}
inline int statusId(const string &name){return dataSet.at("Statuses").at(name).at("Index");}
inline int linkedStatus(const string &name){return statusCatalog.links.at(name);}
void configureStatuses();
string statusHelp(const J &rule,int level=0);
