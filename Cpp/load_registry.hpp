#pragma once
void loadRegistry(){
    J manifest=J::parse(ifstream("data/art-registry.json"));
    for(auto &entry:manifest.at("Sheets")){
        string name=entry.at("Name");
        int cols=entry.at("Columns"),rows=entry.at("Rows");
        if(cols<1 || rows<1 || cols>64 || rows>64 || name.empty() || layouts.count(name) ||
           fs::path(name).filename()!=name || !fs::is_regular_file("data/Art/"+name+".png"))
            throw runtime_error("Invalid sprite sheet "+name);
        layouts[name]={cols,rows,true};
    }
    auto pose=[](const J &v){
        art::Pose a{v.at(0),v.at(1),v.size()>2?v.at(2).get<int>():100};
        auto it=layouts.find(a.sheet);
        if(it==layouts.end() || !fs::is_regular_file("data/Art/"+a.sheet+".png") ||
           a.cell<0 || a.cell>=it->second.cols*it->second.rows || a.scale<20 || a.scale>300)
            throw runtime_error("Invalid sprite "+v.dump());
        return a;
    };
    art::Registry next;
    for(auto &h:manifest.at("Heroes")){
        int hue=indexOf(art::hues,txt(h,"Hue"));
        if(hue<0 || hue>6)throw runtime_error("Unknown die hue for "+txt(h));
        next.heroes.push_back({txt(h),pose(h.at("Neutral")),pose(h.at("Attacking")),pose(h.at("Damaged")),hue});
    }
    for(auto &v:manifest.at("Icons")){
        if(next.icons.size()==28)next.icons.push_back({});
        else next.icons.push_back(pose(v));
    }
    next.techniques=manifest.at("Techniques").get<map<string,int>>();
    next.effects=manifest.at("EffectIcons").get<map<string,int>>();
    for(auto table:{&next.techniques,&next.effects})for(auto &[name,id]:*table)
        if(id< -16 || id>=int(next.icons.size()))throw runtime_error("Unknown technique icon for "+name);
    art::current=move(next);
    heroSpriteCount=int(art::current.heroes.size());
}
