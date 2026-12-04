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
int main(){
    cout << "Zohair's file"<<endl;
    return 0;
}