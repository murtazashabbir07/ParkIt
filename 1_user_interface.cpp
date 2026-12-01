#include <iostream>
#include "raylib.h"     // Graphics library (window, shapes, text, mouse)
#include <fstream>      // ifstream / ofstream (file handling)
#include <string>
#include <ctime>        // time(), localtime() for date and time
using namespace std;

// Size of one parking bay on the screen (in pixels)
const int SLOT_WIDTH  = 78;
const int SLOT_HEIGHT = 56;
const int SLOT_GAP    = 8; //8 pixels of empty space between neighbouring bays, so they look separate.

const int SCREEN_WIDTH  = 1000;
const int COLS = 10;
const int ROWS = 5;      

// Screen numbers (which screen is showing right now).
// ALL of them are also used by the switch inside main() in Part 4.
const int SCREEN_ENTRY = 1; 
const int SCREEN_VIEW_TICKET = 4;               // "View Ticket" search box
const int SCREEN_EXIT = 5;                      // driver exit
const int SCREEN_PIN = 8;                       // attendant PIN dialog

// Left edge of the map so that it sits in the middle of the window
const int MAP_X = (SCREEN_WIDTH - (COLS * (SLOT_WIDTH + SLOT_GAP) - SLOT_GAP)) / 2;  // the empty gap basically on left and right

// MENU HANDLERS - each one simply opens a screen
// Will be later used in this program 
void openDriverEntry() {                      // Driver entry button
    string inputText = "";  
    bool wantsDisabledSlot = false;
    string statusMessage = "";
    int currentScreen = SCREEN_ENTRY;
}

void openDriverExit()                        // Driver exit button
{
   string inputText = "";
   string statusMessage = "";
   int currentScreen = SCREEN_EXIT;
}

void openViewTicket()                       // View ticket button
{
    string inputText = "";
    string statusMessage = "";
    int currentScreen = SCREEN_VIEW_TICKET;
}

void openAttendantPin()                   // Attendant Mode
{
    string inputText = "";
    string statusMessage = "";
    int currentScreen = SCREEN_PIN;
}



int main(){

    openViewTicket();
    
    return 0;
}