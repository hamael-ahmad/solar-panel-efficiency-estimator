#include "solar_engine.h"
#include "weather_data.h"
#include "input.h"
#include <cmath>
#include <iostream>
#include <iomanip>
using namespace std;

int runEngineTests() {
    printLine();
    cout << " CALCULATION ENGINE SELF-TEST\n";
    printLine();
    cout << " City    : Islamabad\n";
    cout << " System  : 550 W x 10 = 5.5 kW\n";
    cout << " Derate  : " << fixed << setprecision(2) << DEFAULT_PERFORMANCE_RATIO << "\n";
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
        {"34 deg, South", 34.0, 0, 21.72, 7926.30},
        {" 0 deg, South", 0.0, 0, 18.07, 6595.61},
        {"34 deg, East ", 34.0, 3, 17.37, 6341.04}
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
        bool pass = (dailyError <= 0.1 && annualError <= 0.1);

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

