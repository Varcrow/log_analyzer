#include "log_parser.h"
#include <iomanip>
#include <iostream>
#include <unordered_set>

LogParser::LogParser(std::istream &input) : m_entries({}), m_malformedLines(0) {
  ParseLog(input);
}

void LogParser::PrintParseSummary() {
  int successCount{0};
  int failCount{0};
  std::unordered_set<std::string> uniqueIps{};

  // Count the successes in the entries
  for (const auto &entry : m_entries) {
    if (entry.success)
      successCount++;
    // Insert into uniqueIps; Duplicate keys will be ignored :O
    uniqueIps.insert(entry.ip);
  }
  // Get the fail count now by subtracting successCount from total entries
  failCount = m_entries.size() - successCount;

  std::cout << "Parsed " << m_entries.size() << "entries (" << m_malformedLines
            << " malformed lines skipped)" << std::endl
            << " Successful logins: " << successCount << std::endl
            << " Failures:          " << failCount << std::endl
            << " Unique IPs:        " << uniqueIps.size() << std::endl;
}

void LogParser::ParseLog(std::istream &input) {
  std::string line;
  while (std::getline(input, line)) {
    if (!line.empty() && line.back() == '\r')
      line.pop_back();
    if (line.empty())
      continue;

    std::smatch match;
    LogEntry entry;
    if (!std::regex_match(line, match, LINE_PATTERN) ||
        !ParseTimestamp(match[1].str(), entry.time)) {
      m_malformedLines++;
      continue;
    }

    entry.timestamp = match[1].str();
    entry.success = (match[2].str() == "SUCCESS");
    entry.user = match[3].str();
    entry.ip = match[4].str();

    m_entries.push_back(entry);
  }
}

bool LogParser::ParseTimestamp(const std::string &text, std::time_t &out) {
  std::tm tm;
  std::istringstream ss(text);
  ss >> std::get_time(&tm, "%Y-%m-%d %H:%M:%S");
  if (ss.fail())
    return false;
  tm.tm_isdst = -1;
  out = std::mktime(&tm);
  return out != -1;
}
