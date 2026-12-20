#include "weather_data.h"
#include "solar_engine.h"
#include "input.h"
#include <cmath>
#include <fstream>
#include <iomanip>
#include <map>
#include <iterator>
#include <sstream>
#include <algorithm>
using namespace std;

const CityProfile CITIES[NUM_CITIES] = {
    {"Karachi",     24.8607, {4.51, 5.04, 6.36, 7.10, 6.99, 5.96,
                              5.06, 4.83, 4.65, 5.35, 4.70, 4.04}, 2025},
    {"Lahore",      31.5204, {3.13, 3.92, 5.39, 6.30, 5.81, 5.59,
                              4.96, 4.66, 4.99, 4.29, 3.48, 2.77}, 2025},
    {"Islamabad",   33.6844, {3.01, 3.59, 4.94, 6.05, 6.08, 6.15,
                              5.23, 5.26, 5.10, 4.28, 3.45, 2.57}, 2025},
    {"Quetta",      30.1798, {3.93, 4.25, 6.11, 7.42, 7.98, 7.97,
                              7.18, 7.19, 6.54, 5.71, 4.65, 3.51}, 2025},
    {"Peshawar",    34.0151, {2.84, 3.50, 4.85, 6.09, 6.10, 6.12,
                              5.10, 5.20, 5.02, 4.14, 3.35, 2.41}, 2025},
    {"Bagh (AJK)",  33.9811, {2.99, 3.65, 4.88, 5.97, 5.84, 6.17,
                              5.12, 5.12, 5.17, 4.47, 3.68, 2.66}, 2025},
    {"Multan",      30.1968, {3.48, 4.02, 5.53, 6.59, 6.34, 5.85,
                              5.50, 5.45, 5.12, 4.52, 3.71, 3.02}, 2025},
    {"Faisalabad",  31.4155, {3.20, 3.97, 5.34, 6.36, 6.08, 5.78,
                              5.22, 4.99, 5.02, 4.37, 3.56, 2.85}, 2025}
};

// Extra monthly climate details for the eight built-in cities (Open-Meteo 2025).
// The order matches the CITIES array above.
const CityClimate CITY_CLIMATE[NUM_CITIES] = {
    { // Karachi
        67.01040,
        {19.7, 23.1, 26.3, 29.1, 30.3, 30.3, 29.9, 28.4, 27.9, 28.9, 24.1, 21.5},
        {10.18, 10.05, 11.06, 11.82, 12.19, 10.32, 9.03, 8.98, 8.62, 10.72, 10.37, 9.76},
        {7.5, 33.5, 12.8, 6.4, 13.7, 54.8, 76.4, 73.9, 59.2, 13.0, 2.8, 24.7}
    },
    { // Lahore
        74.35071,
        {12.9, 16.4, 21.0, 30.0, 31.8, 33.4, 29.5, 29.0, 29.7, 24.9, 18.0, 14.5},
        {8.40, 8.80, 10.89, 11.59, 10.51, 9.76, 8.82, 8.18, 10.31, 9.94, 9.77, 7.97},
        {30.1, 39.1, 25.5, 18.9, 28.7, 31.3, 62.4, 57.5, 21.4, 7.0, 5.3, 49.7}
    },
    { // Islamabad
        73.04329,
        {12.8, 14.8, 17.9, 26.2, 29.3, 31.5, 27.7, 27.0, 26.7, 22.0, 16.1, 13.8},
        {8.54, 8.61, 9.85, 11.17, 11.33, 11.39, 9.60, 10.24, 11.18, 9.81, 9.95, 7.87},
        {32.6, 42.2, 34.6, 30.5, 34.0, 28.6, 49.4, 42.3, 17.6, 11.1, 2.2, 57.1}
    },
    { // Quetta
        67.00141,
        {4.9, 7.4, 11.8, 21.2, 25.7, 27.5, 28.3, 27.1, 24.1, 17.9, 9.9, 8.6},
        {9.43, 8.53, 10.79, 12.36, 12.92, 12.78, 12.34, 12.47, 11.22, 10.91, 10.27, 8.61},
        {35.0, 45.2, 28.1, 14.0, 7.2, 16.5, 25.3, 18.3, 6.7, 0.3, 8.3, 47.0}
    },
    { // Peshawar
        71.57849,
        {11.0, 14.3, 18.9, 27.7, 31.1, 33.8, 29.5, 28.8, 29.1, 23.5, 15.2, 12.4},
        {7.94, 8.32, 9.91, 11.48, 11.17, 10.94, 9.08, 9.95, 10.88, 9.80, 9.99, 7.73},
        {26.4, 40.1, 34.7, 29.7, 32.8, 24.9, 47.7, 37.5, 13.8, 10.4, 2.7, 56.2}
    },
    { // Bagh (AJK)
        73.77608,
        {8.0, 8.9, 12.2, 19.4, 22.5, 25.8, 24.9, 24.1, 22.8, 17.2, 11.4, 10.2},
        {8.33, 8.39, 9.66, 10.84, 10.73, 11.67, 9.42, 9.82, 11.15, 10.10, 9.81, 7.68},
        {42.5, 47.6, 41.4, 35.6, 43.4, 33.5, 58.1, 47.0, 24.7, 14.2, 3.9, 61.8}
    },
    { // Multan
        71.47824,
        {14.3, 18.2, 23.8, 33.0, 35.3, 37.2, 33.7, 33.1, 31.2, 27.7, 20.6, 16.5},
        {9.11, 8.99, 10.68, 11.70, 11.30, 10.23, 10.08, 10.05, 10.38, 9.98, 9.88, 8.68},
        {18.2, 34.4, 22.9, 14.0, 12.1, 25.5, 45.1, 37.7, 14.3, 4.5, 6.0, 41.0}
    },
    { // Faisalabad
        73.08969,
        {13.1, 17.2, 22.4, 31.7, 33.5, 35.0, 30.7, 31.2, 30.1, 26.1, 19.4, 15.9},
        {8.61, 9.22, 10.66, 11.72, 11.12, 10.29, 9.31, 9.03, 10.43, 10.05, 9.93, 8.44},
        {27.8, 38.2, 24.9, 18.4, 21.1, 27.9, 49.5, 45.5, 18.1, 5.7, 5.7, 47.1}
    }
};

const string ORIENTATION_NAMES[NUM_ORIENTATIONS] = {
    "South", "Southeast", "Southwest", "East",
    "West", "Northeast", "Northwest", "North"
};

const double ORIENTATION_FACTORS[NUM_ORIENTATIONS] = {
    1.00, 0.95, 0.95, 0.80, 0.80, 0.60, 0.60, 0.45
};

const string WEATHER_NAMES[NUM_WEATHER] = {
    "Clear / Sunny", "Partly Cloudy", "Cloudy", "Rainy", "Hazy / Smoggy"
};

const double WEATHER_FACTORS[NUM_WEATHER] = {
    1.00, 0.80, 0.55, 0.25, 0.60
};

const string MONTH_NAMES[NUM_MONTHS] = {
    "January", "February", "March", "April", "May", "June",
    "July", "August", "September", "October", "November", "December"
};

const int MONTH_DAYS[NUM_MONTHS] = {
    31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
};

namespace {
// Single-line CSV records, including quoted fields and escaped double quotes.
// Quoted multiline fields are deliberately unsupported for this dataset.
bool splitCsv(const string& line, vector<string>& values) {
    values.clear();
    string value;
    bool quoted = false, closed = false;
    for (size_t i = 0; i < line.size(); ++i) {
        char c = line[i];
        if (quoted) {
            if (c == '"' && i + 1 < line.size() && line[i + 1] == '"') {
                value += '"'; ++i;
            } else if (c == '"') {
                quoted = false; closed = true;
            } else value += c;
        } else if (c == ',') {
            values.push_back(trim(value)); value.clear(); closed = false;
        } else if (c == '"') {
            if (closed || !trim(value).empty()) return false;
            value.clear(); quoted = true;
        } else if (closed) {
            if (c != ' ' && c != '\t' && c != '\r') return false;
        } else value += c;
    }
    if (quoted) return false;
    values.push_back(trim(value));
    return true;
}

struct PendingCity {
    ImportedWeather data;
    bool seen[NUM_MONTHS]{};
    int months{};
};

bool inRange(const string& field, double lo, double hi, double& value) {
    return parseDouble(field, value) && value >= lo && value <= hi;
}
}

WeatherImportResult loadWeatherCsv(const string& path) {
    WeatherImportResult result;
    ifstream file(path);
    if (!file) { result.error = path + " was not found or cannot be read."; return result; }
    const vector<string> required = {"city", "latitude", "month", "peak_sun_hours"};
    const vector<string> optional = {"longitude", "radiation_mj_m2_day", "avg_temp_c",
        "avg_sunshine_hours", "avg_cloud_cover", "period", "source"};
    map<string, size_t> header;
    vector<string> fields;
    vector<PendingCity> pending;
    string line;
    size_t lineNumber = 0;
    auto fail = [&](const string& reason) {
        result.cities.clear();
        result.error = "Line " + to_string(lineNumber) + ": " + reason;
        return result;
    };
    while (getline(file, line)) {
        ++lineNumber;
        if (lineNumber == 1 && line.compare(0, 3, "\xef\xbb\xbf") == 0) line.erase(0, 3);
        if (line.size() > 8192) return fail("CSV line too long.");
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;
        if (!splitCsv(line, fields)) return fail("Malformed CSV quoting.");
        if (header.empty()) {
            for (size_t i = 0; i < fields.size(); ++i) {
                const string& name = fields[i];
                if (find(required.begin(), required.end(), name) == required.end()
                    && find(optional.begin(), optional.end(), name) == optional.end())
                    return fail("CSV header is missing required columns or has unknown column: " + name);
                if (!header.emplace(name, i).second) return fail("Duplicate column: " + name);
            }
            for (const string& name : required)
                if (!header.count(name)) return fail("CSV header is missing required columns: " + name);
            for (const string& name : optional)
                if (!header.count(name)) result.missingOptional +=
                    (result.missingOptional.empty() ? "" : ", ") + name;
            continue;
        }
        if (fields.size() != header.size()) return fail("Unexpected number of columns.");
        auto get = [&](const string& key) -> const string& { return fields.at(header.at(key)); };
        const string name = get("city");
        if (name.empty() || name.size() > 100 || any_of(name.begin(), name.end(),
            [](unsigned char c){ return c < 32 || c == 127; })) return fail("Invalid city name.");
        double lat{}, sun{}, value{};
        int month{}, year{};
        if (!inRange(get("latitude"), -90, 90, lat) ||
            !parseInt(get("month"), month) || month < 1 || month > 12 ||
            !inRange(get("peak_sun_hours"), 0, 24, sun))
            return fail("Invalid latitude, month or peak_sun_hours (No complete city can be imported).");
        std::optional<double> lon;
        if (header.count("longitude")) {
            if (!inRange(get("longitude"), -180, 180, value)) return fail("Invalid longitude.");
            lon = value;
        }
        if (header.count("radiation_mj_m2_day") &&
            (!inRange(get("radiation_mj_m2_day"), 0, 86.4, value) || fabs(value - sun*3.6) > 0.025))
            return fail("Radiation does not match peak sun hours (MJ/m2/day divided by 3.6).");
        if (header.count("avg_temp_c") && !inRange(get("avg_temp_c"), -100, 100, value))
            return fail("Invalid temperature in degrees C.");
        if (header.count("avg_sunshine_hours") && !inRange(get("avg_sunshine_hours"), 0, 24, value))
            return fail("Invalid sunshine duration.");
        if (header.count("avg_cloud_cover") && !inRange(get("avg_cloud_cover"), 0, 100, value))
            return fail("Invalid cloud cover percentage.");
        if (header.count("period") &&
            (!parseInt(get("period"), year) || year < 1900 || year > 2100))
            return fail("Period must be a calendar year from 1900 to 2100.");
        string source = header.count("source") ? get("source") : "not provided";
        if (source.empty() || source.size() > 400 || any_of(source.begin(), source.end(),
            [](unsigned char c){ return c < 32 || c == 127; })) return fail("Invalid or empty source.");
        auto it = find_if(pending.begin(), pending.end(), [&](const PendingCity& p) {
            return p.data.profile.name == name;
        });
        if (it == pending.end()) {
            if (pending.size() >= 20) return fail("Maximum 20 imported city profiles.");
            PendingCity fresh;
            fresh.data.profile.name = name;
            fresh.data.profile.latitude = lat;
            fresh.data.profile.year = year;
            fresh.data.profile.source = "Imported CSV: " + source;
            fresh.data.longitude = lon;
            pending.push_back(fresh);
            it = prev(pending.end());
        }
        auto& record = *it;
        auto& profile = record.data.profile;
        if (record.seen[month-1]) return fail("Duplicate city-month record: " + name);
        if (fabs(profile.latitude - lat) > 1e-8 ||
            record.data.longitude.has_value() != lon.has_value() ||
            (lon && fabs(*record.data.longitude - *lon) > 1e-8))
            return fail("Inconsistent coordinates for " + name);
        if (profile.year != year || profile.source != "Imported CSV: " + source)
            return fail("Inconsistent period or source for " + name);
        profile.monthlySun[month-1] = sun;
        record.seen[month-1] = true;
        ++record.months;
    }
    if (file.bad()) return fail("CSV read error.");
    if (pending.empty()) return fail("No complete city was found.");
    for (const auto& record : pending) {
        if (record.months != NUM_MONTHS) return fail("No complete city: all 12 months required for " + record.data.profile.name);
        result.cities.push_back(record.data);
    }
    return result;
}

bool writeBuiltInWeatherCsv(const string& path, string& error) {
    ofstream file(path);
    if (!file) { error = "Could not create " + path; return false; }
    file << "city,latitude,longitude,month,peak_sun_hours,radiation_mj_m2_day,"
            "avg_temp_c,avg_sunshine_hours,avg_cloud_cover,period,source\n";
    for (int city = 0; city < NUM_CITIES; ++city) {
        for (int month = 0; month < NUM_MONTHS; ++month) {
            file << fixed << CITIES[city].name << ","
                 << setprecision(4) << CITIES[city].latitude << ","
                 << setprecision(5) << CITY_CLIMATE[city].longitude << ","
                 << month+1 << ","
                 << setprecision(2) << CITIES[city].monthlySun[month] << ","
                 << setprecision(2) << CITIES[city].monthlySun[month]*3.6 << ","
                 << setprecision(1) << CITY_CLIMATE[city].monthlyTemp[month] << ","
                 << setprecision(2) << CITY_CLIMATE[city].monthlySunshine[month] << ","
                 << setprecision(1) << CITY_CLIMATE[city].monthlyCloud[month]
                 << ",2025,Open-Meteo Historical Weather API\n";
        }
    }
    file.close();
    if (!file) { error = "CSV write failed: " + path; return false; }
    return true;
}

string dataDescription(const CityProfile& city) {
    return city.source + " | " + (city.year ? to_string(city.year) :
        "period not supplied (365-day representative year)");
}
