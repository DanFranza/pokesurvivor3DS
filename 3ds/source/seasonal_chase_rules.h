#pragma once
#include <cmath>
namespace SeasonalChase {
constexpr int stageCount=6;
struct Stage{const char* id;const char* name;float seconds,reference;int mobs[5],count;bool arena;};
static const Stage stages[stageCount]={
{"pueblo","Pueblo Nevado",85,45,{225,361,613,459,220},5,false},{"lago","Lago Helado",85,95,{363,86,712,220,124},5,false},{"cueva","Cueva de Cristal",85,165,{615,703,698,712,524},5,false},{"fabrica","Fábrica de Juguetes",85,340,{81,599,137,225,436},5,false},{"cumbre","Cumbre de la Ventisca",85,250,{215,582,362,221,87},5,false},{"taller","Taller del Polo Norte",130,800,{225,361,613},3,true}};
enum Result{Running,LifeLost,GameOver,Portal,Victory};
struct State{
 int stage=0,lives=3,loop=0,phase=1;float elapsed=0,sack=0,maxSack=0;float damageWindow=0,lastDamage=-1;bool pending=false,finished=false;
 void begin(){*this={};resetStage();}
 void resetStage(){elapsed=0;phase=1;pending=false;const auto& s=stages[stage];float ref=s.reference*(1+.35f*loop);maxSack=sack=roundf(90*ref*s.seconds/85);damageWindow=ref*7;lastDamage=-1;}
 Result loseLife(){if(finished)return GameOver;if(--lives<=0){lives=0;finished=true;return GameOver;}resetStage();return LifeLost;}
 Result step(float dt,bool allDown,bool escaped){if(finished)return GameOver;if(pending)return Portal;if(allDown||escaped)return loseLife();if(std::isfinite(dt)&&dt>0)elapsed+=dt;return Running;}
 Result hit(float damage){if(finished)return GameOver;if(pending)return Portal;if(!std::isfinite(damage)||damage<=0)return Running;
 float floor=stages[stage].arena&&phase<3?maxSack*(3-phase)/3:0;sack=fmaxf(floor,sack-damage);
 if(stages[stage].arena&&phase<3&&sack<=floor){phase++;return Running;}
 if(sack<=0){if(stages[stage].arena){pending=true;return Victory;}pending=true;return Portal;}return Running;}
 // The original normalizes damage against a seven-second decaying damage window.
 float guard(float damage,bool powered=false){if(!std::isfinite(damage)||damage<=0||finished||pending)return 0;float ref=stages[stage].reference*(1+.35f*loop);if(lastDamage>=0)damageWindow*=expf(-fmaxf(0,elapsed-lastDamage)/7);lastDamage=elapsed;damageWindow+=damage;return fminf(.08f*maxSack,damage*(90*ref/50)/(damageWindow/7+22*ref/50))*(powered?1.35f:1);}
 bool enterPortal(){if(!pending||stage==stageCount-1)return false;stage++;resetStage();return true;}
 bool endless(){if(!pending||stage!=stageCount-1||sack>0)return false;loop++;stage=0;resetStage();return true;}
};
}
