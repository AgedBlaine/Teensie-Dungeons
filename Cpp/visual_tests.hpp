#pragma once
void visualTests(const string &modeArg){
    ofstream log("../quick.log");
    if(modeArg=="--verify-studio-ui"){
        view=Home;studio=true;mode=Catalog;
        for(string group:{"Gear","Dungeon","Skills","Statuses","Monsters","Summons"}){
            section=group;record=group=="Gear"?6:group=="Skills"?19:group=="Statuses"?2:0;editingObject=nullptr;
            frame();
            auto tabs=deskUI::pages(draftObject);
            for(int i=0;i<tabs.size();i++){
                deskUI::session.tab=i;
                frame();frame();
                saveTestFrame(("studio-"+group+"-"+str(i)+".png").c_str());
                if(group=="Dungeon" && tabs[i]=="Events"){
                    auto prior=draftObject;
                    draftObject["Events"]=J::array({J{{"Name","The silent shrine"},{"Text","A carved bowl rests on the altar."},
                        {"Choices",J::array({J{{"Label","Make an offering"},{"Cost",3},{"Health",2}}})}}});
                    frame();frame();saveTestFrame("studio-event-example.png");
                    draftObject=prior;
                }
                if(group=="Gear" && tabs[i]=="Passives"){
                    auto prior=draftObject;
                    for(bool down:{false,true,false}){beginUI({374,295},down);studioUI();endUI();}
                    require(draftObject.contains("Passive"),"Enable custom passive");
                    frame();saveTestFrame("passive-builder.png");
                    auto custom=draftObject;
                    auto click=[&](float x){for(bool down:{false,true,false}){beginUI({x,380},down);studioUI();endUI();}};
                    click(888);
                    require(draftObject.at("Passive").at("Rules").size()==2,"Add linked rule");
                    frame();click(960);
                    require(draftObject==custom,"Remove linked rule");
                    deskUI::session.restore(draftObject,false);
                    deskUI::session.restore(draftObject,false);
                    deskUI::session.restore(draftObject,false);
                    require(draftObject==prior,"Undo custom passive");
                    for(string key:{"Prism","Wildflower"}){
                        draftObject=custom;draftObject["Passive"]=dataSet.at("Passives").at(key);
                        frame();frame();saveTestFrame(("passive-"+key+".png").c_str());
                    }
                    draftObject=prior;
                }
            }
            require(!deskUI::dirty(),"Studio navigation changed "+group);
            log<<"PASS "<<group<<" editor"<<endl;
        }
        studio=false;mode=None;game=Game{};game.begin(18);game.phase=Mystery;
        game.mystery={{"Name","The silent shrine"},{"Text","A carved bowl rests on the altar. A blue flame flickers inside it."},
            {"Choices",J::array({J{{"Label","Make an offering"},{"Cost",3},{"Health",2}},
                J{{"Label","Take the coins"},{"Gold",8},{"Status","Chilly"},{"Stacks",2}},
                J{{"Label","Challenge the guardian"},{"Fight",2}}})}};
        beginUI();event();endUI();
        saveTestFrame("mystery-choices.png");
    }else{
        for(int f=1;f<=floorCount();++f){
            lab::depth=f;lab::kind=2;lab::start();
            game.act({RollTurn});
            beginUI();stage();desk();endUI();
            saveTestFrame(("floor-"+str(f)+".png").c_str());
            log<<"PASS floor "<<f<<endl;
        }
    }
    log<<"OK"<<endl;
}

void captureOne(string kind,int id){
    if(kind=="floor"){
        require(id>=1 && id<=floorCount(),"Invalid floor");
        lab::depth=id;lab::kind=2;lab::start();game.act({RollTurn});
        beginUI();stage();desk();endUI();
    }else{
        bool hero=kind=="hero";
        require((hero || kind=="enemy") && valid(dataSet.at(hero?"Classes":"Monsters"),id),"Invalid actor");
        beginUI();box(viewportBounds(),rgb(0x171426));
        text(txt(hero?cls(id):monster(id)),720,159,44,gold);
        for(int i=0;i<3;++i){
            float x=300+420*i;
            if(hero){portrait(id,x,405,300,0,1,0xffffffff,false,HeroPose(i));portrait(id,x,632,50,0,1,0xffffffff,true,HeroPose(i));}
            else {Unit h;h.kind=id;inactiveSprite=i==2;actorArt(h,x,405,i==0?300:i==1?179:50);inactiveSprite=false;}
        }
        endUI();
    }
    saveTestFrame(("preview-"+kind+"-"+str(id)+".png").c_str());
}
