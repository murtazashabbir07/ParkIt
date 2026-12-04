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
        return SLOT_DISABLED;  // assigning row 1 completely to disabled parking
    else
        return SLOT_VACANT;   // all other rows are assigned to standard parking
}

int main(){

    
    
    return 0;
}