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
 *  Version : v0.1 - Project Skeleton
 *
 *  Build (after Step 2):
 *    g++ -std=c++17 -Wall -Wextra -pedantic solar_estimator.cpp -o solar_estimator
 * ============================================================================
 */

#include <iostream>
#include <iomanip>
#include <string>

using namespace std;

const string PROJECT_TITLE = "SOLAR PANEL EFFICIENCY ESTIMATOR";
const string PROJECT_VERSION = "v0.1 - Project Skeleton";
const int LINE_WIDTH = 78;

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
    cout << "  1. Quick estimate                 (coming soon)\n";
    cout << "  2. Compare configurations         (coming soon)\n";
    cout << "  3. 12-month simulation            (coming soon)\n";
    cout << "  4. Tilt-angle optimizer           (coming soon)\n";
    cout << "  5. Weather & orientation          (coming soon)\n";
    cout << "  6. Save report                    (coming soon)\n";
    cout << "  7. Import weather data            (coming soon)\n";
    cout << "  8. Formulas & help                (coming soon)\n";
    cout << "  9. Demo mode                      (coming soon)\n";
    cout << "  0. Exit\n";
    printLine('-');
}

// ---------------------------------------------------------------------------
// Program entry point
// ---------------------------------------------------------------------------
int main() {
    printBanner();

    cout << "\n Project skeleton is ready.\n";
    cout << " The calculator will be built one step at a time.\n\n";

    printMenu();

    int choice = -1;
    while (choice != 0) {
        cout << " Enter choice: ";

        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(10000, '\n');
            cout << " Please enter a valid number.\n\n";
            continue;
        }

        if (choice == 0) {
            cout << "\n Goodbye!\n";
        } else if (choice >= 1 && choice <= 9) {
            cout << " Option " << choice
                 << " is not implemented yet. It will be added in a later step.\n\n";
        } else {
            cout << " Invalid choice. Enter 0 to exit.\n\n";
        }
    }

    return 0;
}
