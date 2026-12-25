#pragma once
void require(bool,string);
void migrateGearArmor(J &);
void removeLongsword(J &);
void wardRevision(J &);
void duplicateStatus(const string &,const string &);
void migrateStatuses(J &);
void migrateTechniqueRules(J &);
void migrateFloors(J &);
bool needsRetirement(const J &,int,int);
J readFile(fs::path);
// Retire only the audited starting pairs. Preserve local trigger edits and
// let designers explicitly add these items back after the migration.
inline const vector<pair<int,int>> retiredStarts={{9,36},{11,38},{12,39},{21,34},
                                           {24,5},{25,5},{25,4},{28,4},{29,4}};
