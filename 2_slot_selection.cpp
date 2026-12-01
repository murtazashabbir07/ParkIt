#include <iostream>
using namespace std;

// Which ticket is on screen and when it started showing
int    shownTicketIndex = -1;
time_t ticketStartTime  = 0;
int    ticketCount = 0; 
const int ROWS = 5;                             
const int COLS = 10;                            
const int MAX_TICKETS = ROWS * COLS;
string ticketNumbers[MAX_TICKETS];

// Searches ticketNumbers[] using pointer arithmetic: *(ticketPtr + i)
bool isCarAlreadyParked(string carNumber) {
    string *ticketPtr = ticketNumbers;       // points to ticketNumbers[0]

    for (int i = 0; i < ticketCount; i++)
    {
        if (*(ticketPtr + i) == carNumber)   // same as ticketNumbers[i]
            return true;
    }
    return false;
}

int main(){

    return 0;
}