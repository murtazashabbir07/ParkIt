#include "raylib.h"     // graphics library: window, shapes, text, mouse, keys
#include <fstream>      // ifstream / ofstream (file handling)
#include <string>       // string (text)
#include <ctime>      // time(), localtime()  (date and time)

using namespace std;

//Constants
const int SCREEN_W = 1000;           // window width  (pixels)
const int SCREEN_H = 650;            // window height (pixels)
const int ROWS = 5;                  // parking rows    R1 .. R5
const int COLS = 10;                 // parking columns C1 .. C10
const int MAX_CARS = 50;             // 5 x 10 bays = at most 50 cars
const int SLOT_BLOCKED  = -1;        // maintenance        (gray)
const int SLOT_VACANT   = 0;         // free standard bay  (green)
const int SLOT_OCCUPIED = 1;         // a car is parked    (red)
const int SLOT_DISABLED = 2;         // free disabled bay  (blue) - row R1 only
const int MAP_X = 70;                // left edge of the map
const int SCREEN_MAIN      = 0;      // welcome screen
const int SCREEN_ENTRY     = 1;      // type car number, choose auto / manual
const int SCREEN_MANUAL    = 2;      // click a bay on the map
const int SCREEN_TICKET    = 3;      // 10-second ticket
const int SCREEN_VIEW      = 4;      // "View Ticket" search
const int SCREEN_EXIT      = 5;      // driver exit
const int SCREEN_CALC      = 6;      // "Calculating fare..."
const int SCREEN_RECEIPT   = 7;      // final bill (10 seconds)
const int SCREEN_PIN       = 8;      // attendant PIN
const int SCREEN_ATTENDANT = 9;      // attendant controls
const int SCREEN_RECORDS   = 10;     // list of parked cars
const string PIN = "1234";           // attendant password
const string STATE_FILE = "parking_state.txt";
const string LOG_FILE   = "tickets_log.txt";

//Global Variables
int parkingGrid[ROWS][COLS];         // 2D array: the whole car park
string ticketNumbers[MAX_CARS];      // car number = ticket number, e.g. ABC-123
int    assignedSlots[MAX_CARS];      // slot number = row * COLS + col
time_t entryTimes[MAX_CARS];         // time the car parked (seconds)
string entryDates[MAX_CARS];         // date the car parked, e.g. 03/12/2026
int    carCount = 0;                 // how many cars are parked now
double standardRate = 100;           // Rs per hour, standard bay
double disabledRate = 50;            // Rs per hour, disabled bay
double lotRevenue   = 0;             // all money collected so far
int    currentScreen = SCREEN_MAIN;  // which screen is showing
bool   running       = true;         // false = the program stops
string typed         = "";           // text typed in the current text box
string message       = "";           // message shown at the bottom

//Helper functions
// true if the mouse is inside the rectangle (x, y, w, h)
bool isMouseOver(int x, int y, int w, int h)
{
    int mx = GetMouseX();
    int my = GetMouseY();
    if (mx >= x && mx <= x + w && my >= y && my <= y + h)
        return true;
    else
        return false;
}

// Draws a button (w pixels wide). Returns true when it is clicked.
bool button(string text, int x, int y, int w)
{
    DrawRectangle(x, y, w, 45, DARKBLUE);
    DrawText(text.c_str(), x + 12, y + 12, 22, WHITE);
    if (isMouseOver(x, y, w, 45) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        return true;
    else
        return false;
}

// Dark blue title bar at the top of a screen
void drawTitle(string title)
{
    DrawRectangle(0, 0, SCREEN_W, 60, DARKBLUE);
    DrawText(title.c_str(), 20, 15, 30, WHITE);
}

// White text box showing 'text' with a cursor "_"
void drawTextBox(int x, int y, string text)
{
    DrawRectangle(x, y, 300, 45, WHITE);
    DrawRectangleLines(x, y, 300, 45, BLACK);
    DrawText((text + "_").c_str(), x + 10, y + 10, 26, BLACK);
}

// Adds typed keys to 'text' (pass by reference). Letters become capitals.
// Only letters, digits and '-' are allowed. Backspace deletes.
void readKeys(string &text, int maxLength)
{
    int key = GetCharPressed();              // 0 = no key typed
    while (key > 0)
    {
        if (key >= 'a' && key <= 'z')
            key = key - 32;                  // small letter -> capital letter
        bool allowed = (key >= 'A' && key <= 'Z') || (key >= '0' && key <= '9') || key == '-';
        int length = text.length();
        if (allowed && length < maxLength)
            text = text + (char)key;
        key = GetCharPressed();              // next key (if any)
    }
    if (IsKeyPressed(KEY_BACKSPACE) && text.length() > 0)
        text.erase(text.length() - 1);       // delete the last character
}

// 7 -> "07"
string twoDigits(int number)
{
    if (number < 10)
        return "0" + to_string(number);
    else
        return to_string(number);
}

// time -> "14:05:09"
string timeText(time_t value)
{
    tm *t = localtime(&value);
    return twoDigits(t->tm_hour) + ":" + twoDigits(t->tm_min) + ":" + twoDigits(t->tm_sec);
}

// slot number (0 .. 49) -> "R1-C1" .. "R5-C10"
string slotName(int slot)
{
    int row = slot / COLS;
    int col = slot % COLS;
    return "R" + to_string(row + 1) + "-C" + to_string(col + 1);
}

// 150 -> "Rs. 150"
string moneyText(double amount)
{
    return "Rs. " + to_string((int)amount);
}

// What an EMPTY bay looks like: row 0 (R1) = disabled, other rows = standard
int emptyValue(int row)
{
    if (row == 0)
        return SLOT_DISABLED;
    else
        return SLOT_VACANT;
}
void saveData()
{
    ofstream file(STATE_FILE);                   // open the file for WRITING
    if (!file)
        return;                                  // could not open it
    file << standardRate << " " << disabledRate << " " << lotRevenue << endl;
    for (int r = 0; r < ROWS; r++)
    {
        for (int c = 0; c < COLS; c++)
            file << parkingGrid[r][c] << " ";
        file << endl;
    }
    file << carCount << endl;
    for (int i = 0; i < carCount; i++)
        file << ticketNumbers[i] << " " << assignedSlots[i] << " " << entryTimes[i] << " " << entryDates[i] << endl;
    file.close();
}
// Reads parking_state.txt back (same order as saveData wrote it).
// Returns false if there is no file yet (first run) -> empty car park.
bool loadData()
{
    ifstream file(STATE_FILE);                   // open the file for READING
    if (!file)
    {
        resetGrid(parkingGrid);
        return false;
    }
    file >> standardRate >> disabledRate >> lotRevenue;
    for (int r = 0; r < ROWS; r++)
    {
        for (int c = 0; c < COLS; c++)
            file >> parkingGrid[r][c];
    }
    file >> carCount;
    if (carCount < 0 || carCount > MAX_CARS)
        carCount = 0;                            // damaged file: ignore the cars
    for (int i = 0; i < carCount; i++)
        file >> ticketNumbers[i] >> assignedSlots[i] >> entryTimes[i] >> entryDates[i];
    file.close();
    return true;
}

// Adds one line to the END of tickets_log.txt (ios::app = append)
void addToLog(string line)
{
    ofstream log(LOG_FILE, ios::app);
    log << line << endl;
    log.close();
}
//PIN SCREEN
void drawPinScreen()
{
    drawTitle("Attendant Login");
    DrawText("Type the 4-digit PIN:", 100, 90, 24, BLACK);
    readKeys(typed, 4);
    string stars = "";                           // show **** instead of the PIN
    for (int i = 0; i < (int)typed.length(); i++)
        stars = stars + "*";
    drawTextBox(100, 130, stars);
    if (button("Unlock", 100, 200, 140))
    {
        if (typed == "")
            message = "Please type the PIN.";
        else if (typed == PIN)
        {
            message = "Click a bay to block / unblock it.";
            currentScreen = SCREEN_ATTENDANT;
        }
        else
        {
            message = "Wrong PIN!";
            typed = "";
        }
    }
    if (button("Back", 100, 270, 120))
        currentScreen = SCREEN_MAIN;
}
//ATTENDANT SCREEN
// Blocks or unblocks ONE bay through a pointer to it
void toggleBay(int *bay, int row)
{
    if (*bay == SLOT_OCCUPIED)
        message = "A car is parked there - cannot block it.";
    else if (*bay == SLOT_BLOCKED)
        *bay = emptyValue(row);                  // unblock
    else
        *bay = SLOT_BLOCKED;                     // block
}
void drawAttendantScreen()
{
    drawTitle("Attendant Mode");
    // Live occupancy (4 answers come back by reference)
    int freeStd, freeDis, taken, blocked;
    countSlots(parkingGrid, freeStd, freeDis, taken, blocked);
    string stats = "Free: " + to_string(freeStd) + " standard, " + to_string(freeDis) + " disabled   Occupied: "
                 + to_string(taken) + "   Blocked: " + to_string(blocked) + "   Money: " + moneyText(lotRevenue);
    DrawText(stats.c_str(), MAP_X, 70, 20, DARKBLUE);
    // Rates: -10 / +10 buttons
    DrawText(("Standard " + moneyText(standardRate)).c_str(), MAP_X, 112, 22, BLACK);
    if (button("-10", 280, 100, 60) && standardRate > 10)
        standardRate = standardRate - 10;
    if (button("+10", 350, 100, 60))
        standardRate = standardRate + 10;
    DrawText(("Disabled " + moneyText(disabledRate)).c_str(), 480, 112, 22, BLACK);
    if (button("-10", 680, 100, 60) && disabledRate > 10)
        disabledRate = disabledRate - 10;
    if (button("+10", 750, 100, 60))
        disabledRate = disabledRate + 10;
    // Map: click a bay to block / unblock it
    int row = -1, col = -1;
    if (drawMap(row, col))
        toggleBay(&parkingGrid[row][col], row);  // send the ADDRESS of that bay
    if (button("Save", MAP_X, 500, 110))
    {
        saveData();
        message = "Saved to " + STATE_FILE;
    }
    if (button("Reload", 190, 500, 120))
    {
        loadData();
        message = "Reloaded from " + STATE_FILE;
    }
    if (button("Reset Grid", 320, 500, 160))
    {
        resetGrid(parkingGrid);
        addToLog("RESET | the attendant emptied the car park");
        message = "All bays are empty now.";
    }
    if (button("Records", 490, 500, 130))
    {
        message = "";
        currentScreen = SCREEN_RECORDS;
    }
    if (button("Back", 630, 500, 110))
    {
        saveData();                              // save rate / bay changes
        message = "";
        currentScreen = SCREEN_MAIN;
    }
}
// ------------------------ RECORDS (parked cars) -----------------------
void drawRecordsScreen()
{
    drawTitle("Ticket Records - cars parked now: " + to_string(carCount));
    DrawText("Car No          Slot          Date               Time Booked", 80, 80, 22, DARKBLUE);
    for (int i = 0; i < carCount && i < 14; i++)  // at most 14 lines fit
    {
        DrawText(ticketNumbers[i].c_str(), 80, 115 + i * 30, 20, BLACK);
        DrawText(slotName(assignedSlots[i]).c_str(), 270, 115 + i * 30, 20, BLACK);
        DrawText(entryDates[i].c_str(), 430, 115 + i * 30, 20, BLACK);
        DrawText(timeText(entryTimes[i]).c_str(), 640, 115 + i * 30, 20, BLACK);
    }
    if (button("Back", 80, 560, 120))
        currentScreen = SCREEN_ATTENDANT;
}
int main(){
    InitWindow(SCREEN_W, SCREEN_H, "ParkIt - Car Parking Management System");
    SetTargetFPS(60);                            // the loop runs 60 times a second
    loadData();                                  // load last session's records
    while (running && !WindowShouldClose())      // the EVENT LOOP
    {
        BeginDrawing();
        ClearBackground(RAYWHITE);
        switch (currentScreen)                   // draw the active screen
        {
            case SCREEN_MAIN:      drawMainScreen();      break;   // Part 1
            case SCREEN_ENTRY:     drawEntryScreen();     break;   // Part 2
            case SCREEN_MANUAL:    drawManualScreen();    break;   // Part 2
            case SCREEN_TICKET:    drawTicketScreen();    break;   // Part 2
            case SCREEN_VIEW:      drawViewScreen();      break;   // Part 3
            case SCREEN_EXIT:      drawExitScreen();      break;   // Part 3
            case SCREEN_CALC:      drawCalcScreen();      break;   // Part 3
            case SCREEN_RECEIPT:   drawReceiptScreen();   break;   // Part 3
            case SCREEN_PIN:       drawPinScreen();       break;   // Part 4
            case SCREEN_ATTENDANT: drawAttendantScreen(); break;   // Part 4
            case SCREEN_RECORDS:   drawRecordsScreen();   break;   // Part 4
        }
        if (message != "" && currentScreen != SCREEN_MAIN)
            DrawText(message.c_str(), 20, 610, 22, MAROON);   // message line
        EndDrawing();
    }
    saveData();                                  // save before closing
    CloseWindow();
    return 0;
}