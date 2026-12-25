#pragma once
// The effect ID remains stable when the player changes a caption in Studio.
string keywordHelp(const string &k,int level=0){
    const auto &glossary=dataSet.at("Glossary");
    auto it=glossary.find(k);
    if(it==glossary.end()) return {};
    string s=*it;
    if(k=="Burn" && level>0) s="Up to "+str(level)+(level==1?" die burns.":" dice burn.")+s.substr(s.find('.' )+1);
    if(auto pos=s.find("{cost}");pos!=string::npos)s.replace(pos,6,str(burnDamage()));
    if(auto pos=s.find("{decay}");pos!=string::npos)s.replace(pos,7,str(statusRule(2).value("Decay",1)));
    if(has(conditions,k)){
        auto &rule=statusRule(indexOf(conditions,k));
        if(rule.at("Recovery")=="Roll")
            s+=" Roll a D6 at turn end. Clear on "+(level?str(level)+"+":string("the status number or higher"))+".";
        if(rule.at("Purgeable"))s+=" Purge X reduces it by X.";
    }
    for(size_t p=0;(p=s.find(". ",p))!=string::npos;p+=2) s[p+1]='\n';
    return s;
}
void keywordTip(const VS &keys,int level=0){
    if(keys.empty() || !ui::GetCurrentContext()) return;
    auto *fg=ui::GetForegroundDrawList();
    auto *font=ui::GetFont();
    constexpr float width=362, size=18;
    float height=8;
    VS bodies;
    for(auto &key:keys){
        bodies.push_back(keywordHelp(key,level));
        height+=36+font->CalcTextSizeA(size,10000,width,bodies.back().c_str()).y;
    }
    float x=clamp(mouse.x-width*.5f-14,8.f,1404.f-width);
    float y=mouse.y>height+55 ? mouse.y-height-48 : mouse.y+48;
    if(y+height>894){
        x=mouse.x<720?mouse.x+125:mouse.x-width-153;
        y=max(6.f,894-height);
    }
    fg->AddRectFilled({x,y},{x+width+28,y+height},rgb(0x211c30,251),12);
    fg->AddRect({x,y},{x+width+28,y+height},gold,12,0,2);
    y+=9;
    for(int i=0;i<keys.size();++i){
        string name=keys[i];
        if(name=="Pierce") name="Piercing Damage";
        if(name=="Heal") name="Healing";
        if(name=="Break Defense") name="Break Armor";
        if(level) name+=" "+str(level);
        fg->AddText(title,21,{x+14,y},gold,name.c_str());
        y+=24;
        fg->AddText(font,size,{x+14,y},cream,bodies[i].c_str(),nullptr,width);
        y+=12+font->CalcTextSizeA(size,10000,width,bodies[i].c_str()).y;
    }
}
