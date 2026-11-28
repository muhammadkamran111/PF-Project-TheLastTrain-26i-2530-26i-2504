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

// This function is used to control player movement
bool handleMoveCommand( int targetFloor , int targetRoom , int& currentFloor , int& currentRoom , int& energy , int& time , const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1], const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, int& emergencyTripsLeft, bool lift2Operational) 
{
char connType = CONN_NONE;
if ( !isDirectlyConnected ( currentFloor , currentRoom , targetFloor , targetRoom , horizontalConn , connType )) 
    {
        if ( connType == CONN_SOLID_WALL ) cout << ">> Blocked by a solid wall (#)! No passage between F4-R2 and F4-R3.\n";
        else 
        {
            cout << ">> Cannot move directly from F" << currentFloor << "-R" << currentRoom << " to F" << targetFloor << "-R" << targetRoom << ".\n";
        }
        return false;
    }

if ( !canTraverse ( targetFloor , targetRoom , connType , inventory , inventoryCount , emergencyTripsLeft , lift2Operational )) 
    {
        if ( connType == CONN_LOCKED_DOOR ) cout << ">> Door is LOCKED! You need the Master Key (<) from F1-R2.\n";
        else if ( connType == '2') cout << ">> Lift 2 is OFFLINE! Install Fuse + Lift Pass in F3-R4, or use Emergency Card ($).\n";
        else 
        {
            cout << ">> Access denied.\n";
        }
        return false;
    }

    // Now we apply the energy and time cost
    if ( connType == CONN_WINDOW ) applyResourceDelta( energy , time , COST_MOVE_WINDOW_ENERGY , COST_MOVE_WINDOW_TIME );
    else if ( connType == '1' || connType == '2') 
    {
        applyResourceDelta( energy , time , COST_MOVE_LIFT_ENERGY , COST_MOVE_LIFT_TIME );
        if ( connType == '2' && !lift2Operational ) 
        {
            emergencyTripsLeft--;
            cout << ">> Used 1 Emergency Access Card trip on Lift 2 (" << emergencyTripsLeft << " left).\n";
        }
    }
// Ordinary movement cost 
    else 
    {
        applyResourceDelta( energy , time , COST_MOVE_ORDINARY_ENERGY , COST_MOVE_ORDINARY_TIME );
    }

    currentFloor = targetFloor;
    currentRoom = targetRoom;
    cout << ">> Moved to F" << currentFloor << "-R" << currentRoom << "!\n";
    return true;
}