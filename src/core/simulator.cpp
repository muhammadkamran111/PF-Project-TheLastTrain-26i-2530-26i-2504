#include "simulator.h"
#include "physics.h"
#include "switches.h"
#include "logger.h"
#include "viewer_iface.h"
#include "util.h"
#include "level.h"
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

// This function is used to control player movement:

bool handleMoveCommand( int targetFloor , int targetRoom , int& currentFloor , int& currentRoom , int& energy , int& time , const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1], const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, int& emergencyTripsLeft, bool lift2Operational) 
{
char connType = CONN_NONE;
if ( !isDirectlyConnected ( currentFloor , currentRoom , targetFloor , targetRoom , horizontalConn , connType )) 
    {
        if ( connType == CONN_SOLID_WALL ) 
        {
            cout << ">> Blocked by a solid wall (#)! No passage between F4-R2 and F4-R3.\n";
        }
        else 
        {
            cout << ">> Cannot move directly from F" << currentFloor << "-R" << currentRoom << " to F" << targetFloor << "-R" << targetRoom << ".\n";
        }
        return false;
    }

if ( !canTraverse ( targetFloor , targetRoom , connType , inventory , inventoryCount , emergencyTripsLeft , lift2Operational )) 
    {
        if ( connType == CONN_LOCKED_DOOR ) 
        {
            cout << ">> Door is LOCKED! You need the Master Key (<) from F1-R2.\n";
        }
        else if ( connType == '2') 
        {
            cout << ">> Lift 2 is OFFLINE! Install Fuse + Lift Pass in F3-R4, or use Emergency Card ($).\n";
        }
        else 
        {
            cout << ">> Access denied.\n";
        }
        return false;
    }

    // Now we apply the energy and time cost

    if ( connType == CONN_WINDOW ) 
    {
        applyResourceDelta( energy , time , COST_MOVE_WINDOW_ENERGY , COST_MOVE_WINDOW_TIME );
    }
    else if ( connType == '1' || connType == '2') 
    {
        applyResourceDelta( energy , time , COST_MOVE_LIFT_ENERGY , COST_MOVE_LIFT_TIME );
        if ( connType == '2' && !lift2Operational ) 
        {
            emergencyTripsLeft--;
            cout << ">> Used 1 Emergency Access Card trip on Lift 2 (" << emergencyTripsLeft << " left).\n";
        }
    }
    else 
    {
        applyResourceDelta( energy , time , COST_MOVE_ORDINARY_ENERGY , COST_MOVE_ORDINARY_TIME );
    }

    currentFloor = targetFloor;
    currentRoom = targetRoom;
    cout << ">> Moved to F" << currentFloor << "-R" << currentRoom << "!\n";
    return true;
}

// Inspection of current room:

bool handleInspectCommand(int currentFloor, int currentRoom, int& energy, int& time, const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int entityCount, bool objectives[NUM_OBJECTIVES], int& score) 
{
    applyResourceDelta(energy, time, COST_INSPECT_ENERGY, COST_INSPECT_TIME);
    renderRoomDetails(currentFloor, currentRoom, roomEntities, entityCount);

    // Check if any clue digits exist in this room:
    for (int a = 0; a < entityCount; a++) 
    {
        char sym = roomEntities[currentFloor - 1][currentRoom - 1][a];

        if (sym == ENT_CLUE_4 && !objectives[OBJ_CLUE_4]) 
        {
            objectives[OBJ_CLUE_4] = true;
            applyScoreDelta(score, SCORE_CLUE_FOUND);
            cout << ">> DISCOVERED Clue Digit 4! (+10 pts)\n";
        } 
        else if (sym == ENT_CLUE_2 && !objectives[OBJ_CLUE_2]) 
        {
            objectives[OBJ_CLUE_2] = true;
            applyScoreDelta(score, SCORE_CLUE_FOUND);
            cout << ">> DISCOVERED Clue Digit 2! (+10 pts)\n";
        } 
        else if (sym == ENT_CLUE_7 && !objectives[OBJ_CLUE_7]) 
        {
            objectives[OBJ_CLUE_7] = true;
            applyScoreDelta(score, SCORE_CLUE_FOUND);
            cout << ">> DISCOVERED Clue Digit 7! (+10 pts)\n";
        }
    }

    return true;
}

// Collection of an item from the current room:
bool handleCollectCommand(char itemSymbol, int currentFloor, int currentRoom, int& energy, int& time, int& score, char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int& entityCount, char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, bool objectives[NUM_OBJECTIVES]) 
{
    // Reject fixed entities that cannot be picked up directly:
    if (itemSymbol == ENT_CAT || itemSymbol == ENT_PASSENGER || itemSymbol == ENT_CONTROL_PANEL ||
        itemSymbol == ENT_CLUE_4 || itemSymbol == ENT_CLUE_2 || itemSymbol == ENT_CLUE_7) 
    {
        cout << ">> You cannot collect [" << itemSymbol << "]. Use 'inspect' or 'use' instead.\n";
        return false;
    }

    // Cabinet must be unlocked before collecting Train Key '^':
    
    if (itemSymbol == ENT_CABINET_TRAIN_KEY && !objectives[OBJ_CABINET_UNLOCKED]) 
    {
        cout << ">> The Security Cabinet is locked! Run 'unlock 427' after finding all 3 clues.\n";
        return false;
    }

    // Find item inside current room:

    int foundIdx = -1;
    for (int a = 0; a < entityCount; a++) 
    {
        if (roomEntities[currentFloor - 1][currentRoom - 1][a] == itemSymbol) 
        {
            foundIdx = a;
            break;
        }
    }

    if (foundIdx == -1) 
    {
        cout << ">> Item [" << itemSymbol << "] is not in this room.\n";
        return false;
    }

    // Remove item from room array:

    for (int a = foundIdx; a < entityCount - 1; a++) 
    {
        roomEntities[currentFloor - 1][currentRoom - 1][a] = roomEntities[currentFloor - 1][currentRoom - 1][a + 1];
    }
    entityCount--;
    roomEntities[currentFloor - 1][currentRoom - 1][entityCount] = ENT_NONE;

    // Instant resource pickups (0 Time cost for Energy Pack/Toolkit; 0 Energy cost for Observation Token):

    if (itemSymbol == ENT_ENERGY_PACK) 
    {
        applyResourceDelta(energy, time, BONUS_ENERGY_PACK, 0);
        cout << ">> Collected Energy Pack! Restored +25 Energy.\n";
        return true;
    }

    if (itemSymbol == ENT_EMERGENCY_TOOLKIT) 
    {
        applyResourceDelta(energy, time, BONUS_EMERGENCY_TOOLKIT, 0);
        cout << ">> Collected Emergency Toolkit! Restored +15 Energy.\n";
        return true;
    }

    if (itemSymbol == ENT_OBSERVATION_TOKEN) 
    {
        applyResourceDelta(energy, time, 0, BONUS_OBSERVATION_TOKEN);
        cout << ">> Collected Observation Token! Restored +15 Time.\n";
        return true;
    }

    // Standard inventory item pickup:

    if (!addItem(inventory, inventoryCount, itemSymbol)) 
    {
        cout << ">> Inventory is full!\n";
        return false;
    }
    applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);
    cout << ">> Collected [" << itemSymbol << "] " << getEntityName(itemSymbol) << "!\n";

    // Update objective flags and score awards:

    if (itemSymbol == ENT_MASTER_KEY && !objectives[OBJ_MASTER_KEY]) 
    {
        objectives[OBJ_MASTER_KEY] = true;
        applyScoreDelta(score, SCORE_KEY_COLLECT);
        cout << ">> Master Key acquired! (+10 pts)\n";
    } 
    else if (itemSymbol == ENT_FUSE) 
    {
        objectives[OBJ_FUSE_COLLECTED] = true;
    } 
    else if (itemSymbol == ENT_LIFT_PASS && !objectives[OBJ_LIFT_PASS]) 
    {
        objectives[OBJ_LIFT_PASS] = true;
        applyScoreDelta(score, SCORE_LIFT_PASS);
        cout << ">> Lift Pass acquired! (+20 pts)\n";
        if (objectives[OBJ_FUSE_INSTALLED]) 
        {
            objectives[OBJ_LIFT2_ACTIVE] = true;
            cout << ">> Lift 2 is now FULLY ACTIVE!\n";
        }
    } 
    else if (itemSymbol == ENT_CAT_CARRIER) 
    {
        objectives[OBJ_CAT_CARRIER] = true;
    } 
    else if (itemSymbol == ENT_CABINET_TRAIN_KEY && !objectives[OBJ_TRAIN_KEY]) 
    {
        objectives[OBJ_TRAIN_KEY] = true;
        applyScoreDelta(score, SCORE_TRAIN_KEY);
        cout << ">> Train Key acquired! (+10 pts)\n";
    }

    return true;
}

// Use an inventory item in the proper room:

bool handleUseCommand(char itemSymbol, int currentFloor, int currentRoom, int& energy, int& time, int& score, char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, bool objectives[NUM_OBJECTIVES]) 
{
    if (!hasItem(inventory, inventoryCount, itemSymbol)) 
    {
        cout << ">> You do not have [" << itemSymbol << "] in your inventory.\n";
        return false;
    }

    // 1. Install Fuse '*' at Control Panel in F3-R4:

    if (itemSymbol == ENT_FUSE) 
    {
        if (currentFloor != 3 || currentRoom != 4) 
        {
            cout << ">> Go to F3-R4 (Control Room) to install the Fuse.\n";
            return false;
        }
        if (installFuseControlPanel(inventory, inventoryCount, objectives, score)) 
        {
            applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
            cout << ">> Fuse installed at Control Panel! (+20 pts)\n";
            if (objectives[OBJ_LIFT2_ACTIVE]) 
            {
                cout << ">> Lift 2 is now FULLY ACTIVE!\n";
            }
            return true;
        }
        return false;
    }

    // 2. Use Medical Kit '%' to rescue Injured Passenger in F4-R1:

    if (itemSymbol == ENT_MEDICAL_KIT) 
    {
        if (currentFloor != 4 || currentRoom != 1) 
        {
            cout << ">> Go to F4-R1 (First Aid Station) to treat the Injured Passenger.\n";
            return false;
        }
        if (objectives[OBJ_PASSENGER_RESCUED]) 
        {
            cout << ">> Injured Passenger is already rescued.\n";
            return false;
        }
        removeItem(inventory, inventoryCount, ENT_MEDICAL_KIT);
        objectives[OBJ_PASSENGER_RESCUED] = true;
        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        applyScoreDelta(score, SCORE_RESCUE_PASSENGER);
        cout << ">> Injured Passenger treated and RESCUED! (+100 pts)\n";
        return true;
    }

    // 3. Use Cat Carrier '@' to secure Cat in F3-R3:

    if (itemSymbol == ENT_CAT_CARRIER) 
    {
        if (currentFloor != 3 || currentRoom != 3) 
        {
            cout << ">> Go to F3-R3 (Animal Room) to secure the Cat.\n";
            return false;
        }
        if (objectives[OBJ_CAT_SECURED]) 
        {
            cout << ">> Cat is already secured.\n";
            return false;
        }
        removeItem(inventory, inventoryCount, ENT_CAT_CARRIER);
        objectives[OBJ_CAT_SECURED] = true;
        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        applyScoreDelta(score, SCORE_SECURE_CAT);
        cout << ">> Stranded Cat safely SECURED in Cat Carrier! (+100 pts)\n";
        return true;
    }

    // 4. Use Train Key '^' in F5-R2 to prepare & board The Last Train:

    if (itemSymbol == ENT_CABINET_TRAIN_KEY) 
    {
        if (currentFloor != 5 || currentRoom != 2) 
        {
            cout << ">> Go to F5-R2 (Train Boarding Platform) to board the train.\n";
            return false;
        }
        if (!objectives[OBJ_PASSENGER_RESCUED] || !objectives[OBJ_CAT_SECURED]) 
        {
            cout << ">> Cannot depart yet! You must rescue BOTH the Passenger and the Cat first.\n";
            return false;
        }
        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        objectives[OBJ_TRAIN_PREPARED] = true;
        objectives[OBJ_MISSION_WON] = true;
        applyScoreDelta(score, SCORE_PREPARE_TRAIN + SCORE_MISSION_VICTORY);
        cout << ">> Train prepared & boarded (+100 pts) + Full Victory Bonus (+100 pts)!\n";
        return true;
    }

    cout << ">> Item [" << itemSymbol << "] cannot be used with 'use' here.\n";
    return false;
}

// Unlock Security Cabinet in F5-R1 with 3-digit code:

bool handleUnlockCabinetCommand(const char* code, int currentFloor, int currentRoom, bool objectives[NUM_OBJECTIVES], int& score, char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int& entityCount) 
{
    (void)roomEntities;
    (void)entityCount;

    if (currentFloor != 5 || currentRoom != 1) 
    {
        cout << ">> The Security Cabinet is in F5-R1 (Security Room).\n";
        return false;
    }
    if (objectives[OBJ_CABINET_UNLOCKED]) 
    {
        cout << ">> Cabinet is already unlocked.\n";
        return false;
    }
    if (!objectives[OBJ_CLUE_4] || !objectives[OBJ_CLUE_2] || !objectives[OBJ_CLUE_7]) 
    {
        cout << ">> Find all 3 clue digits first using 'inspect' in F3-R2, F4-R3, and F5-R1.\n";
        return false;
    }
    if (!verifyCabinetCode(code, objectives)) 
    {
        cout << ">> Incorrect code! Check your 3 discovered clues.\n";
        return false;
    }

    objectives[OBJ_CABINET_UNLOCKED] = true;
    applyScoreDelta(score, SCORE_CABINET_UNLOCK);
    cout << ">> Security Cabinet UNLOCKED with code 427! (+30 pts)\n";
    cout << ">> Now run 'collect ^' to take the Train Key (+10 pts)!\n";
    return true;
}

// Check if game has ended (Victory or Energy/Time hit 0):

bool checkEndConditions(int energy, int time, const bool objectives[NUM_OBJECTIVES]) 
{
    if (objectives[OBJ_MISSION_WON]) 
    {
        return true;
    }
    if (energy <= 0 || time <= 0) 
    {
        return true;
    }
    return false;
}

// Main interactive simulation loop:

void runSimulation(int& playerFloor, int& playerRoom, int& energy, int& time, int& score, char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft, char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1], char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) 
{
    const char* saveFile = "out/savegame.txt";
    const char* summaryFile = "out/game_summary.txt";

    // Start menu with simple while-loop validation:

    int menuChoice = 0;
    while (menuChoice != 1 && menuChoice != 2) 
    {
        cout << "\n1. Start New Game\n";
        cout << "2. Resume Saved Game (out/savegame.txt)\n";
        cout << "Choose (1 or 2): ";
    
        if (!(cin >> menuChoice)) 
        {
            cin.clear();
            cin.ignore(1000, '\n');
            menuChoice = 0;
            cout << ">> Invalid input! Enter 1 or 2.\n";
        } 
        else if (menuChoice != 1 && menuChoice != 2) 
        {
            cout << ">> Please enter 1 or 2.\n";
        }
    }

    if (menuChoice == 2) 
    {
        if (loadGameStateFromFile(saveFile, playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, objectives, emergencyTripsLeft,  roomEntities, entityCounts)) 
        {
            cout << ">> Saved game loaded successfully!\n";
        } 
        else 
        {
            cout << ">> Could not load savegame. Starting a new game instead.\n";
            menuChoice = 1;
        }
    }

    if (menuChoice == 1) 
    {
        int startF = 0;
        int startR = 0;
        bool validStart = false;

        // Ask player to select starting room and validate reachability:

        while (!validStart) 
        {
            cout << "Enter starting Floor (1-5) and Room (1-4) [recommended: 1 1]: ";
            if (!(cin >> startF >> startR)) 
            {
                cin.clear();
                cin.ignore(1000, '\n');
                cout << ">> Invalid numbers! Try again (example: 1 1).\n";
                continue;
            }
            if (validateStartingRoom(startF, startR, horizontalConn)) 
            {
                playerFloor = startF;
                playerRoom = startR;
                validStart = true;
            } 
            else 
            {
                cout << ">> Invalid starting room! Floor must be 1-5 and Room 1-4.\n";
            }
        }
    }

    renderAsciiBuilding(playerFloor, playerRoom);
    printHelp();

    bool running = true;
    char command[MAX_NAME_LEN];

    while (running) 
    {
        renderDashboard(playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, emergencyTripsLeft);
        cout << "Command > ";

        if (!(cin >> command)) 
        {
            break;
        }

        if (stringEquals(command, "move")) 
        {
            int tf = 0;
            int tr = 0;
            if (cin >> tf >> tr) 
            {
                handleMoveCommand(tf, tr, playerFloor, playerRoom, energy, time, horizontalConn, inventory, inventoryCount, emergencyTripsLeft, objectives[OBJ_LIFT2_ACTIVE]);
            } 
            else 
            {
                cin.clear();
                cin.ignore(1000, '\n');
                cout << ">> Usage: move <floor> <room> (example: move 1 2)\n";
            }
        } 
        else if (stringEquals(command, "inspect")) 
        {
            handleInspectCommand(playerFloor, playerRoom, energy, time, roomEntities, entityCounts[playerFloor - 1][playerRoom - 1], objectives, score);
        } 
        else if (stringEquals(command, "collect")) 
        {
            char sym = ' ';
            if (cin >> sym) 
            {
                bool ok = handleCollectCommand(sym, playerFloor, playerRoom, energy, time, score, roomEntities, entityCounts[playerFloor - 1][playerRoom - 1], inventory, inventoryCount, objectives);
                if (ok && sym == ENT_EMERGENCY_CARD) 
                {
                    emergencyTripsLeft = 3;
                    cout << ">> Emergency Access Card loaded: 3 Lift 2 emergency trips granted!\n";
                }
            }
        } 
        else if (stringEquals(command, "use")) 
        {
            char sym = ' ';
            if (cin >> sym) 
            {
                handleUseCommand(sym, playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, objectives);
            }
        } 
        else if (stringEquals(command, "unlock")) 
        {
            char code[MAX_NAME_LEN];
            if (cin >> code) 
            {
                bool unlocked = handleUnlockCabinetCommand(code, playerFloor, playerRoom, objectives, score, roomEntities, entityCounts[playerFloor - 1][playerRoom - 1]);
                if (unlocked) 
                {
                    applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
                }
            }
        } 
        else if (stringEquals(command, "map")) 
        {
            renderAsciiBuilding(playerFloor, playerRoom);
        } 
        else if (stringEquals(command, "objectives")) 
        {
            renderObjectivesChecklist(objectives);
        } 
        else if (stringEquals(command, "help")) 
        {
            printHelp();
        } 
        else if (stringEquals(command, "save")) 
        {
            if (saveGameStateToFile(saveFile, playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, objectives, emergencyTripsLeft, roomEntities, entityCounts)) 
            {
                cout << ">> Game saved to " << saveFile << "!\n";
            } 
            else 
            {
                cout << ">> Error: Could not save game.\n";
            }
        } 
        else if (stringEquals(command, "load")) 
        {
            if (loadGameStateFromFile(saveFile, playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, objectives, emergencyTripsLeft, roomEntities, entityCounts)) 
            {
                cout << ">> Game resumed from " << saveFile << "!\n";
            } 
            else 
            {
                cout << ">> Error: Could not load saved game.\n";
            }
        } 
        else if (stringEquals(command, "quit")) 
        {
            cout << ">> Exiting simulation...\n";
            running = false;
        } 
        else 
        {
            cout << ">> Unknown command '" << command << "'. Type 'help' to see valid commands.\n";
        }

        if (checkEndConditions(energy, time, objectives)) 
        {
            running = false;
        }
    }

    // Final outcome display & summary report generation:

    bool won = objectives[OBJ_MISSION_WON];
    if (!won && (energy <= 0 || time <= 0)) 
    {
        objectives[OBJ_MISSION_FAILED] = true;
    }

    printHeader(won ? "MISSION VICTORY - ALL ABOARD!" : "SIMULATION ENDED");
    cout << "Final Score: " << score << " / 520 | Energy: " << energy << " | Time: " << time << "\n";
    writeGameSummaryReport(summaryFile, score, energy, time, objectives, won);
    cout << "Summary report written to " << summaryFile << "\n";
}
