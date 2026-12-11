#include "log_parser.h"
#include <iomanip>

LogParser::LogParser(std::istream &input) {}

void LogParser::PrintParseSummary() {}

void LogParser::ParseLog(std::istream& input ) {

}

bool LogParser::ParseTimestamp(const std::string &text, std::time_t &out) {
    std::tm tm{};
    std::istringstream ss(text);
    ss >> std::get_time(&tm, "%Y-%m-%d %H:%M:%S");
    if (ss.fail()) return false;
    tm.tm_isdst = -1; 
    out = std::mktime(&tm);
    return out != -1;
}
