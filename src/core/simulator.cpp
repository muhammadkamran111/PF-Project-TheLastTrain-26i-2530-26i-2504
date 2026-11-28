#include "simulator.h"
#include "physics.h"
#include "switches.h"
#include "logger.h"
#include "viewer_iface.h"
#include "util.h"
#include <iostream>
using namespace std;

// This function prints the commands when help is entered
static void printHelp() {
cout << "\n--- COMMANDS ---\n";
cout << " move <floor> <room>  -> Move to a connected room (example : move 1 2 )\n";
cout << " inspect              -> Search current room & find clues ( -1E , -1T )\n";
cout << " collect <symbol>     -> Pick up item in room ( example : collect <)\n";
cout << " use <symbol>         -> Use item ( * panel , % passenger , @ cat , ^ train )\n";
cout << " unlock <code>        -> Unlock cabinet in F5-R1 ( example : unlock 427 )\n";
cout << " map                  -> Show building ASCII map ( 0 cost )\n";
cout << " objectives           -> Show objective checklist ( 0 cost )\n";
cout << " save / load          -> Save or resume out/savegame.txt\n";
cout << " help / quit          -> Show help or exit game\n";
}

