// ===========================================================================
//  Smart University Exam Scheduling System
//  Greedy Graph Coloring - C++17, standard library only
//
//  Usage:  SmartUniversity.exe                 (finds or creates the data folder)
//          SmartUniversity.exe --data <folder> (use a specific data folder)
//          SmartUniversity.exe --echo          (echo typed input; for scripted tests)
// ===========================================================================
#include "ConsoleApp.h"
#include "DataStore.h"

#include <exception>
#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    std::string dataOverride;
    bool echo = false;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--data" && i + 1 < argc) {
            dataOverride = argv[++i];
        } else if (arg == "--echo") {
            echo = true;
        } else if (arg == "--help" || arg == "-h") {
            std::cout << "Usage: SmartUniversity [--data <folder>] [--echo]\n";
            return 0;
        }
    }
    try {
        ConsoleApp app(std::cin, std::cout, DataStore::locateDataDirectory(dataOverride), echo);
        return app.run();
    } catch (const std::exception& ex) {
        std::cerr << "\nFatal error: " << ex.what() << "\n";
        return 1;
    }
}
