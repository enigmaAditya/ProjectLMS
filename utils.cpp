#include "utils.h"

namespace utils {

    void clearInputBuffer() {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }

    int getIntInput(const std::string& prompt) {
        int value;
        while (true) {
            std::cout << prompt;
            if (std::cin >> value) {
                // Input was successful, but we should clear the newline remaining in the buffer
                // so subsequent getline calls don't trip up.
                // However, if the user typed "123 abc", 'value' gets 123 and ' abc' stays.
                // It's safer to clear the rest of the line.
                clearInputBuffer();
                return value;
            } else {
                std::cout << "Invalid input. Please enter a number.\n";
                clearInputBuffer();
            }
        }
    }

    std::string getStringInput(const std::string& prompt) {
        std::string line;
        std::cout << prompt;
        // checking if buffer is messed up is hard blindly, but usually 
        // getIntInput clears it. 
        std::getline(std::cin, line);
        return line;
    }

}
