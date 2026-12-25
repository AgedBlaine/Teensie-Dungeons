#pragma once

inline void bounded(const J &obj,const string &key,int lo,int hi){
    if(!obj.contains(key))return;
    auto &v=obj.at(key);
    require(v.is_number_integer() && v>=lo && v<=hi,"Check "+key+" ("+str(lo)+" to "+str(hi)+")");
}
void checkFloors(){
    auto &floors=dungeon().at("Floors");
    require(floors.is_array() && !floors.empty(),"Add at least one floor");
    require(dungeon().at("ScalingStarts").is_number_integer() && dungeon().at("ScalingStarts")>0,"Invalid health scaling depth");
    auto &monsters=dataSet.at("Monsters");
    for(auto &m:monsters)if(m.contains("Atlas")){
        int atlas=m.at("Atlas");
        require(atlas>=0 && (atlas<36 || sheets::enemies.count(atlas)),"Missing atlas for "+txt(m));
    }
    for(auto &level:floors){
        string name=txt(level),bg=txt(level,"Background");
        require(!name.empty() && has(weatherTypes,txt(level,"Weather")),"Check floor name and weather");
        require(bg!="fire" && !bg.empty() && fs::path(bg).filename()==bg && !sheets::layouts.count(bg) &&
                fs::is_regular_file("data/Art/"+bg+".png"),"Missing floor background for "+name);
        require(level.at("Boss").is_number_integer() && valid(monsters,level.at("Boss")),"Invalid boss for "+name);
        require(level.value("BossSize",179)>=100 && level.value("BossSize",179)<=260,"Check boss size for "+name);
        require(!level.contains("Hover") || level.at("Hover").is_boolean(),"Check boss hover for "+name);
        auto &pool=level.at("Roster");
        require(pool.is_array() && !pool.empty(),"Choose enemies for "+name);
        set<int> seen;
        for(auto &id:pool)
            require(id.is_number_integer() && valid(monsters,id) && seen.insert(id.get<int>()).second,"Invalid or duplicate enemy for "+name);
        seen.erase(level.at("Boss").get<int>());
        require(!seen.empty(),"Choose at least one non-boss enemy for "+name);
    }
}
