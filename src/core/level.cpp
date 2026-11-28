#include "level.h"
#include "util.h"
#include <fstream>
#include <iostream>
using namespace std;

// A function to check if character is one of the valid game entities or not?

static bool isValidEntity(char ch)
{
    if (ch == ENT_MASTER_KEY || ch == ENT_ENERGY_PACK || ch == ENT_EMERGENCY_TOOLKIT || ch == ENT_CLUE_4 || ch == ENT_FUSE || ch == ENT_CAT || ch == ENT_CONTROL_PANEL || ch == ENT_LIFT_PASS || ch == ENT_PASSENGER || ch == ENT_MEDICAL_KIT || ch == ENT_EMERGENCY_CARD || ch == ENT_CLUE_2 || ch == ENT_CLUE_7 || ch == ENT_CABINET_TRAIN_KEY || ch == ENT_CAT_CARRIER || ch == ENT_OBSERVATION_TOKEN)
    {
        return true;
    }
    return false;
}

//Checking that is line start with valid given prefix or not.

static bool startsWith(const char* line, const char* prefix)
{
    int a = 0;
    while (prefix[a] != '\0')
    {
        if (line[a] != prefix[a])
        {
            return false;
        }
        a++;
    }
    return true;
}

// A function to find integer value after : in a line. i.e(energy:  10)

static int readIntAfterColon(const char* line, int defaultVal)
{
    int a = 0;
    while (line[a] != '\0' && line[a] != ':')  a++;
    if (line[a] == '\0')   return defaultVal;

    a++; 

    while (line[a] == ' ' || line[a] == '\t') 
    {
        a++;
    }

    int sum = 0;
    bool foundDigit = false;
    while (line[a] >= '0'  &&  line[a] <= '9') 
    {
        sum = sum * 10 + (line[a] - '0');    
        foundDigit = true;
        a++;
    }

    if (!foundDigit) 
    {
        return defaultVal;
    }
    return sum;

}

//THis is used to build ascii buliding map from building.txt

bool loadBuildingMap(const char* filename, char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1], char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{

    //initialization of all arrays :
    for (int a = 0; a < NUM_FLOORS; a++) 
    {
        for (int b = 0; b < ROOMS_PER_FLOOR - 1; b++) 
        {
            horizontalConn[a][b] = CONN_NONE;
        }
        for (int b = 0; b < ROOMS_PER_FLOOR; b++) 
        {
            entityCounts[a][b] = 0;
            for (int c = 0; c < MAX_ENTITIES_PER_ROOM; c++) 
            {
                roomEntities[a][b][c] = ENT_NONE;
            }
        }
    }

    ifstream file(filename);
    if (!file.is_open())
    {
        return false;
    }
    char line[MAX_LINE_LEN];
    char entityLine[MAX_LINE_LEN];
    int floorsLoaded = 0;

    while (file.getline(line, MAX_LINE_LEN))
    {
        int foundFloor = -1;
        int pos = 0;
        while (line[pos] != '\0') //This loop is used to find exact floor number:
        {
            if (line[pos] == 'F' && line[pos + 1] >= '1' && line[pos + 1] <= '5' && line[pos + 2] == '-' && line[pos + 3] == 'R' && line[pos + 4] == '1') 
            {
                foundFloor = line[pos + 1] - '1'; 
                break;
            }
            pos++;
        }

        if (foundFloor == -1) 
        {
            continue;
        }

        int roomStartPos[ROOMS_PER_FLOOR];
        int foundRooms = 0;

        for (int a = 0; line[a] != '\0' && foundRooms < ROOMS_PER_FLOOR; a++) //A loop to find the starting position of each room in the line
        {
            if (line[a] == 'F' && line[a + 1] == (char)('1' + foundFloor) && line[a + 2] == '-' && line[a + 3] == 'R') 
            {
                roomStartPos[foundRooms] = a;
                foundRooms++;
            }
        }

        if (foundRooms != ROOMS_PER_FLOOR) 
        {
            continue;
        }

        // Checking Horizontal Conection between them:

        for (int a = 0; a < ROOMS_PER_FLOOR - 1; a++) 
        {
            int startScan = roomStartPos[a] + 5;
            int endScan = roomStartPos[a + 1];
            char conn = CONN_NONE;

            for (int b = startScan; b < endScan; b++) 
            {
                if (line[b] == 'L' && line[b + 1] == '1') //L1 is not a connection, it is a lift:
                {
                   
                    conn = CONN_NONE;
                    break;
                }
                if (line[b] == CONN_DOOR || line[b] == CONN_WINDOW || line[b] == CONN_LOCKED_DOOR || line[b] == CONN_SOLID_WALL) 
                {
                    conn = line[b];
                    break;
                }
            }
            horizontalConn[foundFloor][a] = conn;
        }

        if (file.getline(entityLine, MAX_LINE_LEN)) 
        {
            // Find the 5 '|' room borders starting from column 7 (skip left staircase border)
            int bars[ROOMS_PER_FLOOR + 1];
            int barCount = 0;
            for (int a = 7; entityLine[a] != '\0' && barCount <= ROOMS_PER_FLOOR; a++) 
            {
                if (entityLine[a] == '|') 
                {
                    bars[barCount] = a;
                    barCount++;
                }
            }

            if (barCount == ROOMS_PER_FLOOR + 1) 
            {
                for (int a = 0; a < ROOMS_PER_FLOOR; a++) 
                {
                    for (int b = bars[a] + 1; b < bars[a + 1]; b++) 
                    {
                        char ch = entityLine[b];
                        if (isValidEntity(ch) && entityCounts[foundFloor][a] < MAX_ENTITIES_PER_ROOM) 
                        {
                            roomEntities[foundFloor][a][entityCounts[foundFloor][a]] = ch;
                            entityCounts[foundFloor][a]++;

                            if (foundFloor == 0 && a == 3 && ch == ENT_ENERGY_PACK &&
                                entityCounts[foundFloor][a] < MAX_ENTITIES_PER_ROOM) 
                                {
                                roomEntities[foundFloor][a][entityCounts[foundFloor][a]] = ENT_ENERGY_PACK;
                                entityCounts[foundFloor][a]++;
                            }
                        }
                    }
                }
            }
        }

        floorsLoaded++;
    }

    file.close();
    return (floorsLoaded == NUM_FLOORS);
}
//This function is used to load initial values from initial-state.txt:

bool loadInitialState(const char* filename, int& playerFloor, int& playerRoom, int& energy, int& time, int& score, char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft) 
{
    ifstream file(filename);
    if (!file.is_open()) {
        return false;
    }

    // Set default values first
    playerFloor = 1;
    playerRoom = 1;
    energy = INITIAL_ENERGY;
    time = INITIAL_TIME;
    score = INITIAL_SCORE;
    inventoryCount = 0;
    emergencyTripsLeft = 0;

    for (int a = 0; a < MAX_INVENTORY_CAPACITY; a++) {
        inventory[a] = ENT_NONE;
    }
    for (int a = 0; a < NUM_OBJECTIVES; a++) {
        objectives[a] = false;
    }

    char line[MAX_LINE_LEN];
    while (file.getline(line, MAX_LINE_LEN)) 
    {
        trimWhitespace(line);
        if (line[0] == '\0') 
        {
            continue;
        }
        if (startsWith(line, "INITIAL_ENERGY:")) 
        {
            energy = readIntAfterColon(line, INITIAL_ENERGY);
        } 
        else if (startsWith(line, "INITIAL_TIME:")) 
        {
            time = readIntAfterColon(line, INITIAL_TIME);
        } 
        else if (startsWith(line, "INITIAL_SCORE:")) 
        {
            score = readIntAfterColon(line, INITIAL_SCORE);
        }
    }

    file.close();
    return true;
}

//Validation of Starting room and all 20 rooms are reachable:

bool validateStartingRoom(int startFloor, int startRoom, const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1])
{
    if (startFloor < 1 || startFloor > NUM_FLOORS || startRoom < 1 || startRoom > ROOMS_PER_FLOOR)
    {
        return false;
    }

    bool visited[NUM_FLOORS][ROOMS_PER_FLOOR];
    for (int a = 0; a < NUM_FLOORS; a++) 
    {
        for (int b = 0; b < ROOMS_PER_FLOOR; b++) 
        {
            visited[a][b] = false;
        }
    }

    visited[startFloor - 1][startRoom - 1] = true;
    bool changed = true;

     while (changed) 
    {
        changed = false;
        for (int a = 0; a < NUM_FLOORS; a++) 
        {
            for (int b = 0; b < ROOMS_PER_FLOOR; b++) 
            {
                if (!visited[a][b]) 
                {
                    continue;
                }

                // 1. Check right neighbor (Door, Window, or Locked Door)
                if (b < ROOMS_PER_FLOOR - 1 && !visited[a][b + 1]) 
                {
                    char conn = horizontalConn[a][b];
                    if (conn == CONN_DOOR || conn == CONN_WINDOW || conn == CONN_LOCKED_DOOR) 
                    {
                        visited[a][b + 1] = true;
                        changed = true;
                    }
                }

                // 2. Check left neighbor
                if (b > 0 && !visited[a][b - 1]) 
                {
                    char conn = horizontalConn[a][b - 1];
                    if (conn == CONN_DOOR || conn == CONN_WINDOW || conn == CONN_LOCKED_DOOR) 
                    {
                        visited[a][b - 1] = true;
                        changed = true;
                    }
                }

                // 3. Staircases in Room 1 (b == 0): S1 (F1<->F2), S2 (F2<->F3), S3 (F4<->F5)
                if (b == 0) 
                {
                    if (a == 0 && !visited[1][0]) 
                    {
                         visited[1][0] = true; 
                         changed = true; 
                    }
                    if (a == 1 && !visited[0][0])
                    {
                         visited[0][0] = true; 
                         changed = true; 
                    }
                    if (a == 1 && !visited[2][0]) 
                    {
                         visited[2][0] = true; 
                         changed = true; 
                    }
                    if (a == 2 && !visited[1][0])
                    { 
                        visited[1][0] = true; 
                        changed = true; 
                    }
                    if (a == 3 && !visited[4][0]) 
                    { 
                        visited[4][0] = true; 
                        changed = true; 
                    }
                    if (a == 4 && !visited[3][0]) 
                    { 
                        visited[3][0] = true; 
                        changed = true; 
                    }
                }

                // 4. Lift 1 connects F1(R2/R3) and F2(R2/R3)
                if ((a == 0 || a == 1) && (b == 1 || b == 2)) 
                {
                    for (int c = 0; c <= 1; c++) 
                    {
                        if (!visited[c][1]) 
                        { 
                            visited[c][1] = true; 
                            changed = true; 
                        }
                        if (!visited[c][2]) 
                        { 
                            visited[c][2] = true; 
                            changed = true; 
                        }
                    }
                }

                // 5. Lift 2 connects F2-R4, F4-R4, F5-R4 (b == 3)
                if (b == 3 && (a == 1 || a == 3 || a == 4)) {
                    if (!visited[1][3]) 
                    { 
                        visited[1][3] = true; changed = true; 
                    }
                    if (!visited[3][3]) 
                    { 
                        visited[3][3] = true; changed = true; 
                    }
                    if (!visited[4][3]) 
                    { 
                        visited[4][3] = true; changed = true; 
                    }
                }
            }
        }
    }

    // Count how many rooms were reached
    int count = 0;
    for (int a = 0; a < NUM_FLOORS; a++) 
    {
        for (int b = 0; b < ROOMS_PER_FLOOR; b++) 
        {
            if (visited[a][b]) 
            {
                count++;
            }
        }
    }
    return (count == TOTAL_ROOMS);
}

// Convert entity symbol to human-readable name
const char* getEntityName(char entitySymbol) {
    switch (entitySymbol) {
        case ENT_MASTER_KEY:        return "Master Key";
        case ENT_ENERGY_PACK:       return "Energy Pack (+25 Energy)";
        case ENT_EMERGENCY_TOOLKIT: return "Emergency Toolkit (+15 Energy)";
        case ENT_CLUE_4:            return "Clue Digit 4";
        case ENT_FUSE:              return "Fuse";
        case ENT_CAT:               return "Stranded Cat";
        case ENT_CONTROL_PANEL:     return "Control Panel";
        case ENT_LIFT_PASS:         return "Lift Pass";
        case ENT_PASSENGER:         return "Injured Passenger";
        case ENT_MEDICAL_KIT:       return "Medical Kit";
        case ENT_EMERGENCY_CARD:    return "Emergency Access Card (3 Lift 2 trips)";
        case ENT_CLUE_2:            return "Clue Digit 2";
        case ENT_CLUE_7:            return "Clue Digit 7";
        case ENT_CABINET_TRAIN_KEY: return "Security Cabinet / Train Key";
        case ENT_CAT_CARRIER:       return "Cat Carrier";
        case ENT_OBSERVATION_TOKEN: return "Observation Token (+15 Time)";
        default:                    return "Unknown Entity";
    }
}






        
    


