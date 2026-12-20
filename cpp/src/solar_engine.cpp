#include "solar_engine.h"
#include "weather_data.h"
#include <cmath>
using namespace std;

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
                      double sunHours, double weatherFactor) {
    return systemSizeKW(config)
         * sunHours
         * tiltFactorFor(config.tilt, latitude)
         * orientationFactorFor(config.orientationIndex)
         * weatherFactor
         * config.performanceRatio;
}

double calculateMonthly(const PanelConfig& config, const CityProfile& city,
                        int monthIndex) {
    if (monthIndex < 0 || monthIndex >= NUM_MONTHS) {
        return 0.0;
    }
    return calculateDaily(config, city.latitude, city.monthlySun[monthIndex])
         * daysInMonth(city, monthIndex);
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
    result.annualKWh = 0.0;

    for (int month = 0; month < NUM_MONTHS; ++month) {
        result.monthlyKWh[month] = calculateMonthly(config, city, month);
        result.annualKWh += result.monthlyKWh[month];
    }

    result.dailyKWh = result.annualKWh / daysInYear(city);
    // Combined model coefficient, defined even for zero available sunlight.
    result.relativeYield = tiltFactorFor(config.tilt, city.latitude)
        * orientationFactorFor(config.orientationIndex) * config.performanceRatio * 100.0;
}

// ---------------------------------------------------------------------------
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

int daysInMonth(const CityProfile& city, int monthIndex) {
    if (monthIndex < 0 || monthIndex >= NUM_MONTHS) return 0;
    const int year = city.year;
    bool leap = year != 0 && year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
    return MONTH_DAYS[monthIndex] + (monthIndex == 1 && leap ? 1 : 0);
}

int daysInYear(const CityProfile& city) {
    int total = 0;
    for (int month = 0; month < NUM_MONTHS; ++month) total += daysInMonth(city, month);
    return total;
}

double weightedPeakSunHours(const CityProfile& city) {
    double total = 0;
    for (int month = 0; month < NUM_MONTHS; ++month) {
        total += city.monthlySun[month] * daysInMonth(city, month);
    }
    return total / daysInYear(city);
}
