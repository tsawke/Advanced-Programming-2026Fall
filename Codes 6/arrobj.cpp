//arrobj.cpp -- functions with array objects (C++11)
#include <iostream>
#include <array>
#include <string>
using namespace std;
// constant data

const int Seasons = 4;
std::array<std::string, Seasons> Snames =
{"Spring", "Summer", "Fall", "Winter"};

// function to modify array object
void fill(std::array<double, Seasons> * pa);// pa is a pointer-to-object
// function that uses array object without modifying it
void show(std::array<double, Seasons> da);

int main()
{
	array<string, 1> * p_Snames;// = & Snames
	cout<<  p_Snames<<endl;
	cout<<  p_Snames+1<<endl;
	
    array<double, Seasons> expenses;

    fill(&expenses);
    show(expenses);
    
    return 0;
}

void fill(std::array<double, Seasons> * pa)
{


    cout<<  pa<<endl;
    cout<<  pa+1<<endl;

    for (int i = 0; i < Seasons; i++)
    {
        cout << "Enter " << Snames[i] << " expenses: ";
        cin >> (*pa)[i]; //(*pa) is an object
    }
}

void show(std::array<double, Seasons> da)
{
    using namespace std;
    double total = 0.0;
    cout << "\nEXPENSES\n";
    for (int i = 0; i < Seasons; i++)
    {
        cout << Snames[i] << ": $" << da[i] << endl;
        total += da[i];
    }
    
    cout << "Total Expenses: $" << total << endl;
}
