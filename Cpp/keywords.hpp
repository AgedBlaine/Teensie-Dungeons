#pragma once
// The effect ID remains stable when the player changes a caption in Studio.
const map<string,string> glossary={
 {"Stun","No dice or techniques this turn."},
 {"Chilly","Lower the highest rolled die by this amount. Minimum 1. Applies on rerolls too."},
 {"Poison","Lose the stacked amount in HP at turn end. Bypasses armor and cover. Drops by 1 each turn."},
 {"Burn","Each point sets one die on fire. Lose 2 HP per burning die spent on a technique. Ignores Armor, Ward and cover. Clears at turn end."},
 {"Bleed","Lose this much HP when moved or swapped. Bypasses armor and cover."},
 {"Enfeeble","Halve starting dice, rounded down. Apply Empower and locks afterward."},
 {"Empower","Gain extra gold dice each turn until combat ends. Replaces previous Empower. Floating hearts mean an ally granted it."},
 {"Wither","Blocks all healing, including items and camp rest."},
 {"Damage","Cover absorbs damage first. Armor reduces each remaining hit."},
 {"Multi Hit","Deal the listed damage on each hit. Cover and armor apply to each hit separately."},
 {"Pierce","Ignore armor. Summon cover still absorbs damage first."},
 {"Splash","Deal the extra hit to each other eligible opponent, excluding the primary target. Armor applies."},
 {"Break Defense","Strip armor for this battle. Remove Ward first."},
 {"Sneak Attack","Extra damage if already attacked this turn. Blocked hits count."},
 {"Combo","Use this skill's other technique first this turn. For gear, use any technique first."},
 {"Lose Health","Lose health directly, ignoring armor and cover."},
 {"Heal","Restore the full amount up to maximum HP. Wither blocks healing."},
 {"Armor","Reduce each incoming hit by this amount until broken or combat ends. Piercing damage bypasses armor."},
 {"Purge","Reduce every affliction by X. Clear any that reach zero. Does not remove Empower, Shame or locks."},
 {"Decoy","A copy of the protected ally takes damage first. Replaces existing cover. Never attacks. Fades at 0 HP or combat end."},
 {"Summon","Replaces existing cover. Takes hits before armor. Acts on the caster's turn. Leaves at 0 HP or combat end."},
 {"Become","Use the form's health, armor, dice and techniques. Wildshaping ends at the start of your next turn. Use Revert to leave a form early."},
 {"Unlock","Release one locked die. It returns on the next turn's roll."},
 {"Golden Six","Gain a golden die showing 6 for this turn only. It cannot be lent or locked."},
 {"Midas","Spend all remaining dice, including borrowed and partially slotted dice, for gold."},
 {"Lock","Roll one fewer die per lock. Unlock releases one. Camp rest releases all."},
 {"Give Reroll","Reroll all loose dice once. Use now for yourself or next turn for an ally. Expires at turn end."},
 {"Share Skill","Teammates can use this skill with their own dice."},
 {"Push","Move the target back by this many ranks, shifting intervening units forward. Stops at the rear."},
 {"Pull","Move the target forward by this many ranks, shifting intervening units back. Stops at the front."},
 {"Advance","Swap with the unit this many ranks ahead, stopping at the front."},
 {"Retreat","Swap with the unit this many ranks behind, stopping at the rear."},
 {"Swap","Trade positions with another ally. Both can trigger Bleed."},
 {"Swap Allies","Trade the positions of two chosen allies. Both can trigger Bleed."},
 {"Refund and Reroll","Reroll each unlocked die you spent. Use it again this turn."},
 {"Give","Lend these values to another ally next turn. Dice return after that turn."},
 {"Reroll and Give","Reroll the dice. Lend the new values to another ally next turn. Dice return after that turn."},
 {"Rage die","An extra die from Rage Belt.\nRoll it each turn until combat ends."},
 {"Borrowed die","Use this heart like a die this turn. You cannot lock or lend it. It returns automatically."},
 {"Increment Refund","Return each unlocked die used with its value increased by 1, up to 6."},
 {"Decrement Refund","Return each unlocked die used with its value decreased by 1, down to 1."},
 {"Flip Refund","Turn the die to its opposite face and return it. A 1 becomes 6, a 2 becomes 5, and a 3 becomes 4."},
 {"Mirror Refund","Copy the spent value onto your lowest loose die if it improves it. Return the original die too."},
 {"Quills","Retaliate against each hit, even if blocked. Bypasses Armor and Ward. Expires at the start of your next turn."},
 {"Ward","Reduces each hit alongside Armor. Each grant expires when its caster starts their next turn or falls. Break Armor strips Ward first. Piercing damage bypasses both."},
 {"Shame","All dice start at 1 on the next turn. Clears after that roll. Rerolls work normally."},
 {"Hide","Opponents cannot target or hit you until your next turn starts."},
 {"Switch Ranks","Swap the target with a random living teammate. Both can trigger Bleed."},
 {"Revert","Leave the form and restore your previous health, maximum health and armor."},
 {"Gold","Add coins to the user's backpack, up to 30 per stack."}
};
string keywordHelp(const string &k,int level=0){
    auto it=glossary.find(k);
    if(it==glossary.end()) return {};
    string s=it->second;
    if(k=="Burn" && level>0) s="Up to "+str(level)+(level==1?" die burns.":" dice burn.")+s.substr(s.find('.' )+1);
    if(has(conditions,k) && k!="Empower"){
        if(k!="Poison" && k!="Burn")
            s+=" Roll a D6 at turn end. Clear on "+(level?str(level)+"+":string("the status number or higher"))+".";
        s+=" Purge X reduces it by X.";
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
