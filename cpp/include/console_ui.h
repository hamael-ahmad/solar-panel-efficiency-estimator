#pragma once
#include "solar_engine.h"
void printBanner();
void printMenu();
void runQuickEstimate(Analysis& analysis);
void runComparison(Analysis& analysis);
void runMonthlySimulation(const Analysis& analysis);
void runTiltOptimizer(const Analysis& analysis);
void runWeatherOrientation(const Analysis& analysis);
void runWeatherData();
void runHelp();
void runDemo(Analysis& analysis);
void runPerformanceSettings(Analysis& analysis);
bool requireAnalysis(const Analysis& analysis);
std::string shortenedName(const std::string& name, int width);

void runPairedEstimate();
void runTariffSettings();
