#include <iostream>
using namespace std;

#include "raylib.h"     // graphics library: window, shapes, text, mouse, keys
#include <fstream>      // ifstream / ofstream (file handling)
#include <string>       // string (text)
#include <ctime>        // time(), localtime()  (date and time)
using namespace std;

// Constants
const int SCREEN_W = 1000;           // window width  (pixels)
const int ROWS = 5;                  // parking rows    R1 .. R5
const int COLS = 10;                 // parking columns C1 .. C10
const int MAX_CARS = 50;             // 5 x 10 bays = at most 50 cars
const int SLOT_VACANT   = 0;         // free standard bay  (green)
const int SLOT_OCCUPIED = 1;         // a car is parked    (red)
const int SLOT_DISABLED = 2;         // free disabled bay  (blue) - row R1 only
const int MAP_X = 70;                // left edge of the map
const int SCREEN_MAIN      = 0;      // welcome screen
const int SCREEN_ENTRY     = 1;      // type car number, choose auto / manual
const int SCREEN_MANUAL    = 2;      // click a bay on the map
const int SCREEN_TICKET    = 3;      // 10-second ticket
const int SHOW_SECONDS = 10;         // ticket and receipt stay 10 seconds

// Global variables
int parkingGrid[ROWS][COLS];         // 2D array: the whole car park
string ticketNumbers[MAX_CARS];      // car number = ticket number, e.g. ABC-123
int    assignedSlots[MAX_CARS];      // slot number = row * COLS + col
time_t entryTimes[MAX_CARS];         // time the car parked (seconds)
string entryDates[MAX_CARS];         // date the car parked, e.g. 03/12/2026
int    carCount = 0;                 // how many cars are parked now
int    currentScreen = SCREEN_MAIN;  // which screen is showing
string typed         = "";           // text typed in the current text box
bool   needDisabled  = false;        // driver ticked "I need a disabled bay"
string message       = "";           // message shown at the bottom

// Helper functions 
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

// time -> "03/12/2026"
string dateText(time_t value)
{
    tm *t = localtime(&value);               // pointer to day, month, year ...
    return twoDigits(t->tm_mday) + "/" + twoDigits(t->tm_mon + 1) + "/" + to_string(t->tm_year + 1900);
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

int    shownTicket = -1;             // index of the car whose ticket is shown
time_t ticketStart = 0;              // when the ticket appeared

int    shownTicket = -1;             // index of the car whose ticket is shown
time_t ticketStart = 0;              // when the ticket appeared


// Is this car already parked?  Uses pointer arithmetic: *(ticketPtr + i)
bool isAlreadyParked(string car)
{
    string *ticketPtr = ticketNumbers;           // points to ticketNumbers[0]
    for (int i = 0; i < carCount; i++)
    {
        if (*(ticketPtr + i) == car)             // same as ticketNumbers[i]
            return true;
    }
    return false;
}

// Checks the typed car number. Sets a message and returns false if wrong.
bool checkCarNumber(string car)
{
    if (car.length() < 3)
    {
        message = "Please type a car number (at least 3 characters).";
        return false;
    }
    else if (isAlreadyParked(car))
    {
        message = "Car " + car + " is already parked here!";
        return false;
    }
    else if (carCount >= MAX_CARS)
    {
        message = "Sorry, the car park is FULL.";
        return false;
    }
    return true;
}

// Checks bay (row, col). If it is not the wanted kind, the function calls
// itself for the next bay. The answer comes back through r and c.
bool findNearestSlot(int grid[][COLS], int row, int col, bool isDisabled, int &r, int &c)
{
    if (row >= ROWS)                             // Base Case 1: past the last row
        return false;                            //   nothing found

    if (col >= COLS)                             // end of this row -> next row
        return findNearestSlot(grid, row + 1, 0, isDisabled, r, c);

    int wanted = SLOT_VACANT;
    if (isDisabled)
        wanted = SLOT_DISABLED;

    if (grid[row][col] == wanted)                // Base Case 2: found one
    {
        r = row;
        c = col;
        return true;
    }
    return findNearestSlot(grid, row, col + 1, isDisabled, r, c);   // Recursive Case
}

// Booking Part
// Shows a ticket for 10 seconds 
void showTicket(int index) {
    shownTicket = index;
    ticketStart = time(0);
    currentScreen = SCREEN_TICKET;
}

// Stores the car in the 4 parallel arrays (through pointers) and locks the bay
void bookSlot(int row, int col) {
    time_t now = time(0);                        // automatic time stamp
    int index = carCount;                        // new car goes at the end

    string *ticketPtr = ticketNumbers;
    int    *slotPtr   = assignedSlots;
    time_t *timePtr   = entryTimes;
    string *datePtr   = entryDates;

    *(ticketPtr + index) = typed;                // car number = ticket number
    *(slotPtr + index)   = row * COLS + col;
    *(timePtr + index)   = now;
    *(datePtr + index)   = dateText(now);
    carCount++;

    parkingGrid[row][col] = SLOT_OCCUPIED;       // the bay turns red
    addToLog("ENTRY | " + typed + " | " + slotName(row * COLS + col) + " | " + dateText(now) + " " + timeText(now));
    saveData();
    message = "";
    showTicket(index);
}

// Entry Screen
void drawEntryScreen(){
    drawTitle("Driver Entry");
    DrawText("Type your car number (e.g. ABC-123):", 100, 90, 24, BLACK);
    readKeys(typed, 10);
    drawTextBox(100, 130, typed);

    // Checkbox: "I need a disabled bay"
    DrawRectangle(100, 200, 30, 30, WHITE);
    DrawRectangleLines(100, 200, 30, 30, BLACK);
    if (needDisabled){
        DrawText("X", 108, 203, 26, BLUE);    // ticked
    }       

    DrawText("I need a disabled bay (click the box)", 145, 205, 22, BLACK);

    if (isMouseOver(100, 200, 30, 30) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
        needDisabled = !needDisabled;            // tick / untick
    }
    
    if (button("Automatic Slot Allocation", 100, 270, 330)){
        if (checkCarNumber(typed)){
            int r = -1, c = -1;
            bool found = false;
            if (needDisabled)
                found = findNearestSlot(parkingGrid, 0, 0, true, r, c);   // disabled first
            if (!found)
                found = findNearestSlot(parkingGrid, 0, 0, false, r, c);  // then standard
            if (found)
                bookSlot(r, c);
            else
                message = "Sorry, no free bay right now.";
        }
    }

    if (button("Manual Slot Selection", 460, 270, 300)){
        if (checkCarNumber(typed)){
            message = "";
            currentScreen = SCREEN_MANUAL;
        }
    }

    if (button("Back", 100, 350, 120)){
        currentScreen = SCREEN_MAIN;
    }  
}

// Manual slot slection
void drawManualScreen(){
    drawTitle("Manual Slot Selection - car " + typed);
    DrawText("Click a GREEN bay (or a BLUE bay if you need a disabled bay).", MAP_X, 100, 22, BLACK);

    int row = -1, col = -1;
    if (drawMap(row, col)){
        int value = parkingGrid[row][col];
        if (value == SLOT_VACANT)
            bookSlot(row, col);
        else if (value == SLOT_DISABLED && needDisabled)
            bookSlot(row, col);
        else if (value == SLOT_DISABLED)
            message = "Blue bays are for disabled drivers only.";
        else if (value == SLOT_OCCUPIED)
            message = "That bay is already taken.";
        else
            message = "That bay is blocked for maintenance.";
    }

    if (button("Back", MAP_X, 500, 120)){
        currentScreen = SCREEN_ENTRY;
    }
}

// 10 second ticket display
void drawTicketScreen(){
    int secondsLeft = SHOW_SECONDS - (int)(time(0) - ticketStart);
    if (secondsLeft <= 0 || shownTicket < 0 || shownTicket >= carCount){
        currentScreen = SCREEN_MAIN;             // time is up (or no ticket)
        return;
    }

    drawTitle("Your Parking Ticket - please take a photo!");
    int i = shownTicket;
    DrawRectangle(250, 100, 500, 280, RAYWHITE);
    DrawRectangleLines(250, 100, 500, 280, BLACK);
    DrawText("PARKIT PARKING TICKET", 330, 120, 28, DARKBLUE);
    DrawText(("Ticket / Car No:  " + ticketNumbers[i]).c_str(), 280, 180, 24, BLACK);
    DrawText(("Slot Number:  " + slotName(assignedSlots[i])).c_str(), 280, 225, 24, BLACK);
    DrawText(("Time Booked:  " + timeText(entryTimes[i])).c_str(), 280, 270, 24, BLACK);
    DrawText(("Date:  " + entryDates[i]).c_str(), 280, 315, 24, BLACK);

    DrawText(("Back to the menu in " + to_string(secondsLeft) + " seconds").c_str(), 300, 410, 24, MAROON);
}

int main(){

    return 0;
}