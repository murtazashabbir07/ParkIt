#include <iostream>
using namespace std;

int main(){

    // 2D arrays and pointers
    // first of all a 2D array stores values like one big row

    const int ROWS = 3;     // 3 floors
    const int COLS = 4;     // 4 rooms on each floor

    int grid[ROWS][COLS] = {{ 11, 12, 13, 14 },{ 21, 22, 23, 24 },{ 31, 32, 33, 34 }};  // like this 

    // So in total there are "Cols" elements in one row
    // That's why we do

    int (*rowPtr)[COLS] = grid;   // so if we increment "rowPtr", it will jump to the next rows after "COLS" elements
    for (int r = 0; r < ROWS; r++){
    int *ptr = *rowPtr;                  // assigning first element in the row to access each element by incrementing "ptr"
    for (int c = 0; c < COLS; c++){
        int value = *ptr;                // next element in the
        ptr++;                           // (D)  line 198
    }
    rowPtr++;                            // next row
    }


    // we use ".c_str" as raylib is an old library it cannot store concatenated strings
    // It can only store strings like "hello"
    // but not "hello" + "How are you"

    // Learn how coordinates are calculated (especially in loop)

    
    return 0;
}