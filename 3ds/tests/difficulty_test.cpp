#include "../source/difficulty.h"
#include <cassert>
int main(){assert(difficultyClamp(1,0)==0&&difficultyClamp(2,1)==0&&difficultyClamp(2,2)==2&&difficultyClamp(99,2)==0);
 assert(DIFFICULTY[1].reward==1.5f&&DIFFICULTY[2].reward==2&&DIFFICULTY[2].cap==72);
 assert(DIFFICULTY[0].cap<84&&DIFFICULTY[2].cap+8<84);
}
