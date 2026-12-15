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
 *  Version : v1.0 - Console Release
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
#include <sstream>
#include <fstream>
#include <ctime>

using namespace std;

// ---------------------------------------------------------------------------
// Constants
// ---------------------------------------------------------------------------
const string PROJECT_TITLE = "SOLAR PANEL EFFICIENCY ESTIMATOR";
const string PROJECT_VERSION = "v1.0 - Console Release";
const int LINE_WIDTH = 78;

const int NUM_MONTHS = 12;
const int NUM_CITIES = 8;
const int NUM_ORIENTATIONS = 8;
const int NUM_WEATHER = 5;
const int MAX_CONFIGS = 10;

const double PI = 3.14159265358979323846;
const double SYSTEM_DERATE = 0.85;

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

// Extra monthly climate details written to the full weather CSV.
struct CityClimate {
    double longitude;
    double monthlyTemp[NUM_MONTHS];      // average temperature, degrees C
    double monthlySunshine[NUM_MONTHS];  // average daily sunshine, hours
    double monthlyCloud[NUM_MONTHS];     // average cloud cover, percent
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

// The most recent analysis. Later steps add more configurations to it.
struct Analysis {
    Result results[MAX_CONFIGS];
    int count;
    CityProfile city;
    bool valid;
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

// Extra monthly climate details for the eight built-in cities (Open-Meteo 2025).
// The order matches the CITIES array above.
const CityClimate CITY_CLIMATE[NUM_CITIES] = {
    { // Karachi
        67.01040,
        {19.7, 23.1, 26.3, 29.1, 30.3, 30.3, 29.9, 28.4, 27.9, 28.9, 24.1, 21.5},
        {10.18, 10.05, 11.06, 11.82, 12.19, 10.32, 9.03, 8.98, 8.62, 10.72, 10.37, 9.76},
        {7.5, 33.5, 12.8, 6.4, 13.7, 54.8, 76.4, 73.9, 59.2, 13.0, 2.8, 24.7}
    },
    { // Lahore
        74.35071,
        {12.9, 16.4, 21.0, 30.0, 31.8, 33.4, 29.5, 29.0, 29.7, 24.9, 18.0, 14.5},
        {8.40, 8.80, 10.89, 11.59, 10.51, 9.76, 8.82, 8.18, 10.31, 9.94, 9.77, 7.97},
        {30.1, 39.1, 25.5, 18.9, 28.7, 31.3, 62.4, 57.5, 21.4, 7.0, 5.3, 49.7}
    },
    { // Islamabad
        73.04329,
        {12.8, 14.8, 17.9, 26.2, 29.3, 31.5, 27.7, 27.0, 26.7, 22.0, 16.1, 13.8},
        {8.54, 8.61, 9.85, 11.17, 11.33, 11.39, 9.60, 10.24, 11.18, 9.81, 9.95, 7.87},
        {32.6, 42.2, 34.6, 30.5, 34.0, 28.6, 49.4, 42.3, 17.6, 11.1, 2.2, 57.1}
    },
    { // Quetta
        67.00141,
        {4.9, 7.4, 11.8, 21.2, 25.7, 27.5, 28.3, 27.1, 24.1, 17.9, 9.9, 8.6},
        {9.43, 8.53, 10.79, 12.36, 12.92, 12.78, 12.34, 12.47, 11.22, 10.91, 10.27, 8.61},
        {35.0, 45.2, 28.1, 14.0, 7.2, 16.5, 25.3, 18.3, 6.7, 0.3, 8.3, 47.0}
    },
    { // Peshawar
        71.57849,
        {11.0, 14.3, 18.9, 27.7, 31.1, 33.8, 29.5, 28.8, 29.1, 23.5, 15.2, 12.4},
        {7.94, 8.32, 9.91, 11.48, 11.17, 10.94, 9.08, 9.95, 10.88, 9.80, 9.99, 7.73},
        {26.4, 40.1, 34.7, 29.7, 32.8, 24.9, 47.7, 37.5, 13.8, 10.4, 2.7, 56.2}
    },
    { // Bagh (AJK)
        73.77608,
        {8.0, 8.9, 12.2, 19.4, 22.5, 25.8, 24.9, 24.1, 22.8, 17.2, 11.4, 10.2},
        {8.33, 8.39, 9.66, 10.84, 10.73, 11.67, 9.42, 9.82, 11.15, 10.10, 9.81, 7.68},
        {42.5, 47.6, 41.4, 35.6, 43.4, 33.5, 58.1, 47.0, 24.7, 14.2, 3.9, 61.8}
    },
    { // Multan
        71.47824,
        {14.3, 18.2, 23.8, 33.0, 35.3, 37.2, 33.7, 33.1, 31.2, 27.7, 20.6, 16.5},
        {9.11, 8.99, 10.68, 11.70, 11.30, 10.23, 10.08, 10.05, 10.38, 9.98, 9.88, 8.68},
        {18.2, 34.4, 22.9, 14.0, 12.1, 25.5, 45.1, 37.7, 14.3, 4.5, 6.0, 41.0}
    },
    { // Faisalabad
        73.08969,
        {13.1, 17.2, 22.4, 31.7, 33.5, 35.0, 30.7, 31.2, 30.1, 26.1, 19.4, 15.9},
        {8.61, 9.22, 10.66, 11.72, 11.12, 10.29, 9.31, 9.03, 10.43, 10.05, 9.93, 8.44},
        {27.8, 38.2, 24.9, 18.4, 21.1, 27.9, 49.5, 45.5, 18.1, 5.7, 5.7, 47.1}
    }
};

// Optional imported weather profile. When loaded, it appears as a ninth city.
bool g_hasImportedCity = false;
CityProfile g_importedCity;
CityClimate g_importedClimate;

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
    cout << "  7. Import / export weather data\n";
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

string trim(const string& text) {
    size_t first = text.find_first_not_of(" \t\r\n");

    if (first == string::npos) {
        return "";
    }

    size_t last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, last - first + 1);
}

// Read a full line of text. Call clearInputLine() first if the previous
// input used cin >>, because that leaves a newline in the buffer.
string readLine(const string& prompt) {
    cout << prompt;
    string value;
    getline(cin, value);
    return value;
}

// Pause so the user can read a screen before the menu is printed again.
void waitForEnter() {
    cout << "\n Press Enter to return to the menu...";
    clearInputLine();
    cin.get();
    cout << '\n';
}

// ---------------------------------------------------------------------------
// Calculation engine
// ---------------------------------------------------------------------------

double systemSizeKW(const PanelConfig& config) {
    return config.panelWatts * config.panelCount / 1000.0;
}

double tiltFactorFor(double tilt, double latitude) {
    double optimalTilt = fabs(latitude);
    double difference = tilt - optimalTilt;
    double radians = difference * PI / 180.0;
    double factor = cos(radians);

    if (factor < 0.0) {
        factor = 0.0;
    }
    if (factor > 1.0) {
        factor = 1.0;
    }
    return factor;
}

double orientationFactorFor(int orientationIndex) {
    if (orientationIndex < 0 || orientationIndex >= NUM_ORIENTATIONS) {
        return 0.0;
    }
    return ORIENTATION_FACTORS[orientationIndex];
}

// City profiles already include real weather. This function is for manual mode.
double weatherFactorFor(int weatherIndex) {
    if (weatherIndex < 0 || weatherIndex >= NUM_WEATHER) {
        return 1.0;
    }
    return WEATHER_FACTORS[weatherIndex];
}

double calculateDaily(const PanelConfig& config, double latitude,
                      double sunHours, double weatherFactor = 1.0) {
    return systemSizeKW(config)
         * sunHours
         * tiltFactorFor(config.tilt, latitude)
         * orientationFactorFor(config.orientationIndex)
         * weatherFactor
         * SYSTEM_DERATE;
}

double calculateMonthly(const PanelConfig& config, const CityProfile& city,
                        int monthIndex) {
    if (monthIndex < 0 || monthIndex >= NUM_MONTHS) {
        return 0.0;
    }
    return calculateDaily(config, city.latitude, city.monthlySun[monthIndex])
         * MONTH_DAYS[monthIndex];
}

double calculateAnnual(const PanelConfig& config, const CityProfile& city) {
    double total = 0.0;

    for (int month = 0; month < NUM_MONTHS; ++month) {
        total += calculateMonthly(config, city, month);
    }

    return total;
}

void calculateResult(Result& result, const PanelConfig& config,
                     const CityProfile& city) {
    result.config = config;
    result.dailyKWh = calculateDaily(config, city.latitude, city.annualSun);
    result.annualKWh = 0.0;

    for (int month = 0; month < NUM_MONTHS; ++month) {
        result.monthlyKWh[month] = calculateMonthly(config, city, month);
        result.annualKWh += result.monthlyKWh[month];
    }

    double idealDaily = systemSizeKW(config) * city.annualSun;
    result.performance = (idealDaily > 0.0)
        ? (result.dailyKWh / idealDaily) * 100.0
        : 0.0;
}

// ---------------------------------------------------------------------------
// Feature screens
// ---------------------------------------------------------------------------
CityProfile selectCity() {
    cout << " Available cities:\n";

    for (int i = 0; i < NUM_CITIES; ++i) {
        cout << "  " << (i + 1) << ". "
             << left << setw(12) << CITIES[i].name << right
             << " latitude " << formatDouble(CITIES[i].latitude, 2)
             << "   average " << formatDouble(CITIES[i].annualSun, 2)
             << " h/day\n";
    }

    int totalChoices = NUM_CITIES;

    if (g_hasImportedCity) {
        ++totalChoices;
        cout << "  " << totalChoices << ". "
             << left << setw(12) << g_importedCity.name << right
             << " latitude " << formatDouble(g_importedCity.latitude, 2)
             << "   average " << formatDouble(g_importedCity.annualSun, 2)
             << " h/day\n";
    }

    int choice = readInt(" Select city: ", 1, totalChoices) - 1;

    if (choice < NUM_CITIES) {
        return CITIES[choice];
    }

    return g_importedCity;
}

int selectOrientation() {
    cout << "\n Panel orientation:\n";

    for (int i = 0; i < NUM_ORIENTATIONS; ++i) {
        cout << "  " << (i + 1) << ". "
             << left << setw(12) << ORIENTATION_NAMES[i] << right
             << " factor " << formatDouble(ORIENTATION_FACTORS[i], 2) << "\n";
    }

    return readInt(" Select orientation: ", 1, NUM_ORIENTATIONS) - 1;
}

void readPanelValues(PanelConfig& config) {
    config.panelWatts = readDouble(" Panel wattage (W, 50-1000): ", 50.0, 1000.0);
    config.panelCount = readInt(" Number of panels (1-100): ", 1, 100);
    config.tilt = readDouble(" Tilt angle (0-90 degrees): ", 0.0, 90.0);
    config.orientationIndex = selectOrientation();
}

void runQuickEstimate(Analysis& analysis) {
    printLine();
    cout << " QUICK ESTIMATE\n";
    printLine();
    cout << " Choose a city, then enter the panel configuration.\n\n";

    CityProfile city = selectCity();

    cout << '\n';
    PanelConfig config;
    config.name = "Quick estimate";
    readPanelValues(config);

    Result result;
    calculateResult(result, config, city);

    analysis.city = city;
    analysis.results[0] = result;
    analysis.count = 1;
    analysis.valid = true;

    cout << '\n';
    printLine();
    cout << " QUICK ESTIMATE RESULT\n";
    printLine();
    cout << " City             : " << city.name << '\n';
    cout << " Latitude         : " << formatDouble(city.latitude, 2) << " degrees\n";
    cout << " Sun hours        : " << formatDouble(city.annualSun, 2)
         << " h/day (annual average, weather included)\n";
    printLine('-');
    cout << " Panels           : " << formatDouble(config.panelWatts, 0)
         << " W x " << config.panelCount << '\n';
    cout << " System size      : " << formatDouble(systemSizeKW(config), 2) << " kW\n";
    cout << " Tilt             : " << formatDouble(config.tilt, 1)
         << " degrees (factor "
         << formatDouble(tiltFactorFor(config.tilt, city.latitude), 2) << ")\n";
    cout << " Orientation      : " << ORIENTATION_NAMES[config.orientationIndex]
         << " (factor "
         << formatDouble(orientationFactorFor(config.orientationIndex), 2) << ")\n";
    cout << " Performance      : " << formatDouble(result.performance, 2) << " %\n";
    printLine('-');
    cout << " Daily output     : " << formatDouble(result.dailyKWh, 2) << " kWh/day\n";
    cout << " Monthly average  : " << formatDouble(result.annualKWh / 12.0, 2)
         << " kWh/month\n";
    cout << " Yearly output    : " << formatDouble(result.annualKWh, 2) << " kWh/year\n";
    printLine();
    cout << " Result saved as the latest analysis.\n";
    cout << " Monthly details and tilt optimization are in later menu options.\n";

    waitForEnter();
}

void sortResultsByAnnual(Result results[], int count) {
    // Bubble sort: largest yearly output first.
    for (int i = 0; i < count - 1; ++i) {
        for (int j = 0; j < count - i - 1; ++j) {
            if (results[j].annualKWh < results[j + 1].annualKWh) {
                Result temp = results[j];
                results[j] = results[j + 1];
                results[j + 1] = temp;
            }
        }
    }
}

string shortenedName(const string& name, int width) {
    if (static_cast<int>(name.length()) <= width) {
        return name;
    }
    return name.substr(0, width);
}

void printComparisonTable(const Analysis& analysis) {
    printLine('-');
    cout << left << setw(5) << "Rank"
         << setw(18) << "Configuration"
         << right << setw(8) << "kW"
         << setw(7) << "Tilt"
         << "  " << left << setw(10) << "Direction"
         << right << setw(10) << "Daily"
         << setw(11) << "Yearly"
         << setw(8) << "Perf" << "\n";
    printLine('-');

    for (int i = 0; i < analysis.count; ++i) {
        const Result& result = analysis.results[i];

        cout << left << setw(5) << (i + 1)
             << setw(18) << shortenedName(result.config.name, 17)
             << right << setw(8) << formatDouble(systemSizeKW(result.config), 2)
             << setw(7) << formatDouble(result.config.tilt, 1)
             << "  " << left << setw(10)
             << ORIENTATION_NAMES[result.config.orientationIndex]
             << right << setw(10) << formatDouble(result.dailyKWh, 2)
             << setw(11) << formatDouble(result.annualKWh, 2)
             << setw(7) << formatDouble(result.performance, 1) << "%\n";
    }

    printLine('-');
}

void printAnnualBarChart(const Analysis& analysis) {
    if (analysis.count == 0 || analysis.results[0].annualKWh <= 0.0) {
        return;
    }

    double bestAnnual = analysis.results[0].annualKWh;

    cout << '\n';
    printLine('-');
    cout << " ANNUAL OUTPUT CHART\n";
    printLine('-');

    for (int i = 0; i < analysis.count; ++i) {
        const Result& result = analysis.results[i];
        int barLength = static_cast<int>(result.annualKWh / bestAnnual * 36.0);

        if (barLength < 1 && result.annualKWh > 0.0) {
            barLength = 1;
        }

        cout << " " << left << setw(18)
             << shortenedName(result.config.name, 17)
             << " | " << string(barLength, '#') << " "
             << formatDouble(result.annualKWh, 0) << " kWh\n";
    }

    printLine('-');
}

void runComparison(Analysis& analysis) {
    printLine();
    cout << " COMPARE CONFIGURATIONS\n";
    printLine();
    cout << " Compare up to " << MAX_CONFIGS << " setups for one city.\n";
    cout << " Results are ranked by yearly output.\n\n";

    CityProfile city = selectCity();

    int count = readInt(" How many configurations (2-10): ", 2, MAX_CONFIGS);

    for (int i = 0; i < count; ++i) {
        cout << "\n Configuration " << (i + 1) << " of " << count << "\n";
        printLine('-');

        clearInputLine();
        string name = readLine(" Name (Enter for default): ");

        PanelConfig config;
        config.name = name.empty() ? ("Config " + to_string(i + 1)) : name;

        readPanelValues(config);
        calculateResult(analysis.results[i], config, city);

        cout << " Saved: " << formatDouble(analysis.results[i].annualKWh, 2)
             << " kWh/year\n";
    }

    analysis.city = city;
    analysis.count = count;
    analysis.valid = true;

    sortResultsByAnnual(analysis.results, analysis.count);

    cout << '\n';
    printLine();
    cout << " COMPARISON RESULT - " << city.name << '\n';
    printLine();

    printComparisonTable(analysis);
    printAnnualBarChart(analysis);

    cout << "\n Best configuration: " << analysis.results[0].config.name
         << " (" << formatDouble(analysis.results[0].annualKWh, 2)
         << " kWh/year)\n";
    cout << " The best setup has the highest yearly output, not necessarily the lowest cost.\n";

    waitForEnter();
}

bool requireAnalysis(const Analysis& analysis) {
    if (analysis.valid && analysis.count > 0) {
        return true;
    }

    printLine();
    cout << " NO ANALYSIS AVAILABLE\n";
    printLine();
    cout << "\n Run Quick Estimate (menu 1) or Compare Configurations (menu 2) first.\n";

    waitForEnter();
    return false;
}

void printAnalysisHeader(const Analysis& analysis) {
    const Result& result = analysis.results[0];

    cout << " City          : " << analysis.city.name << '\n';
    cout << " Configuration : " << result.config.name << '\n';
    cout << " System size   : " << formatDouble(systemSizeKW(result.config), 2) << " kW\n";
    cout << " Tilt          : " << formatDouble(result.config.tilt, 1) << " degrees\n";
    cout << " Orientation   : " << ORIENTATION_NAMES[result.config.orientationIndex] << '\n';
}

int bestMonthIndex(const Result& result) {
    int best = 0;

    for (int month = 1; month < NUM_MONTHS; ++month) {
        if (result.monthlyKWh[month] > result.monthlyKWh[best]) {
            best = month;
        }
    }

    return best;
}

int worstMonthIndex(const Result& result) {
    int worst = 0;

    for (int month = 1; month < NUM_MONTHS; ++month) {
        if (result.monthlyKWh[month] < result.monthlyKWh[worst]) {
            worst = month;
        }
    }

    return worst;
}

void runMonthlySimulation(const Analysis& analysis) {
    if (!requireAnalysis(analysis)) {
        return;
    }

    const Result& result = analysis.results[0];
    const CityProfile& city = analysis.city;
    double bestMonthly = result.monthlyKWh[bestMonthIndex(result)];

    printLine();
    cout << " 12-MONTH SIMULATION - " << city.name << '\n';
    printLine();
    printAnalysisHeader(analysis);
    printLine('-');
    cout << left << setw(11) << "Month"
         << right << setw(7) << "Sun h"
         << setw(6) << "Days"
         << setw(14) << "Monthly kWh"
         << "   Bar\n";
    printLine('-');

    for (int month = 0; month < NUM_MONTHS; ++month) {
        int barLength = (bestMonthly > 0.0)
            ? static_cast<int>(result.monthlyKWh[month] / bestMonthly * 30.0)
            : 0;

        if (barLength < 1 && result.monthlyKWh[month] > 0.0) {
            barLength = 1;
        }

        cout << left << setw(11) << MONTH_NAMES[month]
             << right << setw(7) << formatDouble(city.monthlySun[month], 2)
             << setw(6) << MONTH_DAYS[month]
             << setw(14) << formatDouble(result.monthlyKWh[month], 1)
             << "   " << string(barLength, '#') << "\n";
    }

    printLine('-');

    int best = bestMonthIndex(result);
    int worst = worstMonthIndex(result);

    cout << " Annual total  : " << formatDouble(result.annualKWh, 2) << " kWh\n";
    cout << " Average day   : " << formatDouble(result.annualKWh / 365.0, 2)
         << " kWh/day\n";
    cout << " Best month    : " << MONTH_NAMES[best] << " ("
         << formatDouble(result.monthlyKWh[best], 1) << " kWh)\n";
    cout << " Weakest month : " << MONTH_NAMES[worst] << " ("
         << formatDouble(result.monthlyKWh[worst], 1) << " kWh)\n";
    printLine();
    cout << " Monthly values use each month's own sun hours and day count.\n";

    waitForEnter();
}

void runTiltOptimizer(const Analysis& analysis) {
    if (!requireAnalysis(analysis)) {
        return;
    }

    const CityProfile& city = analysis.city;
    const Result& baseResult = analysis.results[0];
    PanelConfig baseConfig = baseResult.config;

    double bestAnnual = -1.0;
    int bestAngle = 0;

    // Search every degree for the true model best.
    for (int angle = 0; angle <= 90; ++angle) {
        PanelConfig test = baseConfig;
        test.tilt = angle;
        double annual = calculateAnnual(test, city);

        if (annual > bestAnnual) {
            bestAnnual = annual;
            bestAngle = angle;
        }
    }

    printLine();
    cout << " TILT-ANGLE OPTIMIZER - " << city.name << '\n';
    printLine();
    printAnalysisHeader(analysis);
    cout << " Latitude      : " << formatDouble(city.latitude, 2) << " degrees\n";
    printLine('-');
    cout << left << setw(8) << "Tilt"
         << right << setw(14) << "Annual kWh" << "   Bar\n";
    printLine('-');

    for (int angle = 0; angle <= 90; angle += 5) {
        PanelConfig test = baseConfig;
        test.tilt = angle;
        double annual = calculateAnnual(test, city);
        int barLength = (bestAnnual > 0.0)
            ? static_cast<int>(annual / bestAnnual * 34.0)
            : 0;

        if (barLength < 1 && annual > 0.0) {
            barLength = 1;
        }

        cout << left << setw(8) << (to_string(angle) + " deg")
             << right << setw(14) << formatDouble(annual, 1)
             << "   " << string(barLength, '#');

        if (angle == bestAngle) {
            cout << "  <-- best";
        }
        cout << "\n";
    }

    printLine('-');
    cout << " Best fixed tilt : " << bestAngle << " deg ("
         << formatDouble(bestAnnual, 2) << " kWh/year)\n";

    double currentAnnual = baseResult.annualKWh;
    if (currentAnnual > 0.0) {
        double gain = (bestAnnual - currentAnnual) / currentAnnual * 100.0;
        cout << " Current tilt    : " << formatDouble(baseConfig.tilt, 1)
             << " deg (" << formatDouble(currentAnnual, 2) << " kWh/year)\n";
        cout << " Gain if changed : " << formatDouble(gain, 2) << " %\n";
    }

    double summerTilt = fabs(city.latitude) - 15.0;
    double winterTilt = fabs(city.latitude) + 15.0;

    if (summerTilt < 0.0) {
        summerTilt = 0.0;
    }
    if (winterTilt > 90.0) {
        winterTilt = 90.0;
    }

    cout << "\n Seasonal rule of thumb:\n";
    cout << "   Summer (Apr-Sep) : " << formatDouble(summerTilt, 0) << " deg\n";
    cout << "   Year-round       : " << formatDouble(fabs(city.latitude), 0) << " deg\n";
    cout << "   Winter (Oct-Mar) : " << formatDouble(winterTilt, 0) << " deg\n";
    cout << " A fixed panel is usually set near the year-round value.\n";
    cout << " The search used 1-degree steps; the table shows every 5 degrees.\n";

    waitForEnter();
}

void runWeatherOrientation(const Analysis& analysis) {
    if (!requireAnalysis(analysis)) {
        return;
    }

    const CityProfile& city = analysis.city;
    const PanelConfig baseConfig = analysis.results[0].config;

    double annualByOrientation[NUM_ORIENTATIONS];
    double bestAnnual = -1.0;
    int bestIndex = 0;

    for (int i = 0; i < NUM_ORIENTATIONS; ++i) {
        PanelConfig test = baseConfig;
        test.orientationIndex = i;
        annualByOrientation[i] = calculateAnnual(test, city);

        if (annualByOrientation[i] > bestAnnual) {
            bestAnnual = annualByOrientation[i];
            bestIndex = i;
        }
    }

    printLine();
    cout << " WEATHER & ORIENTATION - " << city.name << '\n';
    printLine();
    printAnalysisHeader(analysis);
    printLine('-');
    cout << " PANEL ORIENTATION COMPARISON\n";
    printLine('-');
    cout << left << setw(12) << "Direction"
         << right << setw(8) << "Factor"
         << setw(14) << "Annual kWh"
         << "   Bar\n";
    printLine('-');

    for (int i = 0; i < NUM_ORIENTATIONS; ++i) {
        int barLength = (bestAnnual > 0.0)
            ? static_cast<int>(annualByOrientation[i] / bestAnnual * 34.0)
            : 0;

        if (barLength < 1 && annualByOrientation[i] > 0.0) {
            barLength = 1;
        }

        cout << left << setw(12) << ORIENTATION_NAMES[i]
             << right << setw(8) << formatDouble(ORIENTATION_FACTORS[i], 2)
             << setw(14) << formatDouble(annualByOrientation[i], 1)
             << "   " << string(barLength, '#');

        if (i == bestIndex) {
            cout << "  <-- best";
        }
        cout << "\n";
    }

    printLine('-');
    cout << " Best direction : " << ORIENTATION_NAMES[bestIndex]
         << " (" << formatDouble(bestAnnual, 2) << " kWh/year)\n";

    cout << "\n WEATHER FACTOR REFERENCE\n";
    printLine('-');

    for (int i = 0; i < NUM_WEATHER; ++i) {
        cout << " " << left << setw(16) << WEATHER_NAMES[i]
             << right << setw(6) << formatDouble(WEATHER_FACTORS[i], 2) << "\n";
    }

    printLine('-');
    cout << " City profiles already include real weather in their sun-hour data.\n";
    cout << " These factors are for manual weather mode, which will be added later.\n";

    waitForEnter();
}

int splitCsvLine(const string& line, string fields[], int maxFields) {
    int count = 0;
    size_t start = 0;

    while (count < maxFields) {
        size_t comma = line.find(',', start);

        if (comma == string::npos) {
            fields[count] = trim(line.substr(start));
            ++count;
            break;
        }

        fields[count] = trim(line.substr(start, comma - start));
        ++count;
        start = comma + 1;
    }

    return count;
}

int findCsvColumn(const string headers[], int headerCount, const string& name) {
    for (int i = 0; i < headerCount; ++i) {
        if (headers[i] == name) {
            return i;
        }
    }
    return -1;
}

bool parseDoubleField(const string fields[], int fieldCount, int column, double& value) {
    if (column < 0 || column >= fieldCount) {
        return false;
    }

    istringstream parser(fields[column]);
    double parsed = 0.0;

    if (!(parser >> parsed)) {
        return false;
    }

    value = parsed;
    return true;
}

bool parseIntField(const string fields[], int fieldCount, int column, int& value) {
    if (column < 0 || column >= fieldCount) {
        return false;
    }

    istringstream parser(fields[column]);
    int parsed = 0;

    if (!(parser >> parsed)) {
        return false;
    }

    value = parsed;
    return true;
}

struct CsvCityRecord {
    CityProfile profile;
    CityClimate climate;
    bool monthsSet[NUM_MONTHS];
    int monthsFound;
    bool hasLatitude;
    bool hasLongitude;
};

void initializeCsvRecord(CsvCityRecord& record, const string& name) {
    record.profile.name = name;
    record.profile.latitude = 0.0;
    record.profile.annualSun = 0.0;
    record.climate.longitude = 0.0;
    record.monthsFound = 0;
    record.hasLatitude = false;
    record.hasLongitude = false;

    for (int month = 0; month < NUM_MONTHS; ++month) {
        record.profile.monthlySun[month] = 0.0;
        record.climate.monthlyTemp[month] = 0.0;
        record.climate.monthlySunshine[month] = 0.0;
        record.climate.monthlyCloud[month] = 0.0;
        record.monthsSet[month] = false;
    }
}

void importWeatherData() {
    printLine();
    cout << " IMPORT WEATHER DATA\n";
    printLine();

    ifstream file("weather_monthly.csv");

    if (!file) {
        cout << "\n weather_monthly.csv was not found in the project folder.\n";
        cout << "\n Expected header:\n";
        cout << "   city,latitude,longitude,month,peak_sun_hours,\n";
        cout << "   radiation_mj_m2_day,avg_temp_c,avg_sunshine_hours,\n";
        cout << "   avg_cloud_cover,period,source\n";
        cout << "\n Use menu 7 option 2 to export a fresh file first.\n";
        waitForEnter();
        return;
    }

    string line;
    string headers[16];
    int headerCount = 0;
    bool headerFound = false;

    while (getline(file, line)) {
        line = trim(line);

        if (line.empty() || line[0] == '#') {
            continue;
        }

        headerCount = splitCsvLine(line, headers, 16);
        headerFound = true;
        break;
    }

    if (!headerFound) {
        cout << "\n The CSV file is empty.\n";
        waitForEnter();
        return;
    }

    int cityCol = findCsvColumn(headers, headerCount, "city");
    int latCol = findCsvColumn(headers, headerCount, "latitude");
    int lonCol = findCsvColumn(headers, headerCount, "longitude");
    int monthCol = findCsvColumn(headers, headerCount, "month");
    int sunCol = findCsvColumn(headers, headerCount, "peak_sun_hours");
    int tempCol = findCsvColumn(headers, headerCount, "avg_temp_c");
    int shineCol = findCsvColumn(headers, headerCount, "avg_sunshine_hours");
    int cloudCol = findCsvColumn(headers, headerCount, "avg_cloud_cover");

    if (cityCol < 0 || latCol < 0 || monthCol < 0 || sunCol < 0) {
        cout << "\n The CSV header is missing required columns.\n";
        cout << " Required: city, latitude, month, peak_sun_hours.\n";
        waitForEnter();
        return;
    }

    const int MAX_CSV_CITIES = 20;
    CsvCityRecord records[MAX_CSV_CITIES];
    int cityCount = 0;
    int skippedRows = 0;

    while (getline(file, line)) {
        line = trim(line);

        if (line.empty() || line[0] == '#') {
            continue;
        }

        string fields[16];
        int fieldCount = splitCsvLine(line, fields, 16);

        if (fieldCount <= cityCol || fields[cityCol].empty()) {
            ++skippedRows;
            continue;
        }

        string cityName = fields[cityCol];
        double latitude = 0.0;
        int month = 0;
        double sunHours = 0.0;

        bool ok = parseDoubleField(fields, fieldCount, latCol, latitude)
               && parseIntField(fields, fieldCount, monthCol, month)
               && parseDoubleField(fields, fieldCount, sunCol, sunHours);

        if (!ok || latitude < -90.0 || latitude > 90.0
                || month < 1 || month > NUM_MONTHS
                || sunHours < 0.0 || sunHours > 24.0) {
            ++skippedRows;
            continue;
        }

        int index = -1;

        for (int i = 0; i < cityCount; ++i) {
            if (records[i].profile.name == cityName) {
                index = i;
                break;
            }
        }

        if (index == -1) {
            if (cityCount >= MAX_CSV_CITIES) {
                ++skippedRows;
                continue;
            }

            index = cityCount;
            initializeCsvRecord(records[index], cityName);
            ++cityCount;
        }

        CsvCityRecord& record = records[index];
        record.profile.latitude = latitude;
        record.hasLatitude = true;

        double value = 0.0;

        if (parseDoubleField(fields, fieldCount, lonCol, value)
                && value >= -180.0 && value <= 180.0) {
            record.climate.longitude = value;
            record.hasLongitude = true;
        }

        if (parseDoubleField(fields, fieldCount, tempCol, value)) {
            record.climate.monthlyTemp[month - 1] = value;
        }
        if (parseDoubleField(fields, fieldCount, shineCol, value)) {
            record.climate.monthlySunshine[month - 1] = value;
        }
        if (parseDoubleField(fields, fieldCount, cloudCol, value)) {
            record.climate.monthlyCloud[month - 1] = value;
        }

        record.profile.monthlySun[month - 1] = sunHours;

        if (!record.monthsSet[month - 1]) {
            record.monthsSet[month - 1] = true;
            ++record.monthsFound;
        }
    }

    file.close();

    int validIndexes[MAX_CSV_CITIES];
    int validCount = 0;

    for (int i = 0; i < cityCount; ++i) {
        if (!records[i].hasLatitude || records[i].monthsFound != NUM_MONTHS) {
            continue;
        }

        double total = 0.0;

        for (int month = 0; month < NUM_MONTHS; ++month) {
            total += records[i].profile.monthlySun[month];
        }

        records[i].profile.annualSun = total / NUM_MONTHS;
        validIndexes[validCount] = i;
        ++validCount;
    }

    if (validCount == 0) {
        cout << "\n No complete city was found in weather_monthly.csv.\n";
        cout << " Each city needs a latitude and all 12 months.\n";
        waitForEnter();
        return;
    }

    cout << "\n Cities found in weather_monthly.csv:\n";

    for (int j = 0; j < validCount; ++j) {
        const CsvCityRecord& record = records[validIndexes[j]];
        cout << "  " << (j + 1) << ". "
             << left << setw(14) << record.profile.name << right
             << " lat " << formatDouble(record.profile.latitude, 2)
             << "   avg " << formatDouble(record.profile.annualSun, 2)
             << " h/day\n";
    }

    if (skippedRows > 0) {
        cout << "\n Skipped invalid rows: " << skippedRows << "\n";
    }

    int choice = readInt(" Select city to import: ", 1, validCount) - 1;
    CsvCityRecord chosen = records[validIndexes[choice]];

    for (int i = 0; i < NUM_CITIES; ++i) {
        if (chosen.profile.name == CITIES[i].name) {
            chosen.profile.name += " (imported)";
            break;
        }
    }

    g_importedCity = chosen.profile;
    g_importedClimate = chosen.climate;
    g_hasImportedCity = true;

    cout << "\n Imported successfully.\n";
    cout << " Name      : " << chosen.profile.name << '\n';
    cout << " Latitude  : " << formatDouble(chosen.profile.latitude, 4) << " degrees\n";

    if (chosen.hasLongitude) {
        cout << " Longitude : " << formatDouble(chosen.climate.longitude, 5) << " degrees\n";
    }

    cout << " Average   : " << formatDouble(chosen.profile.annualSun, 2) << " h/day\n";
    cout << " Monthly   :";

    for (int month = 0; month < NUM_MONTHS; ++month) {
        cout << " " << formatDouble(chosen.profile.monthlySun[month], 2);
    }

    cout << "\n\n The imported city is now available as city "
         << (NUM_CITIES + 1) << " in the city menus.\n";

    waitForEnter();
}

void exportWeatherData() {
    ofstream file("weather_monthly.csv");

    if (!file) {
        printLine();
        cout << " Could not create weather_monthly.csv.\n";
        waitForEnter();
        return;
    }

    file << "city,latitude,longitude,month,peak_sun_hours,radiation_mj_m2_day,"
         << "avg_temp_c,avg_sunshine_hours,avg_cloud_cover,period,source\n";

    for (int city = 0; city < NUM_CITIES; ++city) {
        for (int month = 0; month < NUM_MONTHS; ++month) {
            file << fixed
                 << CITIES[city].name << ","
                 << setprecision(4) << CITIES[city].latitude << ","
                 << setprecision(5) << CITY_CLIMATE[city].longitude << ","
                 << (month + 1) << ","
                 << setprecision(2) << CITIES[city].monthlySun[month] << ","
                 << setprecision(2) << CITIES[city].monthlySun[month] * 3.6 << ","
                 << setprecision(1) << CITY_CLIMATE[city].monthlyTemp[month] << ","
                 << setprecision(2) << CITY_CLIMATE[city].monthlySunshine[month] << ","
                 << setprecision(1) << CITY_CLIMATE[city].monthlyCloud[month] << ","
                 << "2025,Open-Meteo Historical Weather API\n";
        }
    }

    file.close();

    printLine();
    cout << " WEATHER DATA EXPORTED\n";
    printLine();
    cout << " File   : weather_monthly.csv\n";
    cout << " Cities : " << NUM_CITIES << "\n";
    cout << " Rows   : " << (NUM_CITIES * NUM_MONTHS) << " (cities x months)\n";
    cout << " Data   : peak sun hours, radiation, temperature, sunshine, cloud cover\n";
    cout << " The file can be imported again and contains one city-month per row.\n";

    waitForEnter();
}

void runWeatherData() {
    int choice = -1;

    while (choice != 0) {
        printLine();
        cout << " WEATHER DATA\n";
        printLine();
        cout << "  1. Import a city from weather_monthly.csv\n";
        cout << "  2. Export all 8 cities to weather_monthly.csv\n";
        cout << "  0. Back to main menu\n";
        printLine('-');

        choice = readInt(" Enter choice: ", 0, 2);

        if (choice == 1) {
            importWeatherData();
        } else if (choice == 2) {
            exportWeatherData();
        }
    }
}

void runSaveReport(const Analysis& analysis) {
    if (!requireAnalysis(analysis)) {
        return;
    }

    const Result& best = analysis.results[0];
    const CityProfile& city = analysis.city;
    int bestMonth = bestMonthIndex(best);
    int worstMonth = worstMonthIndex(best);

    string filename = "solar_report_"
                    + timestampText("%Y%m%d_%H%M%S")
                    + ".txt";

    ofstream report(filename);

    if (!report) {
        printLine();
        cout << " Could not create the report file.\n";
        waitForEnter();
        return;
    }

    report << fixed << setprecision(2);
    report << string(LINE_WIDTH, '=') << "\n";
    report << " SOLAR PANEL EFFICIENCY ESTIMATOR - ANALYSIS REPORT\n";
    report << string(LINE_WIDTH, '=') << "\n";
    report << " Generated  : " << timestampText("%d %b %Y %H:%M:%S") << "\n";
    report << " Course     : Fundamentals of Computer Programming\n";
    report << " Section    : BSAI-3A\n";
    report << " Team       : Hamail Ahmad (585160), Manahil Fatima (593296), "
           << "Zaib Fatima (612199)\n";
    report << string(LINE_WIDTH, '-') << "\n";
    report << " LOCATION\n";
    report << " City       : " << city.name << "\n";
    report << " Latitude   : " << city.latitude << " degrees\n";
    report << " Sun hours  : " << city.annualSun
           << " h/day (annual average, weather included)\n";
    report << string(LINE_WIDTH, '-') << "\n";
    report << " CONFIGURATION\n";
    report << " Name       : " << best.config.name << "\n";
    report << " Panels     : " << best.config.panelWatts
           << " W x " << best.config.panelCount << "\n";
    report << " System     : " << systemSizeKW(best.config) << " kW\n";
    report << " Tilt       : " << best.config.tilt << " degrees (factor "
           << tiltFactorFor(best.config.tilt, city.latitude) << ")\n";
    report << " Direction  : " << ORIENTATION_NAMES[best.config.orientationIndex]
           << " (factor " << orientationFactorFor(best.config.orientationIndex) << ")\n";
    report << " Performance : " << best.performance << " %\n";
    report << string(LINE_WIDTH, '-') << "\n";
    report << " RESULTS\n";
    report << " Daily      : " << best.dailyKWh << " kWh/day\n";
    report << " Monthly avg: " << best.annualKWh / 12.0 << " kWh/month\n";
    report << " Yearly     : " << best.annualKWh << " kWh/year\n";
    report << " Best month : " << MONTH_NAMES[bestMonth] << " ("
           << best.monthlyKWh[bestMonth] << " kWh)\n";
    report << " Weak month : " << MONTH_NAMES[worstMonth] << " ("
           << best.monthlyKWh[worstMonth] << " kWh)\n";
    report << string(LINE_WIDTH, '-') << "\n";
    report << " MONTHLY BREAKDOWN\n";
    report << left << setw(12) << "Month"
           << right << setw(8) << "Sun h"
           << setw(8) << "Days"
           << setw(14) << "Monthly kWh" << "\n";

    for (int month = 0; month < NUM_MONTHS; ++month) {
        report << left << setw(12) << MONTH_NAMES[month]
               << right << setw(8) << city.monthlySun[month]
               << setw(8) << MONTH_DAYS[month]
               << setw(14) << best.monthlyKWh[month] << "\n";
    }

    report << string(LINE_WIDTH, '-') << "\n";

    if (analysis.count > 1) {
        report << " CONFIGURATION COMPARISON\n";
        report << left << setw(5) << "Rank"
               << setw(20) << "Configuration"
               << right << setw(8) << "kW"
               << setw(10) << "Daily"
               << setw(12) << "Yearly" << "\n";

        for (int i = 0; i < analysis.count; ++i) {
            const Result& result = analysis.results[i];

            report << left << setw(5) << (i + 1)
                   << setw(20) << shortenedName(result.config.name, 18)
                   << right << setw(8) << systemSizeKW(result.config)
                   << setw(10) << result.dailyKWh
                   << setw(12) << result.annualKWh << "\n";
        }

        report << string(LINE_WIDTH, '-') << "\n";
    }

    report << " NOTES\n";
    report << " - City sun hours already include real weather.\n";
    report << " - Performance includes tilt, orientation, and system losses.\n";
    report << " - Financial results are not included in this report.\n";
    report << " - Results are estimates, not a professional site survey.\n";
    report << string(LINE_WIDTH, '=') << "\n";

    report.close();

    printLine();
    cout << " REPORT SAVED\n";
    printLine();
    cout << " File : " << filename << "\n";
    cout << " Location : " << city.name << '\n';
    cout << " Configuration : " << best.config.name << '\n';
    cout << " Yearly output : " << formatDouble(best.annualKWh, 2) << " kWh\n";

    if (analysis.count > 1) {
        cout << " The report also contains the full comparison table.\n";
    }

    waitForEnter();
}

void runHelp() {
    printLine();
    cout << " FORMULAS & HELP\n";
    printLine();
    cout << " CORE FORMULAS\n";
    cout << "   system kW     = panel W x panel count / 1000\n";
    cout << "   tilt factor   = cos(tilt - |latitude|), clamped 0..1\n";
    cout << "   daily kWh     = system kW x sun hours x tilt factor\n";
    cout << "                   x orientation factor x performance ratio\n";
    cout << "   monthly kWh   = daily kWh x days in that month\n";
    cout << "   annual kWh    = sum of all 12 monthly values\n";
    cout << "   performance   = actual output / ideal output x 100\n";
    printLine('-');
    cout << " DEFAULT VALUES\n";
    cout << "   Performance ratio : " << formatDouble(SYSTEM_DERATE, 2) << "\n";
    cout << "   Orientation       : South 1.00, SE/SW 0.95, E/W 0.80,\n";
    cout << "                       NE/NW 0.60, North 0.45\n";
    cout << "   Weather (manual)  : Clear 1.00, Partly 0.80, Cloudy 0.55,\n";
    cout << "                       Rainy 0.25, Hazy 0.60\n";
    printLine('-');
    cout << " IMPORTANT RULES\n";
    cout << "   - Panel watts already include panel efficiency.\n";
    cout << "   - City sun hours already include real weather.\n";
    cout << "   - Do not apply a weather factor to city data.\n";
    cout << "   - Use each month's own sun hours and day count.\n";
    printLine('-');
    cout << " CSV FORMAT (weather_monthly.csv)\n";
    cout << "   One row per city per month: " << NUM_CITIES << " cities x "
         << NUM_MONTHS << " months = " << (NUM_CITIES * NUM_MONTHS) << " rows.\n";
    cout << "   Columns: city, latitude, longitude, month, peak_sun_hours,\n";
    cout << "   radiation_mj_m2_day, avg_temp_c, avg_sunshine_hours,\n";
    cout << "   avg_cloud_cover, period, source\n";
    cout << "   Menu 7 imports one city from the file or exports all 8 cities.\n";
    printLine('-');
    cout << " DATA SOURCE\n";
    cout << "   Open-Meteo Historical Weather API (2025)\n";
    cout << "   Daily radiation in MJ/m2 divided by 3.6 gives sun hours.\n";
    printLine('-');
    cout << " LIMITATIONS\n";
    cout << "   Simplified tilt/orientation model; no shading, dust, ageing,\n";
    cout << "   roof geometry, or financing. Educational estimate only.\n";
    printLine();

    waitForEnter();
}

void runDemo(Analysis& analysis) {
    const CityProfile& city = CITIES[2];   // Islamabad

    PanelConfig configs[5] = {
        {"Large 700W x 6", 700.0, 6, 34.0, 0},
        {"Standard 550W x 4", 550.0, 4, 34.0, 0},
        {"Flat 550W x 4", 550.0, 4, 0.0, 0},
        {"East 550W x 4", 550.0, 4, 34.0, 3},
        {"Budget 550W x 2", 550.0, 2, 34.0, 0}
    };

    printLine();
    cout << " DEMO MODE - ISLAMABAD\n";
    printLine();
    cout << " Running five preset configurations for the viva...\n\n";

    for (int i = 0; i < 5; ++i) {
        calculateResult(analysis.results[i], configs[i], city);
    }

    analysis.city = city;
    analysis.count = 5;
    analysis.valid = true;

    sortResultsByAnnual(analysis.results, analysis.count);

    printComparisonTable(analysis);
    printAnnualBarChart(analysis);

    const Result& best = analysis.results[0];
    int bestMonth = bestMonthIndex(best);
    int worstMonth = worstMonthIndex(best);

    cout << "\n Best configuration : " << best.config.name << '\n';
    cout << " Best month         : " << MONTH_NAMES[bestMonth] << " ("
         << formatDouble(best.monthlyKWh[bestMonth], 1) << " kWh)\n";
    cout << " Weakest month      : " << MONTH_NAMES[worstMonth] << " ("
         << formatDouble(best.monthlyKWh[worstMonth], 1) << " kWh)\n";
    cout << " The demo result is saved. Menus 3, 4, and 5 can now analyse it.\n";

    waitForEnter();
}

// ---------------------------------------------------------------------------
// Engine self-test
// Run with: ./run.sh --test
// ---------------------------------------------------------------------------
int runEngineTests() {
    printLine();
    cout << " CALCULATION ENGINE SELF-TEST\n";
    printLine();
    cout << " City    : Islamabad\n";
    cout << " System  : 550 W x 10 = 5.5 kW\n";
    cout << " Derate  : " << fixed << setprecision(2) << SYSTEM_DERATE << "\n";
    printLine('-');

    struct EngineTest {
        string name;
        double tilt;
        int orientationIndex;
        double expectedDaily;
        double expectedAnnual;
    };

    // Orientation index 0 = South, 3 = East.
    // CITIES[2] is Islamabad.
    const EngineTest tests[3] = {
        {"34 deg, South", 34.0, 0, 21.69, 7926.30},
        {" 0 deg, South", 0.0, 0, 18.05, 6595.61},
        {"34 deg, East ", 34.0, 3, 17.35, 6341.04}
    };

    int passed = 0;

    for (int i = 0; i < 3; ++i) {
        PanelConfig config;
        config.name = "Engine test";
        config.panelWatts = 550.0;
        config.panelCount = 10;
        config.tilt = tests[i].tilt;
        config.orientationIndex = tests[i].orientationIndex;

        Result result;
        calculateResult(result, config, CITIES[2]);

        double dailyError = fabs(result.dailyKWh - tests[i].expectedDaily)
                          / tests[i].expectedDaily * 100.0;
        double annualError = fabs(result.annualKWh - tests[i].expectedAnnual)
                           / tests[i].expectedAnnual * 100.0;
        bool pass = (dailyError <= 1.0 && annualError <= 1.0);

        cout << " Test " << (i + 1) << ": " << tests[i].name << "\n";
        cout << "   Daily  : " << fixed << setprecision(2)
             << result.dailyKWh << " kWh  (expected "
             << tests[i].expectedDaily << ")\n";
        cout << "   Annual : " << fixed << setprecision(2)
             << result.annualKWh << " kWh  (expected "
             << tests[i].expectedAnnual << ")\n";
        cout << "   Status : " << (pass ? "PASS" : "FAIL") << "\n\n";

        if (pass) {
            ++passed;
        }
    }

    printLine('-');
    cout << " Result: " << passed << " of 3 tests passed.\n";
    printLine();

    return (passed == 3) ? 0 : 1;
}

// ---------------------------------------------------------------------------
// Program entry point
// ---------------------------------------------------------------------------
int main(int argc, char* argv[]) {
    if (argc > 1 && string(argv[1]) == "--test") {
        return runEngineTests();
    }

    Analysis analysis;
    analysis.count = 0;
    analysis.valid = false;

    printBanner();

    cout << "\n Data loaded: " << NUM_CITIES << " cities, "
         << NUM_ORIENTATIONS << " orientations, "
         << NUM_WEATHER << " weather presets, "
         << MAX_CONFIGS << " configuration slots.\n";
    cout << " Calculation engine ready. Verify with: ./run.sh --test\n";
    cout << " All console features are active. Try demo mode from menu 9.\n";

    int choice = -1;

    while (choice != 0) {
        printMenu();
        choice = readInt(" Enter choice: ", 0, 9);

        switch (choice) {
            case 1:
                runQuickEstimate(analysis);
                break;
            case 2:
                runComparison(analysis);
                break;
            case 3:
                runMonthlySimulation(analysis);
                break;
            case 4:
                runTiltOptimizer(analysis);
                break;
            case 5:
                runWeatherOrientation(analysis);
                break;
            case 6:
                runSaveReport(analysis);
                break;
            case 7:
                runWeatherData();
                break;
            case 8:
                runHelp();
                break;
            case 9:
                runDemo(analysis);
                break;
            case 0:
                cout << "\n Goodbye!\n";
                break;
        }
    }

    return 0;
}
