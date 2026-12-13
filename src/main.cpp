#include <fstream>
#include <iostream>
#include <string>
#include <exception>
#include <iomanip>

#include <ReadFile.hpp> // to move code to another file
#include <SDL3/SDL.h>

using namespace std;

/* char* acts as a pointer (character pointer)
that holds command-line arguments passed to
the program when executed. */

int main(int argc, char* argv[]){
    if (argc < 2) { // we are cheching if count less than 2
        cout << "Cypher Engine CLI\n" << "Usage: ceng read -file <path> [-key <hex>]\n";
        return 0; // 0 to indicate successful execution
    }

    string command = argv[1];

    if (command == "--version" || command == "-v") {
        cout << "ceng v0.1.1 \n";
    }

    return 0; // 0 to indicate successful execution
    
}