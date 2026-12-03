#include <iostream>
using namespace std;

// Exit in progress
int    exitIndex     = -1;
time_t exitStartTime = 0;
double barStartTime  = 0.0;   // raylib clock, only used to animate the bar

// Data printed on the final receipt
string receiptCar, receiptSlot, receiptDate, receiptTimeBooked, receiptExitTime;
int    receiptHours = 0;
double receiptRate  = 0.0;
double receiptFare  = 0.0;
time_t receiptStartTime = 0;   // when the receipt started showing

const int ROWS = 5;                             
const int COLS = 10;  
const int MAX_TICKETS = ROWS * COLS;
string ticketNumbers[MAX_TICKETS];  
int    assignedSlots[MAX_TICKETS];

// Returns the index of the car, or -1 if not found
int findTicketIndex(string carNumber){
    int    ticketCount = 0;   
    string *ticketPtr = ticketNumbers;      // start at ticketNumbers[0]

    for (int i = 0; i < ticketCount; i++)
    {
        if (*ticketPtr == carNumber)
            return i;
        ticketPtr++;                        // move to the next ticket
    }
    return -1;
}


// Returns the index of the car parked in this slot, or -1
int findTicketBySlot(int slotNumber){
    int    ticketCount = 0;   
    int *slotPtr = assignedSlots;

    for (int i = 0; i < ticketCount; i++)
    {
        if (*slotPtr == slotNumber)
            return i;
        slotPtr++;
    }
    return -1;
}

int main(){
    cout << "Muhammad's file"<<endl;
    return 0;
}