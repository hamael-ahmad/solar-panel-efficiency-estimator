#include "solar_engine.h"
#include "weather_data.h"
#include <cmath>
#include <iostream>
#include <numeric>
#include <stdexcept>
using namespace std;

void near(double actual, double expected, double tolerance = 1e-8) {
    if (!isfinite(actual) || abs(actual - expected) > tolerance)
        throw runtime_error("Expected " + to_string(expected) + ", got " + to_string(actual));
}

int main() {
    try {
        CityProfile city{};
        city.name = "Synthetic";
        city.latitude = 30;
        city.year = 2025;
        for (double& sun : city.monthlySun) sun = 5;
        PanelConfig config{"Synthetic", 500, 4, 30, 0, 0.8};
        Result result;
        calculateResult(result, config, city);
        near(systemSizeKW(config), 2);
        near(result.dailyKWh, 8);
        near(result.monthlyKWh[0], 248);
        near(result.monthlyKWh[1], 224);
        near(result.annualKWh, 2920);
        near(result.relativeYield, 80);
        city.year = 2024;
        calculateResult(result, config, city);
        near(result.monthlyKWh[1], 232);
        near(result.annualKWh, 2928);
        near(result.dailyKWh, 8);
        config.performanceRatio = 0;
        calculateResult(result, config, city);
        near(result.annualKWh, 0);
        config.performanceRatio = 1;
        config.orientationIndex = 3;
        calculateResult(result, config, city);
        near(result.dailyKWh, 8);
        near(result.relativeYield, 80);
        for (auto& builtIn : CITIES) {
            config.tilt = 34;
            config.performanceRatio = .85;
            for (int d = 0; d < NUM_ORIENTATIONS; ++d) {
                config.orientationIndex = d;
                calculateResult(result, config, builtIn);
                near(result.dailyKWh * daysInYear(builtIn), result.annualKWh);
                near(accumulate(result.monthlyKWh, result.monthlyKWh + 12, 0.0), result.annualKWh);
                near(calculateAnnual(config, builtIn), result.annualKWh);
            }
        }
        near(tiltFactorFor(30,30),1);
        near(tiltFactorFor(0,30),sqrt(3.0)/2.0);
        cout << "PASS: synthetic hand checks, leap year, PR boundaries, and all 64 city-direction combinations.\n";
        return 0;
    } catch (const exception& e) {
        cerr << "FAIL: " << e.what() << '\n';
        return 1;
    }
}
