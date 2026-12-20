#pragma once
#include <string>
constexpr int LINE_WIDTH = 78;
struct InputClosed {};
void printLine(char symbol = '=', int length = LINE_WIDTH);
void printCentered(const std::string& text);
std::string formatDouble(double value, int decimals);
std::string timestampText(const char* format);
std::string trim(const std::string& text);
std::string readLine(const std::string& prompt);
bool parseInt(const std::string& value, int& result);
bool parseDouble(const std::string& value, double& result);
int readInt(const std::string& prompt, int minValue, int maxValue);
double readDouble(const std::string& prompt, double minValue, double maxValue);
void waitForEnter();
std::string uniqueOutputPath(const std::string& filename);
