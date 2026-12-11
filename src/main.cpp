#include "clargs/clargs.h"
#include "log_parser.h"
#include <charconv>
#include <filesystem>
#include <fstream>
#include <iostream>

namespace fs = std::filesystem;

// Prints the given message wrapped as a log_analyzer error
void LogAnalyzerError(const std::string &message) {
  std::cout << "[log_analyzer] Error: " << message << std::endl;
}

// Function for parsing threshhold option
bool ToInt(const std::string &s, int &out) {
  auto [ptr, ec] = std::from_chars(s.data(), s.data() + s.size(), out);
  return ec == std::errc() && ptr == s.data() + s.size();
}

int main(int argc, char *argv[]) {
  Clargs clargs;
  std::string filePath{""};
  int threshhold{0};

  // Register clargs options
  clargs.RegisterOption("file", "-f", "--file", true, Arity::One)
      .RegisterOption("threshhold", "-t", "--threshhold", true, Arity::One);

  // Handle parsing errors from clargs
  if (!clargs.Parse(argc, argv)) {
    for (auto &error : clargs.GetErrors()) {
      switch (error.type) {
      case ParseErrorType::DuplicateArgument:
        LogAnalyzerError("Duplicate argument passed " + error.flag);
        break;
      case ParseErrorType::UnknownArgument:
        LogAnalyzerError("Unexpected argument passed " + error.flag);
        break;
      case ParseErrorType::MissingRequired:
        LogAnalyzerError("Expected option " + error.flag);
        break;
      case ParseErrorType::MissingValue:
        LogAnalyzerError("Expected value for option " + error.flag);
        break;
      }
    }

    return 1;
  }

  // Attempt to parse threshhold from clargs value
  if (std::string value = clargs.CollectFirstValue("threshhold");
      !ToInt(value, threshhold)) {
    LogAnalyzerError("Failed to threshold numeric value from " + value);
    return 1;
  }

  // Get file path from clargs
  filePath = clargs.CollectFirstValue("file");

  // Check if file exists
  if (!fs::exists(filePath)) {
    LogAnalyzerError("Passed file path does not exist - " + filePath);
    return 1;
  }

  // Check if file is directory
  if (fs::is_directory(filePath)) {
    LogAnalyzerError("Passed file path is directory - " + filePath);
    return 1;
  }

  // Attempt to open file
  std::ifstream inFile(filePath);
  if (!inFile.is_open()) {
    LogAnalyzerError("Failed to open file - " + filePath);
    return 1;
  }

  // Print out the header
  std::cout << "=== Log Analyzer v0.1.0 ===" << std::endl << std::endl;
  std::cout << "Reading: " << filePath << std::endl << std::endl;

  // Create the LogParser object and print the various summaries
  // NOTE: could add an option for user to decide what feature prints
  LogParser logParser(inFile, threshhold);
  logParser.PrintParseSummary();
  logParser.PrintBruteForceSummary();
  logParser.PrintStatsByIP();

  inFile.close();
  return 0;
}
