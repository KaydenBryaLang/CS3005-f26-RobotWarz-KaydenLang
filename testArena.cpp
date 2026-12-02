#include "Arena.h"

int main()
{
Arena arena(20, 20, 5, 0.5, 4, 5, 6);
arena.printRound();
arena.printState();
arena.robotCompiler();
}
