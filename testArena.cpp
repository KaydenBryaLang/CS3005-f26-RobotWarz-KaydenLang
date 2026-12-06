#include "Arena.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
int main()
{
srand(time(NULL)); 
Arena arena(20, 20, 5, 0.5, 4, 5, 6);
arena.gameloop();
arena.printState();
}
