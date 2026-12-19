#include "raylib.h"     // graphics library: window, shapes, text, mouse, keys
#include <fstream>      // ifstream / ofstream (file handling)
#include <string>       // string (text)
#include <ctime>        // time(), localtime()  (date and time)
using namespace std;

// CONSTANTS
const int SCREEN_W = 1000;           // window width  (pixels)
const int SCREEN_H = 650;            // window height (pixels)

const int ROWS = 5;                  // parking rows    R1 .. R5
const int COLS = 10;                 // parking columns C1 .. C10
const int MAX_CARS = 50;             // 5 x 10 bays = at most 50 cars

// Codes stored inside parkingGrid[][]
const int SLOT_BLOCKED  = -1;        // maintenance        (gray)
const int SLOT_VACANT   = 0;         // free standard bay  (green)
const int SLOT_OCCUPIED = 1;         // a car is parked    (red)
const int SLOT_DISABLED = 2;         // free disabled bay  (blue) - row R1 only

// Where the parking map is drawn (the same place on every screen)
const int MAP_X = 70;                // left edge of the map
const int MAP_Y = 170;               // top edge of the map
const int BAY_W = 80;                // width of one bay
const int BAY_H = 50;                // height of one bay
const int GAP   = 6;                 // space between two bays

// Screen numbers: currentScreen holds one of these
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

const int SHOW_SECONDS = 10;         // ticket and receipt stay 10 seconds
const int CALC_SECONDS = 3;          // "Calculating fare..." stays 3 seconds
const int SECONDS_PER_HOUR = 3600;   // set to 60 while testing (1 min = 1 hour)
const string PIN = "1234";           // attendant password
const string STATE_FILE = "parking_state.txt";
const string LOG_FILE   = "tickets_log.txt";

// GLOBAL VARIABLES
int parkingGrid[ROWS][COLS];         // 2D array: the whole car park

// Parallel 1D arrays: index i in all four arrays = the SAME car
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
bool   needDisabled  = false;        // driver ticked "I need a disabled bay"
string message       = "";           // message shown at the bottom



// true if the mouse is inside the rectangle (x, y, w, h)
bool isMouseOver(int x, int y, int w, int h){
    int mx = GetMouseX();
    int my = GetMouseY();
    if (mx >= x && mx <= x + w && my >= y && my <= y + h)  // checking if the coordinates lies inside the defined boundries
        return true;             
    else
        return false;
}

// Draws a button (w pixels wide). Returns true when it is clicked.
bool button(string text, int x, int y, int w){  // x and y are position of the width
    DrawRectangle(x, y, w, 45, DARKBLUE);       // Draws the button which is a dark blue rectangle w pixel wide and 45 pixels tall
    DrawText(text.c_str(), x + 12, y + 12, 22, WHITE);  // turns string text from c++ into plain text form raylib needs
    if (isMouseOver(x, y, w, 45) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) // checks if mouse is hovering and was pressed on this frame
        return true;
    else
        return false;
}

// Dark blue title bar at the top of a screen
void drawTitle(string title){   // takes the title text
    DrawRectangle(0, 0, SCREEN_W, 60, DARKBLUE);  // draws a rectangle starting from the top (0,0) 
    DrawText(title.c_str(), 20, 15, 30, WHITE);   // writes the title in white in size 30
}

// White text box showing 'text' with a cursor "_"
void drawTextBox(int x, int y, string text){
    DrawRectangle(x, y, 300, 45, WHITE);
    DrawRectangleLines(x, y, 300, 45, BLACK);
    DrawText((text + "_").c_str(), x + 10, y + 10, 26, BLACK);
}

// Adds typed keys to 'text' (pass by reference). Letters become capitals.
// Only letters, digits and '-' are allowed. Backspace deletes.
void readKeys(string &text, int maxLength){
    int key = GetCharPressed();              // 0 = no key typed
    while (key > 0){
        if (key >= 'a' && key <= 'z')
            key = key - 32;                  // small letter -> capital letter
        bool allowed = (key >= 'A' && key <= 'Z') || (key >= '0' && key <= '9') || key == '-';
        int length = text.length();
        if (allowed && length < maxLength)
            text = text + (char)key;
        key = GetCharPressed();              // next key (if any)
    }
    if (IsKeyPressed(KEY_BACKSPACE) && text.length() > 0){
        text.erase(text.length() - 1);       // delete the last character
    }
}

// 7 -> "07"
string twoDigits(int number){
    if (number < 10)   // if the number is below 10, then just put a 0 infront of it after turning it into string
        return "0" + to_string(number);
    else
        return to_string(number);
}

// time -> "03/12/2026"
string dateText(time_t value){
    tm *t = localtime(&value);               // pointer to day, month, year ...
    return twoDigits(t->tm_mday) + "/" + twoDigits(t->tm_mon + 1) + "/" + to_string(t->tm_year + 1900);
}

// time -> "14:05:09"
string timeText(time_t value){
    tm *t = localtime(&value);
    return twoDigits(t->tm_hour) + ":" + twoDigits(t->tm_min) + ":" + twoDigits(t->tm_sec);
}

// slot number (0 .. 49) -> "R1-C1" .. "R5-C10"
string slotName(int slot){
    int row = slot / COLS;
    int col = slot % COLS;
    return "R" + to_string(row + 1) + "-C" + to_string(col + 1);
}

// 150 -> "Rs. 150"
string moneyText(double amount){
    return "Rs. " + to_string((int)amount); // "int" drops the decimals and to_string turns it into text
}

// What an EMPTY bay looks like: row 0 (R1) = disabled, other rows = standard
int emptyValue(int row){
    if (row == 0)
        return SLOT_DISABLED;  // an empty bay in row 0 should be blue (disabled parking)
    else
        return SLOT_VACANT;   // any other vacant row will be green (standard parking)
}

// PROTOTYPES (so any part can call a function written in a later part) 

void drawMainScreen();
bool drawMap(int &row, int &col);
void countSlots(int grid[][COLS], int &freeStd, int &freeDis, int &taken, int &blocked);
void resetGrid(int grid[][COLS]);

void drawEntryScreen();
void drawManualScreen();
void drawTicketScreen();
void showTicket(int index);

void drawViewScreen();
void drawExitScreen();
void drawCalcScreen();
void drawReceiptScreen();

void saveData();
bool loadData();
void addToLog(string line);
void drawPinScreen();
void drawAttendantScreen();
void drawRecordsScreen();

// Menu handlers
// Each one clears the old text/message and then opens a screen

void openEntry() {
    typed = "";
    message = "";
    needDisabled = false;
    currentScreen = SCREEN_ENTRY;
}

void openExit() {
    typed = "";
    message = "";
    currentScreen = SCREEN_EXIT;
}

void openView() {
    typed = "";
    message = "";
    currentScreen = SCREEN_VIEW;
}

void openAttendant() {
    typed = "";
    message = "";
    currentScreen = SCREEN_PIN;
}

// Array of Function Pointers: menuHandlers[0]() runs openEntry(), and so on
void (*menuHandlers[4])() = {openEntry,openExit,openView,openAttendant};

// Drawing Welcome Screen
void drawMainScreen() {
    drawTitle("Welcome to ParkIt - Car Parking System");

    // Live hourly rates
    DrawText("HOURLY PARKING RATES", 60, 100, 26, DARKBLUE);
    DrawText(("Standard bay:  " + moneyText(standardRate) + " / hour").c_str(), 60, 150, 24, DARKGREEN);
    DrawText(("Disabled bay (row R1):  " + moneyText(disabledRate) + " / hour").c_str(), 60, 190, 24, BLUE);

    // How many bays are free right now
    int freeStd, freeDis, taken, blocked;
    countSlots(parkingGrid, freeStd, freeDis, taken, blocked);
    DrawText(("Free bays:  " + to_string(freeStd) + " standard,  " + to_string(freeDis) + " disabled").c_str(), 60, 250, 22, BLACK);

    // Live date and time
    time_t now = time(0);
    DrawText((dateText(now) + "   " + timeText(now)).c_str(), 60, 300, 22, GRAY);

    // The 5 menu buttons
    string labels[5] = {"Driver Entry","Driver Exit","View Ticket","Attendant Mode","Quit"};
    int clicked = -1;                            // -1 = nothing clicked

    // Loops runs for each button (0 to 4 for each label)
    for (int i = 0; i < 5; i++) {
        if (button(labels[i], 620, 100 + i * 70, 300))
            clicked = i;       // a variable to store the index of the button clicked
    }

    switch (clicked) {
        case 0:                                 // all modes from 0 to 3 follows the same statement, so I just write it once
        case 1:
        case 2:
        case 3:
            menuHandlers[clicked]();             // call through the function pointer
            break;
        case 4:
            running = false;                     // Quit: main() stops the loop
            break;
        default:
            break;                               // no button clicked
    }
}

// The Parking Map
// Colour of a bay, chosen from its code
Color bayColor(int value) {
    switch (value) {
        case SLOT_VACANT:   return DARKGREEN;
        case SLOT_OCCUPIED: return RED;
        case SLOT_DISABLED: return BLUE;
        default:            return GRAY;         // SLOT_BLOCKED
    }
}

// Draws all 50 bays. If a bay is clicked, its row and column are sent
// back through row and col (pass by reference) and true is returned.
bool drawMap(int &row, int &col){
    bool clicked = false;
    int *ptr = &parkingGrid[0][0];               // address of the first bay

    for (int i = 0; i < ROWS * COLS; i++){        // one loop over all 50 bays
        int value = *ptr;                        // read the bay through the pointer
        ptr++;                                   // move to the next bay

        // For naming convention
        int r = i / COLS;                        // which row this bay is in
        int c = i % COLS;                        // which column this bay is in

        int x = MAP_X + c * (BAY_W + GAP);
        int y = MAP_Y + r * (BAY_H + GAP);
        DrawRectangle(x, y, BAY_W, BAY_H, bayColor(value));
        string name = "R" + to_string(r + 1) + "-C" + to_string(c + 1);
        DrawText(name.c_str(), x + 8, y + 15, 18, WHITE);

        if (isMouseOver(x, y, BAY_W, BAY_H) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
            row = r;
            col = c;
            clicked = true;
        }
    }

    // Colour key under the map
    DrawText("Green = Open    Blue = Disabled    Red = Occupied    Gray = Blocked", MAP_X, 455, 20, BLACK);
    return clicked;
}

// Counts each kind of bay. One pointer walks over all 50 bays, because a
// 2D array is stored in memory as one long line. Results: by reference.
void countSlots(int grid[][COLS], int &freeStd, int &freeDis, int &taken, int &blocked){ // This Function is to display availability of slots on screen
    freeStd = 0;
    freeDis = 0;
    taken = 0;
    blocked = 0;

    int *ptr = &grid[0][0];                      // address of the first bay
    for (int i = 0; i < ROWS * COLS; i++) {
        // Check for the availability of each bay using it's color code (0,1,2)
        if (*ptr == SLOT_VACANT){               
            freeStd++;
        } else if (*ptr == SLOT_DISABLED){
            freeDis++;
        } else if (*ptr == SLOT_OCCUPIED){
            taken++;
        } else
            blocked++;
        ptr++;                                   // next bay
    }
}

// Empties the whole car park (function that receives an array)
void resetGrid(int grid[][COLS]){    // This function is used by the attendant to reset the whole parking lor
    for (int r = 0; r < ROWS; r++){  
        for (int c = 0; c < COLS; c++)  // Row 1 becomes blue (disabled parking) and all other rows become green (standard parking)
            grid[r][c] = emptyValue(r);
    }
    // no cars parked anymore
    carCount = 0;            // Old values left in 4 arrays remain there but they no longer count, and for new car from now onwards car details are overwritten                

}

// -----Car number entry, automatic (recursive) or manual slot choice, booking the bay and the 10-second ticket-----

int    shownTicket = -1;             // index of the car whose ticket is shown
time_t ticketStart = 0;              // when the ticket appeared

// Is this car already parked?  Uses pointer arithmetic: *(ticketPtr + i)
bool isAlreadyParked(string car) {
    string *ticketPtr = ticketNumbers;           // points to ticketNumbers[0]
    for (int i = 0; i < carCount; i++) {
        if (*(ticketPtr + i) == car)             // same as ticketNumbers[i]
            return true;
    }
    return false;
}

// Checks the typed car number. Sets a message and returns false if wrong.
bool checkCarNumber(string car) {
    if (car.length() < 3) {
        message = "Please type a car number (at least 3 characters).";
        return false;
    }
    else if (isAlreadyParked(car)) {
        message = "Car " + car + " is already parked here!";
        return false;
    }
    else if (carCount >= MAX_CARS) {
        message = "Sorry, the car park is FULL.";
        return false;
    }
    return true;
}

// Checks bay (row, col). If it is not the wanted kind, the function calls
// ITSELF for the next bay. The answer comes back through r and c.
bool findNearestSlot(int grid[][COLS], int row, int col, bool isDisabled, int &r, int &c) {
    if (row >= ROWS) {                            // BASE CASE 1: past the last row
        return false;                            // nothing found
    }
    if (col >= COLS) {                            // end of this row now next row
        return findNearestSlot(grid, row + 1, 0, isDisabled, r, c);
    }
    int wanted = SLOT_VACANT;                    // a Green Bay
    if (isDisabled) {                              // Checks for disabled parking
        wanted = SLOT_DISABLED;                  // Otherwise turns it disabled (Blue Bay)
    }
    if (grid[row][col] == wanted){                // BASE CASE 2: found one
        r = row;                                 // Now pass it to the by ref value
        c = col;
        return true;
    }
    return findNearestSlot(grid, row, col + 1, isDisabled, r, c);   // RECURSIVE CASE
}

// Shows a ticket for 10 seconds (Part 3 also uses this for "View Ticket")
void showTicket(int index){
    shownTicket = index;       // remember whose ticket to show
    ticketStart = time(0);     // Fetches the current computer time
    currentScreen = SCREEN_TICKET;
}

// Stores the car in the 4 parallel arrays (through pointers) and locks the bay
void bookSlot(int row, int col){
    time_t now = time(0);                        // automatic time stamp
    int index = carCount;                        // new car goes at the end

    string *ticketPtr = ticketNumbers;
    int    *slotPtr   = assignedSlots;
    time_t *timePtr   = entryTimes;
    string *datePtr   = entryDates;

    *(ticketPtr + index) = typed;                // holds car number = ticket number (global variable)
    *(slotPtr + index)   = row * COLS + col;     // Slot number goes form 0-49 (if row 3 (index = 2), col 2 (index = 1) then bay num: 2*10 + 1 = 21)
    *(timePtr + index)   = now;
    *(datePtr + index)   = dateText(now);
    carCount++;

    parkingGrid[row][col] = SLOT_OCCUPIED;       // the bay turns red
    addToLog("ENTRY | " + typed + " | " + slotName(row * COLS + col) + " | " + dateText(now) + " " + timeText(now));
    saveData();
    message = "";
    showTicket(index);
}

void drawEntryScreen(){
    drawTitle("Driver Entry");
    DrawText("Type your car number (e.g. ABC-123):", 100, 90, 24, BLACK);
    readKeys(typed, 10);
    drawTextBox(100, 130, typed);

    // Checkbox: "I need a disabled bay"
    DrawRectangle(100, 200, 30, 30, WHITE);
    DrawRectangleLines(100, 200, 30, 30, BLACK);
    if (needDisabled){
        DrawText("X", 108, 203, 26, BLUE);       // ticked
    }
    DrawText("I need a disabled bay (click the box)", 145, 205, 22, BLACK);
    if (isMouseOver(100, 200, 30, 30) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
        needDisabled = !needDisabled;            // tick / untick
    }

    if (button("Automatic Slot Allocation", 100, 270, 330)){
        if (checkCarNumber(typed)){
            int r = -1, c = -1;
            bool found = false;
            if (needDisabled){
                found = findNearestSlot(parkingGrid, 0, 0, true, r, c);   // disabled first
            }
            if (!found){
                found = findNearestSlot(parkingGrid, 0, 0, false, r, c);  // then standard
            }
            if (found){
                bookSlot(r, c);
            } else {
                message = "Sorry, no free bay right now.";
            }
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

void drawManualScreen(){
    drawTitle("Manual Slot Selection - car " + typed);
    DrawText("Click a GREEN bay (or a BLUE bay if you need a disabled bay).", MAP_X, 100, 22, BLACK);

    int row = -1, col = -1;
    if (drawMap(row, col)){
        int value = parkingGrid[row][col];    // "value" stores what was clicked by the user
        // it now checks that "value" against whether it is occupied or not and then book's slot or shows error message accordingly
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


void drawTicketScreen(){
    // "SHOW_SECONDS global constant set to 10"
    int secondsLeft = SHOW_SECONDS - (int)(time(0) - ticketStart);  // "ticketStart" is saved by showTicket()    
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

    DrawText(("Back to the menu in " + to_string(secondsLeft) + " seconds").c_str(), 300, 410, 24, MAROON);  // Timer changes as screen is redrawn 60 times a second
}

// -----View Ticket, driver exit, "Calculating fare...", fare and receipt-----
int    leavingCar = -1;              // index of the car that is leaving
time_t calcStart  = 0;               // when "Calculating fare..." started
time_t receiptStart = 0;             // when the receipt appeared
// The bill is copied here, because the car is removed from the arrays first.
string billCar, billSlot, billDate, billBooked, billExit;
int    billHours = 0;
double billFare  = 0;

// the driver types in their car number and click's "Exit and Pay" or if driver want's to view ticket
int findCar(string car){
    string *ticketPtr = ticketNumbers;           // start at ticketNumbers[0]
    for (int i = 0; i < carCount; i++){
        if (*ticketPtr == car)
            return i;
        ticketPtr++;                             // move to the next car
    }
    return -1;
}

// Or the driver clicks the bay instead at "Driver Exit"
int findCarInSlot(int slot){
    int *slotPtr = assignedSlots;
    for (int i = 0; i < carCount; i++){
        if (*slotPtr == slot)
            return i;
        slotPtr++;
    }
    return -1;
}

// Removes a car: every car after it moves one place to the left
void removeCar(int index){
    for (int i = index; i < carCount - 1; i++){
        ticketNumbers[i] = ticketNumbers[i + 1];
        assignedSlots[i] = assignedSlots[i + 1];
        entryTimes[i]    = entryTimes[i + 1];
        entryDates[i]    = entryDates[i + 1];
    }
    carCount--;
}

double standardFare(double hours, double rate){
    return hours * rate;
}

double disabledFare(double hours, double rate){   // never more than 8 hours
    if (hours > 8)
        hours = 8;
    return hours * rate;
}

// Every started hour is charged, minimum 1 hour (entry, exit: by value)
int billedHours(time_t entry, time_t exit) {
    int seconds = (int)(exit - entry);
    int hours = seconds / SECONDS_PER_HOUR;
    if (seconds % SECONDS_PER_HOUR > 0){
        hours++;
    }
    if (hours < 1){
        hours = 1;
    }
    return hours;
}

// hours, disabledBay: pass by value.  totalRevenue: pass by reference.
double calculateFare(int hours, bool disabledBay, double &totalRevenue){
    double (*calcRatePtr)(double, double);       // FUNCTION POINTER
    double rate;
    if (disabledBay){
        calcRatePtr = disabledFare;
        rate = disabledRate;
    } else {
        calcRatePtr = standardFare;
        rate = standardRate;
    }
    double fare = calcRatePtr(hours, rate);      // call through the pointer
    totalRevenue = totalRevenue + fare;          // changes the real lotRevenue
    return fare;
}

//                                                 View ticket screen
void drawViewScreen(){
    drawTitle("View Ticket");
    DrawText("Type your ticket number (your car number):", 100, 90, 24, BLACK);
    readKeys(typed, 10);
    drawTextBox(100, 130, typed);
    if (button("Show My Ticket", 100, 200, 220)){
        int index = findCar(typed);
        if (typed == "") {
            message = "Please type your car number first.";
        } else if (index == -1) {
            message = "No ticket found for " + typed + ".";

        } else {
            showTicket(index);                   // the same 10-second ticket (Part 2)
        }
    }
    if (button("Back", 100, 270, 120)){
        currentScreen = SCREEN_MAIN;
    }
}

//                                                Driver Exit Screen
void startExit(int index) {
    leavingCar = index;                          // Stores the index of the leaving car in the global variable
    calcStart = time(0);                         // Records the clock right now (to display "Calculating Fare..." for exactly 3 seconds)
    message = "";
    currentScreen = SCREEN_CALC;
}

void drawExitScreen(){
    drawTitle("Driver Exit - type your car number OR click your red bay");
    readKeys(typed, 10);
    drawTextBox(MAP_X, 85, typed);
    if (button("Exit and Pay", MAP_X + 320, 85, 200)){
        int index = findCar(typed);
        if (typed == ""){
            message = "Please type your car number first.";
        } else if (index == -1){
            message = "No parked car with number " + typed + ".";
        } else {
            startExit(index);
        }
    }

    int row = -1, col = -1;
    if (drawMap(row, col)){
        int index = findCarInSlot(row * COLS + col);
        if (index == -1){
            message = "Please click a RED (occupied) bay.";
        } else{
            startExit(index);
        }
    }
    if (button("Back", MAP_X, 500, 120)){
        currentScreen = SCREEN_MAIN;
    }
}

//                                                      Calculating fare screen
void drawCalcScreen(){
    drawTitle("Driver Exit");
    DrawText("Calculating fare...", 330, 250, 40, DARKBLUE);
    if (time(0) - calcStart < CALC_SECONDS){
        return;                                  // keep showing for 3 seconds
    }
    // The 3 seconds are over: make the bill
    int i = leavingCar;
    time_t exitTime = time(0);                   // automatic exit time
    int row = assignedSlots[i] / COLS;
    int col = assignedSlots[i] % COLS;
    billCar = ticketNumbers[i];
    billSlot = slotName(assignedSlots[i]);
    billDate = entryDates[i];
    billBooked = timeText(entryTimes[i]);
    billExit = timeText(exitTime);
    billHours = billedHours(entryTimes[i], exitTime);
    billFare = calculateFare(billHours, row == 0, lotRevenue);
    parkingGrid[row][col] = emptyValue(row);     // free the bay (green or blue again)
    removeCar(i);
    addToLog("EXIT  | " + billCar + " | " + billSlot + " | " + billDate + " " + billBooked + " -> " + billExit + " | " + moneyText(billFare));  // Stored in "tickets_log"
    saveData();
    receiptStart = time(0);          // To show the receipt screen for exactly 10 seconds
    currentScreen = SCREEN_RECEIPT;
}

//                                            Final receipt screen
void drawReceiptScreen() {
    int secondsLeft = SHOW_SECONDS - (int)(time(0) - receiptStart);
    if (secondsLeft <= 0) {
        currentScreen = SCREEN_MAIN;
        return;
    }
    drawTitle("Final Receipt");
    string lines[7] = {"Ticket / Car No:  " + billCar, "Slot No:  " + billSlot,
                        "Date:  " + billDate, "Time Booked:  " + billBooked,
                        "Exit Time:  " + billExit, "Hours Billed:  " + to_string(billHours),
                        "TOTAL FARE:  " + moneyText(billFare)};
    for (int i = 0; i < 7; i++){
        DrawText(lines[i].c_str(), 280, 90 + i * 45, 26, BLACK);  
    }
    DrawText("Thank you for parking with ParkIt!", 250, 420, 30, DARKGREEN);
    DrawText(("Back to the menu in " + to_string(secondsLeft) + " seconds").c_str(), 300, 470, 22, MAROON);
    if (button("Done", 430, 520, 120)){
        currentScreen = SCREEN_MAIN;
    }
}

// Saving/loading files, attendant screens, and main()

// Writes rates, money, the grid and all parked cars to parking_state.txt
void saveData() {
    ofstream file(STATE_FILE);                   // open the file for WRITING
    if (!file){
        return;                                  // could not open it
    }    

    file<<standardRate<<" "<<disabledRate<<" "<<lotRevenue<<endl;
    for (int r = 0; r < ROWS; r++){
        for (int c = 0; c < COLS; c++)
            file << parkingGrid[r][c] << " ";
        file<<endl;
    }
    
    file<<carCount<<endl;

    for (int i = 0; i < carCount; i++)
        file << ticketNumbers[i] << " " << assignedSlots[i] << " " << entryTimes[i] << " " << entryDates[i] << endl;
    file.close();
}

// Reads parking_state.txt back (same order as saveData wrote it).
// Returns false if there is no file yet (first run) -> empty car park.
bool loadData() {
    ifstream file(STATE_FILE);                   // open the file for READING
    if (!file) {
        resetGrid(parkingGrid);
        return false;
    }
    file >> standardRate >> disabledRate >> lotRevenue;
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++){
            file >> parkingGrid[r][c];
        }
    }
    file >> carCount;
    if (carCount < 0 || carCount > MAX_CARS){
        carCount = 0;                            // damaged file: ignore the cars
    }

    for (int i = 0; i < carCount; i++){
        file >> ticketNumbers[i] >> assignedSlots[i] >> entryTimes[i] >> entryDates[i];
    }

    file.close();
    return true;
}

// Adds one line to the END of tickets_log.txt (ios::app = append)
void addToLog(string line){     
    ofstream log(LOG_FILE, ios::app);
    log<<line<<endl;                       // writes entrry, exit or resetting of parking the file
    log.close();
}

// PIN Screen

void drawPinScreen(){
    drawTitle("Attendant Login");
    DrawText("Type the 4-digit PIN:", 100, 90, 24, BLACK);
    readKeys(typed, 4);
    string stars = "";                           // show **** instead of the PIN
    for (int i = 0; i < (int)typed.length(); i++){
        stars = stars + "*";
    }
    drawTextBox(100, 130, stars);
    if (button("Unlock", 100, 200, 140)){
        if (typed == ""){
            message = "Please type the PIN.";
        } else if (typed == PIN) {
            message = "Click a bay to block / unblock it.";
            currentScreen = SCREEN_ATTENDANT;
        } else {
            message = "Wrong PIN!";
            typed = "";
        }
    }
    if (button("Back", 100, 270, 120))
        currentScreen = SCREEN_MAIN;
}

// Drawing attendant screen 

// Blocks or unblocks ONE bay through a pointer to it
void toggleBay(int *bay, int row){
    if (*bay == SLOT_OCCUPIED)
        message = "A car is parked there - cannot block it.";
    else if (*bay == SLOT_BLOCKED)
        *bay = emptyValue(row);                  // unblock
    else
        *bay = SLOT_BLOCKED;                     // block
}

void drawAttendantScreen(){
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
    if (drawMap(row, col)){
        toggleBay(&parkingGrid[row][col], row);  // send the ADDRESS of that bay
    }
    if (button("Save", MAP_X, 500, 110)){
        saveData();
        message = "Saved to " + STATE_FILE;
    }
    if (button("Reload", 190, 500, 120)){
        loadData();
        message = "Reloaded from " + STATE_FILE;
    }
    if (button("Reset Grid", 320, 500, 160)){
        resetGrid(parkingGrid);
        addToLog("RESET | the attendant emptied the car park");
        message = "All bays are empty now.";
    }
    if (button("Records", 490, 500, 130)){
        message = "";
        currentScreen = SCREEN_RECORDS;
    }
    if (button("Back", 630, 500, 110)){
        saveData();                              // save rate / bay changes
        message = "";
        currentScreen = SCREEN_MAIN;
    }
}

// Drawing records screen
void drawRecordsScreen(){
    drawTitle("Ticket Records - cars parked now: " + to_string(carCount));
    DrawText("Car No          Slot          Date               Time Booked", 80, 80, 22, DARKBLUE);
    for (int i = 0; i < carCount && i < 14; i++){  // at most 14 lines fit
        DrawText(ticketNumbers[i].c_str(), 80, 115 + i * 30, 20, BLACK);
        DrawText(slotName(assignedSlots[i]).c_str(), 270, 115 + i * 30, 20, BLACK);
        DrawText(entryDates[i].c_str(), 430, 115 + i * 30, 20, BLACK);
        DrawText(timeText(entryTimes[i]).c_str(), 640, 115 + i * 30, 20, BLACK);
    }
    if (button("Back", 80, 560, 120))
        currentScreen = SCREEN_ATTENDANT;
}

int main() {
    InitWindow(SCREEN_W, SCREEN_H, "ParkIt - Car Parking Management System");
    SetTargetFPS(60);                            // the loop runs 60 times a second
    loadData();                                  // load last session's records
    while (running && !WindowShouldClose()){     // the EVENT LOOP
        BeginDrawing();
        ClearBackground(RAYWHITE);
        switch (currentScreen){                // draw the active screen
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
        if (message != "" && currentScreen != SCREEN_MAIN){
            DrawText(message.c_str(), 20, 610, 22, MAROON);   // message line
        }
        EndDrawing();
    }
    saveData();                                  // save before closing
    CloseWindow();
    return 0;
}