#pragma once
inline const VS routeNames={"Minor encounter","Major encounter","Mystery event"};
inline const VS parityNames={"Any","Odd","Even"};
inline const J &routeData(int depth){
    auto &row=floorDef(depth);
    return row.contains("Routes")?row.at("Routes"):dungeon().at("Routes");
}
struct BonusRule{
    int parity,minimum,matching;
    explicit BonusRule(const J &row):parity(indexOf(parityNames,txt(row,"Parity"))),
        minimum(row.at("Minimum")),matching(row.at("Matching")){}
    bool accepts(int face)const{return !parity || (face%2?1:2)==parity;}
    int highlighted(const array<int,7> &seen)const{
        int n=0,all=0,repeated=0;
        for(int v=1;v<=6;v++)if(seen[v] && accepts(v)){
            n+=seen[v];all|=1<<v;
            if(seen[v]>=matching)repeated|=1<<v;
        }
        if(!minimum || n<minimum || !repeated)return 0;
        return minimum>matching?all:repeated;
    }
    string label()const{
        if(!minimum)return "Disabled";
        string name=parity==0?"":parity==1?" odd":" even";
        return str(minimum)+name+" dice"+(matching>1?", "+str(matching)+" matching":"");
    }
};
struct RouteRules{
    array<int,6> faces;
    BonusRule merchant,forge;
    explicit RouteRules(const J &row):faces(row.at("Faces").get<array<int,6>>()),
        merchant(row.at("Merchant")),forge(row.at("Forge")){}
    int kind(int face)const{return faces.at(face-1);}
    string faceLabel(int id)const{
        string s;
        for(int i=1;i<=6;++i)if(kind(i)==id){if(!s.empty())s+=", ";s+=str(i);}
        return s.empty()?"Disabled":s;
    }
};
struct PathBonuses{
    int merchantMask,forgeMask;
    bool merchant,forge;
    PathBonuses(const VI &roll,const RouteRules &rules){
        array<int,7> seen{};
        for(int v:roll)if(v>=1 && v<=6)++seen[v];
        merchantMask=rules.merchant.highlighted(seen);
        forgeMask=rules.forge.highlighted(seen);
        merchant=merchantMask!=0;forge=forgeMask!=0;
    }
    explicit PathBonuses(const VI &roll,int depth=1):PathBonuses(roll,RouteRules(routeData(depth))){}
};
