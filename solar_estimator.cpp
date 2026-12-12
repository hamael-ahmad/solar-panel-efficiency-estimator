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

// Optional imported weather profile. When loaded, it appears as a ninth city.
bool g_hasImportedCity = false;
CityProfile g_importedCity;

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

void importWeatherData() {
    printLine();
    cout << " IMPORT WEATHER DATA\n";
    printLine();

    ifstream file("weather_monthly.csv");

    if (!file) {
        cout << "\n weather_monthly.csv was not found in the project folder.\n";
        cout << "\n Expected format:\n";
        cout << "   name,My city\n";
        cout << "   latitude,33.6844\n";
        cout << "   1,3.01\n";
        cout << "   2,3.59\n";
        cout << "   ...\n";
        cout << "   12,2.57\n";
        cout << "\n Use menu 7 option 2 to export a working example first.\n";
        waitForEnter();
        return;
    }

    CityProfile loaded;
    loaded.name = "Imported weather data";
    loaded.latitude = 0.0;
    loaded.annualSun = 0.0;

    double monthlyValues[NUM_MONTHS] = {0};
    bool monthsSet[NUM_MONTHS] = {false};
    bool hasLatitude = false;
    int monthsFound = 0;

    string line;

    while (getline(file, line)) {
        line = trim(line);

        if (line.empty() || line[0] == '#') {
            continue;
        }

        size_t comma = line.find(',');
        if (comma == string::npos) {
            continue;
        }

        string key = trim(line.substr(0, comma));
        string value = trim(line.substr(comma + 1));

        if (key == "name") {
            if (!value.empty()) {
                loaded.name = value;
            }
        } else if (key == "latitude") {
            istringstream parser(value);
            if (parser >> loaded.latitude) {
                hasLatitude = true;
            }
        } else {
            istringstream keyParser(key);
            int month = 0;

            if (!(keyParser >> month) || month < 1 || month > NUM_MONTHS) {
                continue;
            }

            istringstream valueParser(value);
            double hours = 0.0;

            if (!(valueParser >> hours) || hours < 0.0 || hours > 24.0) {
                continue;
            }

            monthlyValues[month - 1] = hours;

            if (!monthsSet[month - 1]) {
                monthsSet[month - 1] = true;
                ++monthsFound;
            }
        }
    }

    file.close();

    bool valid = hasLatitude
              && loaded.latitude >= -90.0
              && loaded.latitude <= 90.0
              && monthsFound == NUM_MONTHS;

    if (!valid) {
        cout << "\n The file is incomplete or invalid.\n";
        cout << " It must contain a latitude and all 12 months (1-12).\n";
        cout << " Each sun-hour value must be between 0 and 24.\n";
        waitForEnter();
        return;
    }

    double total = 0.0;

    for (int month = 0; month < NUM_MONTHS; ++month) {
        loaded.monthlySun[month] = monthlyValues[month];
        total += monthlyValues[month];
    }

    loaded.annualSun = total / NUM_MONTHS;

    for (int i = 0; i < NUM_CITIES; ++i) {
        if (loaded.name == CITIES[i].name) {
            loaded.name += " (imported)";
            break;
        }
    }

    g_importedCity = loaded;
    g_hasImportedCity = true;

    cout << "\n Imported successfully.\n";
    cout << " Name     : " << loaded.name << '\n';
    cout << " Latitude : " << formatDouble(loaded.latitude, 2) << " degrees\n";
    cout << " Average  : " << formatDouble(loaded.annualSun, 2) << " h/day\n";
    cout << " Monthly  :";

    for (int month = 0; month < NUM_MONTHS; ++month) {
        cout << " " << formatDouble(loaded.monthlySun[month], 2);
    }

    cout << "\n\n The imported city is now available as city "
         << (NUM_CITIES + 1) << " in the city menus.\n";

    waitForEnter();
}

void exportWeatherData(const Analysis& analysis) {
    if (!requireAnalysis(analysis)) {
        return;
    }

    const CityProfile& city = analysis.city;
    ofstream file("weather_monthly.csv");

    if (!file) {
        printLine();
        cout << " Could not create weather_monthly.csv.\n";
        waitForEnter();
        return;
    }

    file << fixed;
    file << "name," << city.name << "\n";
    file << setprecision(4);
    file << "latitude," << city.latitude << "\n";
    file << setprecision(2);

    for (int month = 0; month < NUM_MONTHS; ++month) {
        file << (month + 1) << "," << city.monthlySun[month] << "\n";
    }

    file.close();

    printLine();
    cout << " WEATHER DATA EXPORTED\n";
    printLine();
    cout << " File : weather_monthly.csv\n";
    cout << " City : " << city.name << '\n';
    cout << " This file can be imported again or used by the web app.\n";

    waitForEnter();
}

void runWeatherData(Analysis& analysis) {
    int choice = -1;

    while (choice != 0) {
        printLine();
        cout << " WEATHER DATA\n";
        printLine();
        cout << "  1. Import weather_monthly.csv\n";
        cout << "  2. Export current city data\n";
        cout << "  0. Back to main menu\n";
        printLine('-');

        choice = readInt(" Enter choice: ", 0, 2);

        if (choice == 1) {
            importWeatherData();
        } else if (choice == 2) {
            exportWeatherData(analysis);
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
    cout << " CSV FORMAT FOR IMPORT\n";
    cout << "   name,My city\n";
    cout << "   latitude,33.6844\n";
    cout << "   1,3.01\n";
    cout << "   2,3.59\n";
    cout << "   ...\n";
    cout << "   12,2.57\n";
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
                runWeatherData(analysis);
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
