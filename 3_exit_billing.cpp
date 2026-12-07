#include <iostream>
using namespace std;

#include "raylib.h"     // graphics library: window, shapes, text, mouse, keys
#include <fstream>      // ifstream / ofstream (file handling)
#include <string>       // string (text)
#include <ctime>        // time(), localtime()  (date and time)
using namespace std;

// Global Constants 
const int SCREEN_W = 1000;           // window width  (pixels)
const int ROWS = 5;                  // parking rows    R1 .. R5
const int COLS = 10;                 // parking columns C1 .. C10
const int MAX_CARS = 50;             // 5 x 10 bays = at most 50 cars
const int SLOT_VACANT   = 0;         // free standard bay  (green)
const int SLOT_DISABLED = 2;         // free disabled bay  (blue) - row R1 only
const int MAP_X = 70;                // left edge of the map
const int SCREEN_MAIN      = 0;      // welcome screen
const int SCREEN_CALC      = 6;      // "Calculating fare..."
const int SCREEN_RECEIPT   = 7;      // final bill (10 seconds)
const int SHOW_SECONDS = 10;         // ticket and receipt stay 10 seconds
const int CALC_SECONDS = 3;          // "Calculating fare..." stays 3 seconds
const int SECONDS_PER_HOUR = 3600;   // set to 60 while testing (1 min = 1 hour)

// Global variables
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
string typed         = "";           // text typed in the current text box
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

int    leavingCar = -1;              // index of the car that is leaving
time_t calcStart  = 0;               // when "Calculating fare..." started
time_t receiptStart = 0;             // when the receipt appeared
// The bill is copied here, because the car is removed from the arrays first.
string billCar, billSlot, billDate, billBooked, billExit;
int    billHours = 0;
double billFare  = 0;

int findCar(string car)
{
    string *ticketPtr = ticketNumbers;           // start at ticketNumbers[0]
    for (int i = 0; i < carCount; i++)
    {
        if (*ticketPtr == car)
            return i;
        ticketPtr++;                             // move to the next car
    }
    return -1;
}

// Returns the index of the car parked in this slot, or -1
int findCarInSlot(int slot)
{
    int *slotPtr = assignedSlots;
    for (int i = 0; i < carCount; i++)
    {
        if (*slotPtr == slot)
            return i;
        slotPtr++;
    }
    return -1;
}

// Removes a car: every car after it moves one place to the left
void removeCar(int index)
{
    for (int i = index; i < carCount - 1; i++)
    {
        ticketNumbers[i] = ticketNumbers[i + 1];
        assignedSlots[i] = assignedSlots[i + 1];
        entryTimes[i]    = entryTimes[i + 1];
        entryDates[i]    = entryDates[i + 1];
    }
    carCount--;
}
// FARES: two price rules with the SAME shape (for the function pointer)
double standardFare(double hours, double rate)
{
    return hours * rate;
}

double disabledFare(double hours, double rate)   // never more than 8 hours
{
    if (hours > 8)
        hours = 8;
    return hours * rate;
}

// Every started hour is charged, minimum 1 hour (entry, exit: by value)
int billedHours(time_t entry, time_t exit)
{
    int seconds = (int)(exit - entry);
    int hours = seconds / SECONDS_PER_HOUR;
    if (seconds % SECONDS_PER_HOUR > 0)
        hours++;
    if (hours < 1)
        hours = 1;
    return hours;
}

// hours, disabledBay: pass by value.  totalRevenue: pass by reference.
double calculateFare(int hours, bool disabledBay, double &totalRevenue)
{
    double (*calcRatePtr)(double, double);       // FUNCTION POINTER
    double rate;
    if (disabledBay)
    {
        calcRatePtr = disabledFare;
        rate = disabledRate;
    }
    else
    {
        calcRatePtr = standardFare;
        rate = standardRate;
    }
    double fare = calcRatePtr(hours, rate);      // call through the pointer
    totalRevenue = totalRevenue + fare;          // changes the real lotRevenue
    return fare;
}

// View Ticket Functions
void drawViewScreen()
{
    drawTitle("View Ticket");
    DrawText("Type your ticket number (your car number):", 100, 90, 24, BLACK);
    readKeys(typed, 10);
    drawTextBox(100, 130, typed);
    if (button("Show My Ticket", 100, 200, 220))
    {
        int index = findCar(typed);
        if (typed == "")
            message = "Please type your car number first.";
        else if (index == -1)
            message = "No ticket found for " + typed + ".";
        else
            showTicket(index);                   // the same 10-second ticket (Part 2)
    }
    if (button("Back", 100, 270, 120))
        currentScreen = SCREEN_MAIN;
}
// Driver Exit Functions
void startExit(int index)
{
    leavingCar = index;
    calcStart = time(0);
    message = "";
    currentScreen = SCREEN_CALC;
}

void drawExitScreen()
{
    drawTitle("Driver Exit - type your car number OR click your red bay");
    readKeys(typed, 10);
    drawTextBox(MAP_X, 85, typed);
    if (button("Exit and Pay", MAP_X + 320, 85, 200))
    {
        int index = findCar(typed);
        if (typed == "")
            message = "Please type your car number first.";
        else if (index == -1)
            message = "No parked car with number " + typed + ".";
        else
            startExit(index);
    }
    int row = -1, col = -1;
    if (drawMap(row, col))
    {
        int index = findCarInSlot(row * COLS + col);
        if (index == -1)
            message = "Please click a RED (occupied) bay.";
        else
            startExit(index);
    }
    if (button("Back", MAP_X, 500, 120))
        currentScreen = SCREEN_MAIN;
}

// "Calculating fare" screen
void drawCalcScreen(){
    drawTitle("Driver Exit");
    DrawText("Calculating fare...", 330, 250, 40, DARKBLUE);
    if (time(0) - calcStart < CALC_SECONDS)
        return;                                  // keep showing for 3 seconds
    // The 3 seconds are over: make the bill
    int i = leavingCar;
    time_t exitTime = time(0);                   // automatic exit time
    int row = assignedSlots[i] / COLS;
    int col = assignedSlots[i] % COLS;
    billCar    = ticketNumbers[i];
    billSlot   = slotName(assignedSlots[i]);
    billDate   = entryDates[i];
    billBooked = timeText(entryTimes[i]);
    billExit   = timeText(exitTime);
    billHours  = billedHours(entryTimes[i], exitTime);
    billFare   = calculateFare(billHours, row == 0, lotRevenue);
    parkingGrid[row][col] = emptyValue(row);     // free the bay (green or blue again)
    removeCar(i);
    addToLog("EXIT  | " + billCar + " | " + billSlot + " | " + billDate + " " + billBooked + " -> " + billExit + " | " + moneyText(billFare));
    saveData();
    receiptStart = time(0);
    currentScreen = SCREEN_RECEIPT;
}

// Final Receipt (10 Seconds)
void drawReceiptScreen(){
    int secondsLeft = SHOW_SECONDS - (int)(time(0) - receiptStart);
    if (secondsLeft <= 0){
        currentScreen = SCREEN_MAIN;
        return;
    }

    drawTitle("Final Receipt");

    string lines[7] = { "Ticket / Car No:  " + billCar, "Slot No:  " + billSlot,
                        "Date:  " + billDate, "Time Booked:  " + billBooked,
                        "Exit Time:  " + billExit, "Hours Billed:  " + to_string(billHours),
                        "TOTAL FARE:  " + moneyText(billFare) };
    for (int i = 0; i < 7; i++){
        DrawText(lines[i].c_str(), 280, 90 + i * 45, 26, BLACK);
    }

    DrawText("Thank you for parking with ParkIt!", 250, 420, 30, DARKGREEN);

    DrawText(("Back to the menu in " + to_string(secondsLeft) + " seconds").c_str(), 300, 470, 22, MAROON);

    if (button("Done", 430, 520, 120)){
        currentScreen = SCREEN_MAIN;
    }
}

int main(){
    cout << "Muhammad's file"<<endl;
    return 0;
}