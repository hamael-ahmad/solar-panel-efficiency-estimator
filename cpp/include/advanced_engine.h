#pragma once
#include "solar_engine.h"
#include <array>
#include <string>
#include <vector>

constexpr double SOLAR_ALBEDO = 0.20;
constexpr double SOLAR_CO2_FACTOR = 0.278;
constexpr double DEFAULT_ILLUSTRATIVE_TARIFF = 50.0;
struct SunVector { double east{}, north{}, up{}; };
struct HourlyInterval {
    int month{};
    double ghi{}, dhi{}, bhi{}, dni{}, zenithMean{};
    std::vector<SunVector> sunlit;
};
struct HourlyTrace {
    CityProfile pairedStandard;
    double longitude{}, gridLatitude{}, gridLongitude{};
    std::string retrievedAt, responseSHA256;
    std::vector<HourlyInterval> intervals;
    int reconciled{}, lowLightCorrections{};
    double maxEffectiveDNI{}, maxReportedDNI{};
};
struct AdvancedResult {
    Result energy;
    std::array<double, 12> monthlyPOA{};
    double annualPOA{};
};
struct ValueEstimate { double monthlyPKR{}, annualPKR{}, annualCO2Kg{}; };
HourlyTrace loadHourlyTrace(const std::string& filename);
AdvancedResult calculateAdvanced(const PanelConfig& config, const HourlyTrace& trace);
AdvancedResult optimizeAdvanced(const PanelConfig& config, const HourlyTrace& trace);
ValueEstimate estimateValue(double annualKWh, double tariff);
double constantPositionPOA(double ghi, double dhi, double zenith, double azimuth, double tilt, int orientation);
std::string hourlySlug(const std::string& city);
