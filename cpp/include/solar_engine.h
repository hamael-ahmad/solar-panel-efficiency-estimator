#pragma once
#include <string>

constexpr int NUM_MONTHS = 12;
constexpr int NUM_CITIES = 8;
constexpr int NUM_ORIENTATIONS = 8;
constexpr int NUM_WEATHER = 5;
constexpr int MAX_CONFIGS = 10;
constexpr double PI = 3.14159265358979323846;
constexpr double DEFAULT_PERFORMANCE_RATIO = 0.85;

struct CityProfile {
    std::string name;
    double latitude{};
    double monthlySun[NUM_MONTHS]{};
    int year{}; // 0 = unspecified; use a representative non-leap calendar.
    std::string source = "Open-Meteo Historical Weather API (dataset attribution)";
};

struct PanelConfig {
    std::string name;
    double panelWatts{};
    int panelCount{};
    double tilt{};
    int orientationIndex{};
    double performanceRatio = DEFAULT_PERFORMANCE_RATIO;
};

struct Result {
    PanelConfig config;
    double dailyKWh{};
    double monthlyKWh[NUM_MONTHS]{};
    double annualKWh{};
    double relativeYield{}; // percentage of horizontal reference, including PR
};

struct Analysis {
    Result results[MAX_CONFIGS];
    int count{};
    CityProfile city;
    bool valid{};
};

int daysInMonth(const CityProfile& city, int monthIndex);
int daysInYear(const CityProfile& city);
double weightedPeakSunHours(const CityProfile& city);
double systemSizeKW(const PanelConfig& config);
double tiltFactorFor(double tilt, double latitude);
double orientationFactorFor(int orientationIndex);
double weatherFactorFor(int weatherIndex);
double calculateDaily(const PanelConfig& config, double latitude, double sunHours,
                      double weatherFactor = 1.0);
double calculateMonthly(const PanelConfig& config, const CityProfile& city, int monthIndex);
double calculateAnnual(const PanelConfig& config, const CityProfile& city);
void calculateResult(Result& result, const PanelConfig& config, const CityProfile& city);
void sortResultsByAnnual(Result results[], int count);
int bestMonthIndex(const Result& result);
int worstMonthIndex(const Result& result);
int runEngineTests();
