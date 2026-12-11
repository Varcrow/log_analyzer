#pragma once
#include <ctime>
#include <istream>
#include <regex>
#include <string>
#include <vector>

// Log structure this matches against: 2026-12-10 08:15:02 FAILED login
// user=admin ip=203.0.113.45
const std::regex LINE_PATTERN(
    R"(^(\d{4}-\d{2}-\d{2} \d{2}:\d{2}:\d{2}) (FAILED|SUCCESS) login user=(\S+) ip=(\S+)$)");

struct LogEntry {
  std::string timestamp;
  std::time_t time;
  bool success;
  std::string user;
  std::string ip;
};

struct Alert {
  std::string ip;
  std::string targets;
  int failures;
};

struct StatLine {
  std::string ip;
  std::string firstSeen;
  std::string lastSeen;
  int failures;
  int successes;
};

class LogParser {
public:
  LogParser() = delete;
  LogParser(std::istream & /* input */, int /* threshhold */);

  void PrintParseSummary();
  void PrintBruteForceSummary();
  void PrintStatsByIP();

private:
  void ParseLog(std::istream & /* input */);
  void DetectBruteForce();
  void GetStatsByIP();
  bool ParseTimestamp(const std::string & /* text */, std::time_t & /* out */);

  std::vector<LogEntry> m_entries;
  std::vector<Alert> m_alerts;
  std::vector<StatLine> m_stats;
  int m_malformedLines;
  int m_threshhold;
};
