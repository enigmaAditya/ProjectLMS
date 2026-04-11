#pragma once

#include <string>
#include <iostream>
#include <limits>

namespace utils {

    // Clears the input buffer to prevent infinite loops on invalid input
    void clearInputBuffer();

    // Prompts the user and safely retrieves an integer.
    // loops until a valid integer is entered.
    int getIntInput(const std::string& prompt);

    // Prompts the user and safely retrieves a line of text.
    std::string getStringInput(const std::string& prompt);

}
