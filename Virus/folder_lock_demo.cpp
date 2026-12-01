#include <iostream>
#include <string>
#include <fstream>

using namespace std;

int main()
{
    const string password = "odhon";
    string enteredPassword;

    cout << "Folder Lock Demo\n";
    cout << "Enter password to open the demo folder: ";
    cin >> enteredPassword;

   if (enteredPassword == password)
    {
        ifstream file("vault_demo/note.txt");

        if (!file)
        {
            cout << "Could not open the demo note.\n";
            return 1;
        }

        cout << "\nAccess granted. Note contents:\n";

        string line;
        while (getline(file, line))
            cout << line << '\n';
    }
    else
    {
        cout << "Access denied. Wrong password.\n";
    }
    return 0;
}