#include <iostream>
using namespace std;

bool resetConfirmPending = false;   // "Reset Grid" must be clicked twice
const int COLS = 10;
const int ROWS = 5; 
int    ticketCount = 0;   

// What value a bay has when it is empty: Row 0 = disabled, others = standard
int defaultSlotValue(int row)
{
    if (row == DISABLED_ROW)
        return SLOT_DISABLED;
    else
        return SLOT_VACANT;
}

// Empties the whole lot: Row 0 = disabled bays, others = standard bays
void resetGrid(int grid[][COLS])
{
    for (int r = 0; r < ROWS; r++)
    {
        for (int c = 0; c < COLS; c++)
        {
            grid[r][c] = defaultSlotValue(r);
        }
    }
    ticketCount = 0;     // no cars any more
}

int main(){
    cout << "Zohair's file"<<endl;
    return 0;
}