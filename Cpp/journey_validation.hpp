#pragma once
void checkRoutes(const J &routes){
    auto &faces=routes.at("Faces");
    require(faces.is_array() && faces.size()==6,"Assign all six route faces");
    for(auto &face:faces)require(face.is_number_integer() && face>=0 && face<=2,"Invalid route destination");
    for(auto key:{"Merchant","Forge"}){
        auto &b=routes.at(key);
        require(has(parityNames,txt(b,"Parity")) && b.contains("Minimum") && b.contains("Matching"),"Check bonus route");
        bounded(b,"Minimum",0,6);bounded(b,"Matching",1,6);
        require(b.at("Minimum")==0 || b.at("Matching")<=b.at("Minimum"),"Matching dice cannot exceed minimum dice");
    }
}
void checkJourney(){
    auto &d=dungeon();
    checkRoutes(d.at("Routes"));
    for(auto &level:d.at("Floors"))if(level.contains("Routes"))checkRoutes(level.at("Routes"));
    require(!txt(d,"MysteryText").empty() && d.at("Events").is_array(),"Check mystery event defaults");
    set<string> names;
    for(auto &row:d.at("Events")){
        require(!txt(row).empty() && names.insert(txt(row)).second && !txt(row,"Text").empty(),"Give each event a unique name and description");
        bounded(row,"Floor",0,999);bounded(row,"Weight",1,999);
        require(!row.contains("Once") || row.at("Once").is_boolean(),"Check event repeat setting");
        auto &choices=row.at("Choices");
        require(choices.is_array() && !choices.empty() && choices.size()<=3,"Add one to three event choices");
        for(auto &c:choices){
            require(!txt(c,"Label").empty(),"Name each event choice");
            bounded(c,"Cost",0,999);bounded(c,"Gold",0,999);bounded(c,"Health",-999,999);
            bounded(c,"RequiredHP",0,999);bounded(c,"Fight",0,2);bounded(c,"Stacks",1,99);
            auto status=c.value("Status","");
            require(status.empty() || dataSet.at("Statuses").contains(status),"Unknown event status");
            for(auto key:{"Item","Needs"}){
                bounded(c,key,-1,int(dataSet.at("Gear").size())-1);
                int id=c.value(key,-1);
                require(id!=retiredSword && (id<0 || string(key)=="Needs" || !gear(id).value("EmptyFlask",false)),"Check event item");
            }
        }
    }
}
