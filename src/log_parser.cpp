#include "log_parser.h"
#include <iomanip>
#include <iostream>
#include <set>
#include <unordered_map>
#include <unordered_set>
#include <vector>

LogParser::LogParser(std::istream &input, int threshhold)
    : m_entries({}), m_malformedLines(0), m_threshhold(threshhold) {
  ParseLog(input);
  DetectBruteForce();
  GetStatsByIP();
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

  std::cout << "Parsed " << m_entries.size() << " entries (" << m_malformedLines
            << " malformed lines skipped)" << std::endl
            << " Successful logins: " << successCount << std::endl
            << " Failures:          " << failCount << std::endl
            << " Unique IPs:        " << uniqueIps.size() << std::endl
            << std::endl;
}

void LogParser::PrintBruteForceSummary() {
  std::cout << "=== Brute-Force Detection (threshold: " << m_threshhold
            << " failures) ===" << std::endl
            << std::endl;

  if (m_alerts.empty()) {
    std::cout << "No brute-force activity detected.\n\n";
    return;
  }

  for (const auto &alert : m_alerts) {
    std::cout << "\033[31m[ALERT]\033[0m " << std::left << std::setw(15)
              << alert.ip << std::right << std::setw(4) << alert.failures
              << " failures - "
              << "targets: " << alert.targets << std::endl
              << std::endl;
  }
  std::cout << m_alerts.size() << " suspicious IPs detected." << std::endl
            << std::endl;
}

void LogParser::PrintStatsByIP() {
  std::cout << "=== Top Offenders ===" << std::endl << std::endl;

  if (m_stats.empty()) {
    std::cout << "No log data to report.\n\n";
    return;
  }

  std::cout << std::left << std::setw(6) << "Rank" << std::setw(18)
            << "IP Address" << std::right << std::setw(8) << "Failed"
            << std::setw(9) << "Success" << "  " << std::left << std::setw(21)
            << "First Seen" << "Last Seen" << std::endl;

  size_t rank{0};
  for (const auto &stat : m_stats) {
    std::cout << std::left << std::setw(6) << rank << std::setw(18) << stat.ip
              << std::right << std::setw(8) << stat.failures << std::setw(9)
              << stat.successes << "  " << std::left << std::setw(21)
              << stat.firstSeen << stat.lastSeen << std::endl;
    ++rank;
  }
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

void LogParser::DetectBruteForce() {
  std::unordered_map<std::string, std::vector<const LogEntry *>>
      groupedFailures;

  // Group the failed entries by IP
  for (const auto &entry : m_entries) {
    if (!entry.success)
      groupedFailures[entry.ip].push_back(&entry);
  }

  for (auto &[ip, fails] : groupedFailures) {
    // If fails count are less then threshhold then we don't need and alert for
    // this IP
    if (fails.size() < m_threshhold)
      continue;

    // Sort the failures by time
    std::sort(
        fails.begin(), fails.end(),
        [](const LogEntry *a, const LogEntry *b) { return a->time < b->time; });

    Alert alert;
    std::set<std::string> users;
    std::string targets;

    // Extract ip targets
    for (auto &fail : fails) {
      users.insert(fail->user);
    }

    // Build single string from targets
    for (const auto &user : users) {
      if (!targets.empty())
        targets += ", ";
      targets += user;
    }

    // Build the alert
    alert.ip = ip;
    alert.targets = targets;
    alert.failures = (int)fails.size();

    m_alerts.push_back(alert);
  }

  // Final sort to make sure highest amount of failures come first
  // Ip is used as tie breaker
  std::sort(m_alerts.begin(), m_alerts.end(),
            [](const Alert &a, const Alert &b) {
              if (a.failures != b.failures)
                return a.failures > b.failures;
              return a.ip < b.ip;
            });
}

void LogParser::GetStatsByIP() {
  std::unordered_map<std::string, std::vector<const LogEntry *>> groupedEntries;

  // Group entries by IP
  for (const auto &entry : m_entries) {
    groupedEntries[entry.ip].push_back(&entry);
  }

  for (auto &[ip, entries] : groupedEntries) {
    // Sort by time
    std::sort(
        entries.begin(), entries.end(),
        [](const LogEntry *a, const LogEntry *b) { return a->time < b->time; });

    // Get success and fail counts
    int successCount{0};
    for (auto &entry : entries) {
      if (entry->success) {
        successCount++;
      }
    }
    int failCount = (int)entries.size() - successCount;

    // Build StatLine
    StatLine statline = {
        .ip = ip,
        .firstSeen = entries.front()->timestamp,
        .lastSeen = entries.back()->timestamp,
        .failures = failCount,
        .successes = successCount,
    };

    m_stats.push_back(statline);
  }

  // Sort by fail count, IP as tie breaker again
  std::sort(m_stats.begin(), m_stats.end(),
            [](const StatLine &a, const StatLine &b) {
              if (a.failures != b.failures)
                return a.failures > b.failures;
              return a.ip < b.ip;
            });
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
