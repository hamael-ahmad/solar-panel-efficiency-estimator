#pragma once
#include "solar_engine.h"
#include <optional>
#include <vector>
#include <string>

struct CityClimate {
    double longitude;
    double monthlyTemp[NUM_MONTHS];
    double monthlySunshine[NUM_MONTHS];
    double monthlyCloud[NUM_MONTHS];
};

extern const CityProfile CITIES[NUM_CITIES];
extern const CityClimate CITY_CLIMATE[NUM_CITIES];
extern const std::string ORIENTATION_NAMES[NUM_ORIENTATIONS];
extern const double ORIENTATION_FACTORS[NUM_ORIENTATIONS];
extern const std::string WEATHER_NAMES[NUM_WEATHER];
extern const double WEATHER_FACTORS[NUM_WEATHER];
extern const std::string MONTH_NAMES[NUM_MONTHS];
extern const int MONTH_DAYS[NUM_MONTHS];

struct ImportedWeather {
    CityProfile profile;
    std::optional<double> longitude;
};
struct WeatherImportResult {
    std::vector<ImportedWeather> cities;
    std::string missingOptional;
    std::string error;
};

WeatherImportResult loadWeatherCsv(const std::string& path);
bool writeBuiltInWeatherCsv(const std::string& path, std::string& error);
std::string dataDescription(const CityProfile& city);
