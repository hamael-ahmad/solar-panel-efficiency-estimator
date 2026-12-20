#include "input.h"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <cmath>
#include <ctime>
#include <filesystem>
#include <locale>
using namespace std;

void printLine(char symbol, int length) {
    cout << string(length, symbol) << '\n';
}

void printCentered(const string& text) {
    int padding = (LINE_WIDTH - static_cast<int>(text.length())) / 2;
    if (padding < 0) {
        padding = 0;
    }
    cout << string(padding, ' ') << text << '\n';
}

string formatDouble(double value, int decimals) {
    ostringstream output;
    output << fixed << setprecision(decimals) << value;
    return output.str();
}

string timestampText(const char* format) {
    time_t now = time(nullptr);
    tm* localTime = localtime(&now);

    if (localTime == nullptr) {
        return "unknown";
    }

    char buffer[64];
    if (strftime(buffer, sizeof(buffer), format, localTime) == 0) {
        return "unknown";
    }

    return string(buffer);
}

string trim(const string& text) {
    const size_t first = text.find_first_not_of(" \t\r\n");
    if (first == string::npos) return "";
    return text.substr(first, text.find_last_not_of(" \t\r\n") - first + 1);
}

string readLine(const string& prompt) {
    cout << prompt;
    string line;
    if (!getline(cin, line)) throw InputClosed{};
    return line;
}

bool parseInt(const string& value, int& result) {
    istringstream parser(value);
    parser.imbue(locale::classic());
    int parsed{};
    if (!(parser >> parsed)) return false;
    parser >> ws;
    if (!parser.eof()) return false;
    result = parsed;
    return true;
}

bool parseDouble(const string& value, double& result) {
    istringstream parser(value);
    parser.imbue(locale::classic());
    double parsed{};
    if (!(parser >> parsed) || !isfinite(parsed)) return false;
    parser >> ws;
    if (!parser.eof()) return false;
    result = parsed;
    return true;
}

int readInt(const string& prompt, int minValue, int maxValue) {
    while (true) {
        int value{};
        if (!parseInt(readLine(prompt), value)) {
            cout << " That is not a number (whole number required). Please try again.\n";
        } else if (value < minValue || value > maxValue) {
            cout << " Please enter a number between " << minValue << " and " << maxValue << ".\n";
        } else {
            return value;
        }
    }
}

double readDouble(const string& prompt, double minValue, double maxValue) {
    while (true) {
        double value{};
        if (!parseDouble(readLine(prompt), value)) {
            cout << " That is not a number. Please try again.\n";
        } else if (value < minValue || value > maxValue) {
            cout << " Please enter a value between " << minValue << " and " << maxValue << ".\n";
        } else {
            return value;
        }
    }
}

void waitForEnter() {
    readLine("\n Press Enter to return to the menu...");
    cout << '\n';
}

string uniqueOutputPath(const string& filename) {
    const filesystem::path base(filename);
    for (int i = 1; i <= 10000; ++i) {
        const string name = i == 1 ? filename :
            base.stem().string() + "_" + to_string(i) + base.extension().string();
        error_code error;
        const bool exists = filesystem::exists(name, error);
        if (error) return "";
        if (!exists) return name;
    }
    return "";
}
