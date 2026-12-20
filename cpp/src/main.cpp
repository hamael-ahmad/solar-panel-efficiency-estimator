#include "console_ui.h"
#include "reports.h"
#include "solar_engine.h"
#include "input.h"
#include <iostream>
using namespace std;

int main(int argc, char* argv[]) {
    if (argc > 1 && string(argv[1]) == "--test") {
        return runEngineTests();
    }

    try {
    Analysis analysis{};
    analysis.count = 0;
    analysis.valid = false;

    printBanner();

    cout << "\n Data loaded: " << NUM_CITIES << " cities, "
         << NUM_ORIENTATIONS << " orientations, "
         << NUM_WEATHER << " weather presets, "
         << MAX_CONFIGS << " configuration slots.\n";
    cout << " Calculation engine ready. Verify with: ./run.sh --test\n";
    cout << " Standard model ready. Menu 11 compares paired Standard and Advanced.\n";

    int choice = -1;

    while (choice != 0) {
        printMenu();
        choice = readInt(" Enter choice: ", 0, 12);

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
            case 10:
                runPerformanceSettings(analysis);
                break;
            case 11:
                runPairedEstimate();
                break;
            case 12:
                runTariffSettings();
                break;
            case 0:
                cout << "\n Goodbye!\n";
                break;
        }
    }

    return 0;
    } catch (const InputClosed&) {
        cout << "\n Input ended. Goodbye!\n";
        return 0;
    }
}
