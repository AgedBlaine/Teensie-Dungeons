#pragma once
inline const VS bonusKeys = {"Health", "Dice", "Armor", "Rerolls", "PathDice"};
inline const VS bonusNames = {"Max HP", "Dice per turn", "Armor", "Rerolls per turn", "Path dice"};
string bonuses(const J &);
bool blankCardText(const string &);
string targetLine(const J &,bool=false);
string info(J &,int=0);
vector<J> effectGroups(const J &,bool);
string skillPassive(const J &);
string generatedDescription(const J &);
string desc(const J &);
