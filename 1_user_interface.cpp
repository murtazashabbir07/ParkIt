#include <iostream>
#include "raylib.h"     // Graphics library (window, shapes, text, mouse)
#include <fstream>      // file handling
#include <string>
#include <ctime>        // time(), localtime() for date and time
using namespace std;

// Declaring/Initialising all the constants
const int SCREEN_W = 1000;   // window width (pixels)
const int ROWS = 5;        // parking rows (R1-R5)
const int COLS = 10;     // each row has 10 bays (columns) (C1-C10)
const int SLOT_VACANT   = 0;     // free standard bay (green)
const int SLOT_OCCUPIED = 1;         // a car is parked (red)
const int SLOT_DISABLED = 2;      // free disabled bay (blue) - row R1 only
const int MAP_X = 70;               // left edge of the map
const int MAP_Y = 170;      // top edge of the map
const int BAY_W = 80;         // width of one bay
const int BAY_H = 50;                // height of one bay
const int GAP   = 6;              // space between two bays
const int SCREEN_MAIN = 0;      // welcome screen
const int SCREEN_ENTRY = 1;    // type car number, choose auto / manual
const int SCREEN_VIEW = 4;      // "View Ticket" search
const int SCREEN_EXIT = 5;      // driver exit
const int SCREEN_PIN  = 8;      // attendant PIN

// Declaring/Initialising global varibales
int parkingGrid[ROWS][COLS];         // the whole car parking
int carCount = 0;                 // how many cars are parked now (Position of arrays in use)
double standardRate = 100;           // Rs per hour, standard bay
double disabledRate = 50;            // Rs per hour, disabled bay
int currentScreen = SCREEN_MAIN;  // which screen is showing (welcome screen)
bool running = true;         // false = the program stops (when quit is set to false the program will stop running)
string typed = "";           // text typed in the current text box (can be car number or PIN)
bool needDisabled = false;        // driver ticked "I need a disabled bay", then it becomes true
string message = "";           // message shown at the bottom (Can be an erroe message as well. For example "Wrong PIN")

// Below are some helper functions (shared code) which other members (parts) might have to use in their code depending on the requirement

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

// 150 -> "Rs. 150"
string moneyText(double amount) {
    return "Rs. " + to_string((int)amount); // "int" drops the decimals and to_string turns it into text
}

// What an EMPTY bay looks like: row 0 (R1) = disabled, other rows = standard
int emptyValue(int row)
{
    if (row == 0)
        return SLOT_DISABLED;  // an empty bay in row 0 should be blue (disabled parking)
    else
        return SLOT_VACANT;   // any other vacant row will be green (standard parking)
}

// just a prototype of the function made later in this file (just to prevent error)
void countSlots(int grid[][COLS], int &freeStd, int &freeDis, int &taken, int &blocked);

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
bool drawMap(int &row, int &col) {
    bool clicked = false;
    int (*rowPtr)[COLS] = parkingGrid;           // Array Pointer: points to a whole row

    for (int r = 0; r < ROWS; r++) {
        int *ptr = *rowPtr;                      // ptr points to the first bay of this row
        for (int c = 0; c < COLS; c++) {
            int value = *ptr;                    // read the bay through the pointer
            ptr++;                               // move to the next bay

            int x = MAP_X + c * (BAY_W + GAP);    // defines the x position from the bay will be drawn from the left
            int y = MAP_Y + r * (BAY_H + GAP);    // defines the y position from the bay will be drawn from the top
            DrawRectangle(x, y, BAY_W, BAY_H, bayColor(value));   // Drawing bay (rectangle with parameters passed as bays position)
            string name = "R" + to_string(r + 1) + "-C" + to_string(c + 1);   // Builds text such as "R2-C3" (name of each bay)
            DrawText(name.c_str(), x + 8, y + 15, 18, WHITE);       // puts the same "name" into its desired position

            if (isMouseOver(x, y, BAY_W, BAY_H) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                row = r;    // writes the row into the caller's variable (by ref)
                col = c;
                clicked = true;  // remembers that clicked happened
            }
        }
        rowPtr++;                                // move to the next row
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
    carCount = 0;            // Old values left in 4 arrays no longer count                    

}



int main(){


    
    
    return 0;
}