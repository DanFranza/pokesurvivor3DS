#pragma once
namespace ItemRules {
constexpr int count=24;
constexpr int item(int index){return index<0||index>=count?-1:index<11?index:index+2;}
constexpr int index(int item){return item<0||item>=26||item==11||item==12?-1:item<11?item:item-2;}
constexpr bool purchasable(int id){return index(id)>=0&&id!=6&&id!=22;}
}
