#include <iostream>

using namespace std;

int add(int a, int b){
    return a + b; 
}
int subtract(int a, int b){ 
    return a - b; 
}
int multiply(int a, int b){ 
    return a * b; 
}

int main (){
    int choice;


    int (*maths[3])(int, int) = {add,subtract,multiply};

    cout<<maths[0](6, 3)<<endl;   // 9
    cout<<maths[1](6, 3)<<endl;   // 3
    cout<<maths[2](6, 3)<<endl;   // 18
    
    cout<<"Select you choice (0,1,2): ";
    cin>>choice;
    // Array of Pointer function actually helps repition of code
    switch (choice){
    case 0:
    case 1:
    case 2:
        cout<<maths[choice](6,3);
    case 3:   
        break;
}


}