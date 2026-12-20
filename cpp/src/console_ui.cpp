#include "console_ui.h"
#include "solar_engine.h"
#include "advanced_engine.h"
#include <filesystem>
#include <cstdlib>
#include "weather_data.h"
#include "input.h"
#include <iostream>
#include <iomanip>
#include <cmath>
#include <algorithm>
using namespace std;

namespace { double sessionTariff = DEFAULT_ILLUSTRATIVE_TARIFF; double sessionPR = DEFAULT_PERFORMANCE_RATIO; bool g_hasImportedCity = false; CityProfile g_importedCity{}; }

void printBanner() {
    printLine();
    printCentered("SOLAR PANEL EFFICIENCY ESTIMATOR");
    printCentered("v1.2 - Standard and Advanced Console");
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
    cout << " 10. Performance ratio setting (" << formatDouble(sessionPR, 3) << ")\n";
    cout << " 11. Paired Standard / Advanced (verified hourly ERA5)\n";
    cout << " 12. Illustrative tariff (" << formatDouble(sessionTariff,2) << " PKR/kWh)\n";
    cout << "  0. Exit\n";
    printLine('-');
}

// ---------------------------------------------------------------------------
// Input helpers
// ---------------------------------------------------------------------------
static CityProfile selectCity() {
    cout << " Available cities:\n";

    for (int i = 0; i < NUM_CITIES; ++i) {
        cout << "  " << (i + 1) << ". "
             << left << setw(12) << CITIES[i].name << right
             << " latitude " << formatDouble(CITIES[i].latitude, 2)
             << "   average " << formatDouble(weightedPeakSunHours(CITIES[i]), 2)
             << " h/day\n";
    }

    int totalChoices = NUM_CITIES;

    if (g_hasImportedCity) {
        ++totalChoices;
        cout << "  " << totalChoices << ". "
             << left << setw(12) << g_importedCity.name << right
             << " latitude " << formatDouble(g_importedCity.latitude, 2)
             << "   average " << formatDouble(weightedPeakSunHours(g_importedCity), 2)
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
    config.performanceRatio = sessionPR;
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
    cout << " Sun hours        : " << formatDouble(weightedPeakSunHours(city), 2)
         << " h/day (day-weighted annual average)\n";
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
    cout << " Performance ratio: " << formatDouble(config.performanceRatio, 3) << "\n";
    cout << " Relative yield   : " << formatDouble(result.relativeYield, 2) << " %\n";
    cout << " Data source      : " << dataDescription(city) << "\n";
    printLine('-');
    cout << " Daily output     : " << formatDouble(result.dailyKWh, 2) << " kWh/day\n";
    cout << " Monthly average  : " << formatDouble(result.annualKWh / 12.0, 2)
         << " kWh/month\n";
    cout << " Yearly output    : " << formatDouble(result.annualKWh, 2) << " kWh/year\n";
    const auto value = estimateValue(result.annualKWh, sessionTariff);
    cout << " Indicative monthly value : " << formatDouble(value.monthlyPKR,2) << " PKR/month\n";
    cout << " Indicative annual value  : " << formatDouble(value.annualPKR,2) << " PKR/year\n";
    cout << " Estimated CO2 avoided    : " << formatDouble(value.annualCO2Kg,2) << " kg/year\n";
    cout << " Illustrative tariff; assumes grid displacement and full energy value.\n";
    printLine();
    cout << " Result saved as the latest analysis.\n";
    cout << " Monthly details and tilt optimization are in later menu options.\n";

    waitForEnter();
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
         << setw(8) << "Yield" << "\n";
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
             << setw(7) << formatDouble(result.relativeYield, 1) << "%\n";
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
    cout << " Results are ranked by yearly output. PR: " << formatDouble(sessionPR, 3) << "\n\n";

    CityProfile city = selectCity();

    int count = readInt(" How many configurations (2-10): ", 2, MAX_CONFIGS);

    for (int i = 0; i < count; ++i) {
        cout << "\n Configuration " << (i + 1) << " of " << count << "\n";
        printLine('-');

        string name = trim(readLine(" Name (Enter for default): "));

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
    cout << " Model         : Standard | PR " << formatDouble(result.config.performanceRatio, 3) << "\n";
    cout << " Data source   : " << dataDescription(analysis.city) << "\n";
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
             << setw(6) << daysInMonth(city, month)
             << setw(14) << formatDouble(result.monthlyKWh[month], 1)
             << "   " << string(barLength, '#') << "\n";
    }

    printLine('-');

    int best = bestMonthIndex(result);
    int worst = worstMonthIndex(result);

    cout << " Annual total  : " << formatDouble(result.annualKWh, 2) << " kWh\n";
    cout << " Average day   : " << formatDouble(result.dailyKWh, 2)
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

    // In the simplified Standard cosine model, latitude is the exact maximum.
    double bestAngle = fabs(city.latitude);
    PanelConfig optimized = baseConfig;
    optimized.tilt = bestAngle;
    double bestAnnual = calculateAnnual(optimized, city);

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

        if (fabs(angle - bestAngle) < 1e-9) {
            cout << "  <-- best";
        }
        cout << "\n";
    }

    printLine('-');
    if (bestAnnual <= 0.0) cout << " All tilts yield zero; there is no unique energy optimum.\n";
    cout << " Best fixed tilt : " << formatDouble(bestAngle, 2) << " deg ("
         << formatDouble(bestAnnual, 2) << " kWh/year)\n";

    double currentAnnual = baseResult.annualKWh;
    if (currentAnnual > 0.0) {
        double gain = max(0.0, (bestAnnual - currentAnnual) / currentAnnual * 100.0);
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
    cout << " The exact model optimum is shown above; table samples every 5 degrees.\n";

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

        if (i == bestIndex && bestAnnual > 0.0) {
            cout << "  <-- best";
        }
        cout << "\n";
    }

    printLine('-');
    if (bestAnnual <= 0.0) cout << " All directions yield zero; no unique energy optimum.\n";
    cout << " Best direction : " << ORIENTATION_NAMES[bestIndex]
         << " (" << formatDouble(bestAnnual, 2) << " kWh/year)\n";

    cout << "\n WEATHER FACTOR REFERENCE\n";
    printLine('-');

    for (int i = 0; i < NUM_WEATHER; ++i) {
        cout << " " << left << setw(16) << WEATHER_NAMES[i]
             << right << setw(6) << formatDouble(WEATHER_FACTORS[i], 2) << "\n";
    }

    printLine('-');
    cout << " Supplied city profiles include weather in their sun-hour data.\n";
    cout << " These factors are reference only; they are not applied to city data.\n";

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
    cout << "   relative yield = tilt factor x direction factor x PR x 100\n";
    printLine('-');
    cout << " DEFAULT VALUES (change PR via menu 10)\n";
    cout << "   Annual-average day = annual energy / days in year\n";
    cout << "   Performance ratio : " << formatDouble(DEFAULT_PERFORMANCE_RATIO, 2) << "\n";
    cout << "   Orientation       : South 1.00, SE/SW 0.95, E/W 0.80,\n";
    cout << "                       NE/NW 0.60, North 0.45\n";
    cout << "   Weather (manual)  : Clear 1.00, Partly 0.80, Cloudy 0.55,\n";
    cout << "                       Rainy 0.25, Hazy 0.60\n";
    printLine('-');
    cout << " IMPORTANT RULES\n";
    cout << "   - Panel watts already include panel efficiency.\n";
    cout << "   - Supplied city sun hours include weather; imported PSH must too.\n";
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
        configs[i].performanceRatio = sessionPR;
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


static void importWeatherData(const string& path) {
    printLine();
    cout << " IMPORT WEATHER DATA\n";
    auto imported = loadWeatherCsv(path);
    if (!imported.error.empty()) {
        cout << " Import rejected: " << imported.error << "\n";
        cout << " The previously selected imported profile has not changed.\n";
        waitForEnter();
        return;
    }
    if (!imported.missingOptional.empty())
        cout << " Optional columns not supplied: " << imported.missingOptional << "\n";
    cout << " Cities found in " << path << ":\n";
    for (size_t i = 0; i < imported.cities.size(); ++i) {
        const auto& profile = imported.cities[i].profile;
        cout << "  " << i+1 << ". " << profile.name << " | "
             << formatDouble(weightedPeakSunHours(profile), 2) << " peak sun h/day\n";
    }
    int choice = readInt(" Select city to import (0 cancels): ", 0, static_cast<int>(imported.cities.size()));
    if (choice == 0) return;
    const auto& chosen = imported.cities[choice-1];
    g_importedCity = chosen.profile;
    for (const auto& city : CITIES) {
        if (g_importedCity.name == city.name) {
            g_importedCity.name += " (imported)";
            break;
        }
    }
    g_hasImportedCity = true;
    cout << " Imported successfully.\n Name: " << g_importedCity.name << "\n";
    cout << " Data source: " << dataDescription(g_importedCity) << "\n";
    cout << " Latitude: " << formatDouble(g_importedCity.latitude, 4) << " degrees\n";
    if (chosen.longitude) cout << " Longitude: " << formatDouble(*chosen.longitude, 5) << " degrees\n";
    cout << " Use city 9 for the imported profile. Imported PSH must already include weather.\n";
    waitForEnter();
}

void runWeatherData() {
    while (true) {
        printLine();
        cout << " WEATHER DATA\n"
             << "  1. Import a city from weather_monthly.csv\n"
             << "  2. Export all 8 cities (new weather_export.csv file)\n"
             << "  3. Import from another CSV file\n"
             << "  0. Back to main menu\n";
        int choice = readInt(" Enter choice: ", 0, 3);
        if (choice == 0) return;
        if (choice == 1) importWeatherData("weather_monthly.csv");
        if (choice == 3) {
            string path = trim(readLine(" CSV path (empty cancels): "));
            if (!path.empty()) importWeatherData(path);
        }
        if (choice == 2) {
            string filename = uniqueOutputPath("weather_export.csv");
            string error;
            if (writeBuiltInWeatherCsv(filename, error)) {
                cout << " WEATHER DATA EXPORTED\n File: " << filename << "\n Cities: 8 | Rows: 96\n";
                cout << " The original import file was not overwritten.\n";
            } else cout << " Export failed: " << error << "\n";
            waitForEnter();
        }
    }
}

void runPerformanceSettings(Analysis& analysis) {
    printLine();
    cout << " PERFORMANCE RATIO (STANDARD MODEL)\n";
    cout << " Current PR: " << formatDouble(sessionPR, 3) << " | Default: 0.85\n";
    cout << " PR models system losses and applies equally to every configuration.\n";
    sessionPR = readDouble(" Enter performance ratio (0-1): ", 0.0, 1.0);
    if (analysis.valid) {
        for (int i = 0; i < analysis.count; ++i) {
            PanelConfig updated = analysis.results[i].config;
            updated.performanceRatio = sessionPR;
            calculateResult(analysis.results[i], updated, analysis.city);
        }
        sortResultsByAnnual(analysis.results, analysis.count);
        cout << " Latest analysis recalculated. Annual energy: "
             << formatDouble(analysis.results[0].annualKWh, 2) << " kWh/year\n";
    }
    cout << " Performance ratio set to " << formatDouble(sessionPR, 3) << ".\n";
    waitForEnter();
}


void runTariffSettings() {
    cout << "\n Illustrative tariff only, not an official electricity price.\n";
    sessionTariff=readDouble(" Tariff (PKR/kWh, 0-10000): ",0,10000);
    cout << " Tariff updated for subsequent estimates.\n";
    waitForEnter();
}

void runPairedEstimate() {
    namespace fs=std::filesystem;
    printLine();
    cout << " PAIRED STANDARD AND ADVANCED — 2025 ERA5\n";
    for(int i=0;i<NUM_CITIES;i++)cout<<"  "<<i+1<<". "<<CITIES[i].name<<'\n';
    const int chosen=readInt(" Select city: ",1,NUM_CITIES)-1;
    const auto& legacy=CITIES[chosen];
    PanelConfig c;
    c.name="Paired estimate";
    cout<<" Direction factors in the menu are Standard model only; Advanced uses solar geometry.\n";
    readPanelValues(c);
    const char* overrideDir=std::getenv("SOLAR_HOURLY_DIR");
    fs::path folder=overrideDir?fs::path(overrideDir):fs::path("../../data/hourly");
    if(!overrideDir&&!fs::is_directory(folder))folder="data/hourly";
    const fs::path file=folder/(hourlySlug(legacy.name)+".csv");
    try {
        const HourlyTrace trace=loadHourlyTrace(file.string());
        if(trace.pairedStandard.name!=legacy.name||trace.pairedStandard.year!=2025||
            std::abs(trace.pairedStandard.latitude-legacy.latitude)>1e-7||
            std::abs(trace.longitude-CITY_CLIMATE[chosen].longitude)>1e-7)
            throw std::runtime_error("Hourly archive does not match selected city/year.");
        Result standard;calculateResult(standard,c,trace.pairedStandard);
        const auto advanced=calculateAdvanced(c,trace);
        const auto stdValue=estimateValue(standard.annualKWh,sessionTariff),advValue=estimateValue(advanced.energy.annualKWh,sessionTariff);
        cout << "\n Source: Open-Meteo ERA5 hourly, Jan-Dec 2025; UTC+5, 8760 intervals.\n";
        cout << " Retrieved: "<<trace.retrievedAt<<"; returned grid "<<trace.gridLatitude<<", "<<trace.gridLongitude<<"\n";
        cout << " Same capacity, geometry, PR, tariff and radiation source for both models.\n";
        cout << left<<setw(20)<<"Month"<<right<<setw(18)<<"Standard kWh"<<setw(18)<<"Advanced kWh"<<'\n';
        for(int m=0;m<12;m++)cout<<left<<setw(20)<<MONTH_NAMES[m]<<right<<setw(18)<<formatDouble(standard.monthlyKWh[m],2)<<setw(18)<<formatDouble(advanced.energy.monthlyKWh[m],2)<<'\n';
        printLine('-');
        cout<<left<<setw(30)<<"Average daily (kWh)"<<right<<setw(17)<<formatDouble(standard.dailyKWh,2)<<setw(17)<<formatDouble(advanced.energy.dailyKWh,2)<<'\n';
        cout<<left<<setw(30)<<"Average monthly (kWh)"<<right<<setw(17)<<formatDouble(standard.annualKWh/12,2)<<setw(17)<<formatDouble(advanced.energy.annualKWh/12,2)<<'\n';
        cout<<left<<setw(30)<<"Annual (kWh)"<<right<<setw(17)<<formatDouble(standard.annualKWh,2)<<setw(17)<<formatDouble(advanced.energy.annualKWh,2)<<'\n';
        cout<<left<<setw(30)<<"Indicative annual PKR"<<right<<setw(17)<<formatDouble(stdValue.annualPKR,2)<<setw(17)<<formatDouble(advValue.annualPKR,2)<<'\n';
        cout<<left<<setw(30)<<"Indicative monthly PKR"<<right<<setw(17)<<formatDouble(stdValue.monthlyPKR,2)<<setw(17)<<formatDouble(advValue.monthlyPKR,2)<<'\n';
        cout<<left<<setw(30)<<"CO2 avoided (kg/year)"<<right<<setw(17)<<formatDouble(stdValue.annualCO2Kg,2)<<setw(17)<<formatDouble(advValue.annualCO2Kg,2)<<'\n';
        if(standard.annualKWh>0)cout<<" Advanced vs Standard: "<<formatDouble(100*(advanced.energy.annualKWh/standard.annualKWh-1),2)<<"%\n";
        else cout<<" Advanced vs Standard: percentage unavailable (zero Standard energy).\n";
        cout<<" Advanced POA: "<<formatDouble(advanced.annualPOA,2)<<" kWh/m2/year; albedo 0.20.\n";
        cout<<" Illustrative value at "<<formatDouble(sessionTariff,2)<<" PKR/kWh; not guaranteed bill savings.\n";
        if(c.performanceRatio>0){
            const auto optimum=optimizeAdvanced(c,trace);
            cout<<" Standard optimum (simplified): "<<formatDouble(std::abs(trace.pairedStandard.latitude),2)<<" degrees South.\n";
            cout<<" Advanced grid optimum (0-90 integer, all 8 directions): "<<formatDouble(optimum.energy.config.tilt,0)<<" degrees "<<ORIENTATION_NAMES[optimum.energy.config.orientationIndex]<<"; "<<formatDouble(optimum.energy.annualKWh,2)<<" kWh/year.\n";
        }else cout<<" Zero PR; no energy-based optimum.\n";
        cout<<" Prior legacy Standard analysis is unchanged.\n";
    } catch(const std::exception& e) {
        Result standard;calculateResult(standard,c,legacy);
        cout<<" Advanced unavailable: "<<e.what()<<"\n";
        cout<<" Original monthly Standard fallback (not a paired comparison): "<<formatDouble(standard.annualKWh,2)<<" kWh/year.\n";
    }
    waitForEnter();
}
