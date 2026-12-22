#pragma once
#include <stdint.h>
// Local implementation of the official advent preview table (December 2026).
// Online awards remain authoritative on the web server and are not submitted here.
namespace RewardBoxes {
inline int balance(int value,int amount){int64_t n=int64_t(value)+amount;return n>INT32_MAX?INT32_MAX:n<0?0:int(n);}
enum Kind { Coins, Tickets, Packs, Pokemon, Frame };
struct Prize { Kind kind; int amount, dex; bool shiny; };
inline int drop(unsigned roll) {
    static const int weights[5]={84,60,42,21,14}; // 1/5, 1/7, 1/10, 1/20, 1/30
    int n=roll%420;
    for(int r=0;r<5;r++){n-=weights[r];if(n<0)return r;}
    return -1;
}
inline int upgrade(int rarity,unsigned roll) {
    int r=rarity+(roll%100<2?2:roll%100<14?1:0);
    return r>4?4:r;
}
inline Prize prize(int rarity,unsigned roll,unsigned pick) {
    static const int mons[5][6]={{361,363,613,500037,0,0},{225,459,996,0,0,0},
        {478,215,873,0,0,0},{471,131,500038,0,0,0},{144,378,646,896,998,1002}};
    static const int counts[5]={4,3,3,3,6},coins[5]={2500,5000,7500,20000,35000};
    static const int tickets[4]={5,15,25,35},packs[5]={1,1,2,3,5};
    unsigned n=roll%100;
    if(rarity==4){if(n<40)return {Packs,5,0,false};if(n<80)return {Coins,35000,0,false};return {Pokemon,1,mons[4][pick%6],true};}
    if(n<20)return {Tickets,tickets[rarity],0,false};
    if(n<40)return {Packs,packs[rarity],0,false};
    if(n<80)return {Coins,coins[rarity],0,false};
    if(rarity==3&&n>=90)return {Frame,1,0,false};
    return {Pokemon,1,mons[rarity][pick%counts[rarity]],false};
}
inline bool skin(int rarity,unsigned roll){static const int chances[5]={2,4,8,15,100};return int(roll%100)<chances[rarity];}
static const int species[7]={393,471,234,730,428,357,143};
static const char* const names[7]={"Piplup con gorro","Glaceon navideño","Stantler navideño","Primarina Rodolfo","Lopunny Mrs. Claus","Tropius celestial","Snorlax Papá Noel"};
inline int sprite(int i){return i==6?4634:4635+i;}
static const char* const boxNames[5]={"Caja común","Caja poco común","Caja rara","Caja épica","Caja legendaria"};
}
