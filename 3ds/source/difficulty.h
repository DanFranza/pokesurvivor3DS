#pragma once
struct DifficultyDef{const char* name;float hp,damage,boss,reward;int cap;};
static const DifficultyDef DIFFICULTY[3]={
 {"Normal",.9f,.85f,.85f,1,64},
 {"Difícil",1.4f,1.25f,1.4f,1.5f,64},
 {"Pesadilla",2.2f,1.65f,2.2f,2,72}
};
inline int difficultyClamp(int selected,int unlocked){return selected>=0&&selected<3&&selected<=unlocked?selected:0;}
