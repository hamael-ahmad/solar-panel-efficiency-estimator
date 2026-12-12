/*
 * ============================================================================
 *  SOLAR PANEL EFFICIENCY ESTIMATOR
 *  Fundamentals of Computer Programming - Semester Project
 *
 *  Team:
 *    Hamail Ahmad   (585160)
 *    Manahil Fatima (593296)
 *    Zaib Fatima    (612199)
 *
 *  Section     : BSAI-3A
 *  Submitted to: Sahar Arshad
 *
 *  File    : solar_estimator.cpp
 *  Version : v0.2 - Data Structures and Menu
 *
 *  Build:
 *    ./build.sh
 *
 *  Run:
 *    ./run.sh
 * ============================================================================
 */

#include <iostream>
#include <iomanip>
#include <string>
#include <limits>
#include <cmath>

using namespace std;

// ---------------------------------------------------------------------------
// Constants
// ---------------------------------------------------------------------------
const string PROJECT_TITLE = "SOLAR PANEL EFFICIENCY ESTIMATOR";
const string PROJECT_VERSION = "v0.2 - Data Structures and Menu";
const int LINE_WIDTH = 78;

const int NUM_MONTHS = 12;
const int NUM_CITIES = 8;
const int NUM_ORIENTATIONS = 8;
const int NUM_WEATHER = 5;
const int MAX_CONFIGS = 10;

// ---------------------------------------------------------------------------
// Data structures
// ---------------------------------------------------------------------------

// One city and its monthly peak sun hours.
struct CityProfile {
    string name;
    double latitude;
    double monthlySun[NUM_MONTHS];   // peak sun hours for each month
    double annualSun;                // average peak sun hours per day
};

// One solar panel configuration entered by the user.
struct PanelConfig {
    string name;
    double panelWatts;
    int panelCount;
    double tilt;
    int orientationIndex;
};

// The calculated result for one configuration.
struct Result {
    PanelConfig config;
    double dailyKWh;
    double monthlyKWh[NUM_MONTHS];
    double annualKWh;
    double performance;              // percentage, for example 85.0
};

// ---------------------------------------------------------------------------
// Reference data - Open-Meteo Historical Weather API (2025)
// Monthly values are peak sun hours (kWh/m2/day).
// ---------------------------------------------------------------------------
const CityProfile CITIES[NUM_CITIES] = {
    {"Karachi",     24.8607, {4.51, 5.04, 6.36, 7.10, 6.99, 5.96,
                              5.06, 4.83, 4.65, 5.35, 4.70, 4.04}, 5.38},
    {"Lahore",      31.5204, {3.13, 3.92, 5.39, 6.30, 5.81, 5.59,
                              4.96, 4.66, 4.99, 4.29, 3.48, 2.77}, 4.61},
    {"Islamabad",   33.6844, {3.01, 3.59, 4.94, 6.05, 6.08, 6.15,
                              5.23, 5.26, 5.10, 4.28, 3.45, 2.57}, 4.64},
    {"Quetta",      30.1798, {3.93, 4.25, 6.11, 7.42, 7.98, 7.97,
                              7.18, 7.19, 6.54, 5.71, 4.65, 3.51}, 6.04},
    {"Peshawar",    34.0151, {2.84, 3.50, 4.85, 6.09, 6.10, 6.12,
                              5.10, 5.20, 5.02, 4.14, 3.35, 2.41}, 4.56},
    {"Bagh (AJK)",  33.9811, {2.99, 3.65, 4.88, 5.97, 5.84, 6.17,
                              5.12, 5.12, 5.17, 4.47, 3.68, 2.66}, 4.65},
    {"Multan",      30.1968, {3.48, 4.02, 5.53, 6.59, 6.34, 5.85,
                              5.50, 5.45, 5.12, 4.52, 3.71, 3.02}, 4.93},
    {"Faisalabad",  31.4155, {3.20, 3.97, 5.34, 6.36, 6.08, 5.78,
                              5.22, 4.99, 5.02, 4.37, 3.56, 2.85}, 4.73}
};

const string ORIENTATION_NAMES[NUM_ORIENTATIONS] = {
    "South", "Southeast", "Southwest", "East",
    "West", "Northeast", "Northwest", "North"
};

const double ORIENTATION_FACTORS[NUM_ORIENTATIONS] = {
    1.00, 0.95, 0.95, 0.80, 0.80, 0.60, 0.60, 0.45
};

const string WEATHER_NAMES[NUM_WEATHER] = {
    "Clear / Sunny", "Partly Cloudy", "Cloudy", "Rainy", "Hazy / Smoggy"
};

const double WEATHER_FACTORS[NUM_WEATHER] = {
    1.00, 0.80, 0.55, 0.25, 0.60
};

const string MONTH_NAMES[NUM_MONTHS] = {
    "January", "February", "March", "April", "May", "June",
    "July", "August", "September", "October", "November", "December"
};

const int MONTH_DAYS[NUM_MONTHS] = {
    31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
};

// ---------------------------------------------------------------------------
// Display helpers
// ---------------------------------------------------------------------------
void printLine(char symbol = '=', int length = LINE_WIDTH) {
    cout << string(length, symbol) << '\n';
}

void printCentered(const string& text) {
    int padding = (LINE_WIDTH - static_cast<int>(text.length())) / 2;
    if (padding < 0) {
        padding = 0;
    }
    cout << string(padding, ' ') << text << '\n';
}

void printBanner() {
    printLine();
    printCentered(PROJECT_TITLE);
    printCentered(PROJECT_VERSION);
    printLine();

    cout << " Course   : Fundamentals of Computer Programming\n";
    cout << " Section  : BSAI-3A\n";
    cout << " Team     : Hamail Ahmad (585160), Manahil Fatima (593296), "
         << "Zaib Fatima (612199)\n";
    printLine();
}

void printMenu() {
    printLine('-');
    cout << " MAIN MENU\n";
    printLine('-');
    cout << "  1. Quick estimate\n";
    cout << "  2. Compare configurations\n";
    cout << "  3. 12-month simulation\n";
    cout << "  4. Tilt-angle optimizer\n";
    cout << "  5. Weather & orientation\n";
    cout << "  6. Save report\n";
    cout << "  7. Import weather data\n";
    cout << "  8. Formulas & help\n";
    cout << "  9. Demo mode\n";
    cout << "  0. Exit\n";
    printLine('-');
}

// ---------------------------------------------------------------------------
// Input helpers
// ---------------------------------------------------------------------------

// Remove the rest of the current input line, including the newline.
void clearInputLine() {
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

// Read an integer and keep asking until it is inside the allowed range.
int readInt(const string& prompt, int minValue, int maxValue) {
    int value;

    while (true) {
        cout << prompt;

        if (cin >> value) {
            if (value >= minValue && value <= maxValue) {
                return value;
            }
            cout << " Please enter a number between "
                 << minValue << " and " << maxValue << ".\n";
        } else {
            cout << " That is not a number. Please try again.\n";
            clearInputLine();
        }
    }
}

// Read a decimal number and keep asking until it is inside the allowed range.
double readDouble(const string& prompt, double minValue, double maxValue) {
    double value;

    while (true) {
        cout << prompt;

        if (cin >> value) {
            if (value >= minValue && value <= maxValue) {
                return value;
            }
            cout << " Please enter a value between "
                 << minValue << " and " << maxValue << ".\n";
        } else {
            cout << " That is not a number. Please try again.\n";
            clearInputLine();
        }
    }
}

// Pause so the user can read a screen before the menu is printed again.
void waitForEnter() {
    cout << "\n Press Enter to return to the menu...";
    clearInputLine();
    cin.get();
    cout << '\n';
}

// ---------------------------------------------------------------------------
// Feature screens
// Each feature is wired into the menu now and will be filled in later.
// ---------------------------------------------------------------------------
void showPlaceholder(const string& title, const string& plannedStep) {
    printLine();
    cout << " " << title << "\n";
    printLine();

    cout << "\n This feature is planned for " << plannedStep << ".\n";
    cout << " Step 4 prepared the data structures, city data, and menu only.\n";

    waitForEnter();
}

void runQuickEstimate() {
    showPlaceholder("QUICK ESTIMATE", "Step 6");
}

void runComparison() {
    showPlaceholder("COMPARE CONFIGURATIONS", "Step 7");
}

void runMonthlySimulation() {
    showPlaceholder("12-MONTH SIMULATION", "Step 8");
}

void runTiltOptimizer() {
    showPlaceholder("TILT-ANGLE OPTIMIZER", "Step 8");
}

void runWeatherOrientation() {
    showPlaceholder("WEATHER & ORIENTATION", "Step 8");
}

void runSaveReport() {
    showPlaceholder("SAVE REPORT", "Step 9");
}

void runImportWeather() {
    showPlaceholder("IMPORT WEATHER DATA", "Step 9");
}

void runHelp() {
    showPlaceholder("FORMULAS & HELP", "Step 9");
}

void runDemo() {
    showPlaceholder("DEMO MODE", "Step 9");
}

// ---------------------------------------------------------------------------
// Program entry point
// ---------------------------------------------------------------------------
int main() {
    printBanner();

    cout << "\n Data loaded: " << NUM_CITIES << " cities, "
         << NUM_ORIENTATIONS << " orientations, "
         << NUM_WEATHER << " weather presets, "
         << MAX_CONFIGS << " configuration slots.\n";
    cout << " The real menu is active. Calculations will be added in Step 5.\n";

    int choice = -1;

    while (choice != 0) {
        printMenu();
        choice = readInt(" Enter choice: ", 0, 9);

        switch (choice) {
            case 1:
                runQuickEstimate();
                break;
            case 2:
                runComparison();
                break;
            case 3:
                runMonthlySimulation();
                break;
            case 4:
                runTiltOptimizer();
                break;
            case 5:
                runWeatherOrientation();
                break;
            case 6:
                runSaveReport();
                break;
            case 7:
                runImportWeather();
                break;
            case 8:
                runHelp();
                break;
            case 9:
                runDemo();
                break;
            case 0:
                cout << "\n Goodbye!\n";
                break;
        }
    }

    return 0;
}
