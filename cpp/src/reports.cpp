#include "reports.h"
#include "console_ui.h"
#include "solar_engine.h"
#include "weather_data.h"
#include "input.h"
#include <fstream>
#include <iostream>
#include <iomanip>
using namespace std;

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

    filename = uniqueOutputPath(filename);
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
    report << " Sun hours  : " << weightedPeakSunHours(city)
           << " h/day (day-weighted annual average)\n";
    report << " Data source: " << dataDescription(city) << "\n";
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
    report << " Model       : Standard\n";
    report << " Performance ratio : " << setprecision(3) << best.config.performanceRatio << setprecision(2) << "\n";
    report << " Relative yield : " << best.relativeYield << " %\n";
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
               << setw(8) << daysInMonth(city, month)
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
    report << " - Supplied city PSH includes weather; imported PSH is assumed to do so.\n";
    report << " - Relative yield includes tilt, orientation, and system losses; PR is separate.\n";
    report << " - Financial results are not included in this report.\n";
    report << " - Results are estimates, not a professional site survey.\n";
    report << string(LINE_WIDTH, '=') << "\n";

    report.close();
    if (!report) {
        cout << " Report write failed: " << filename << "\n";
        waitForEnter();
        return;
    }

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
