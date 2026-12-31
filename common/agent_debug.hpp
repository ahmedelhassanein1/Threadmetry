#pragma once
// #region agent log helpers (temporary debug instrumentation)
#include <chrono>
#include <fstream>
#include <string>

namespace threadmetry::agent_debug {
inline void log(const char* hypothesis_id, const char* location, const char* message,
                const std::string& data_json) {
  const auto ts = std::chrono::duration_cast<std::chrono::milliseconds>(
                      std::chrono::system_clock::now().time_since_epoch())
                      .count();
  std::ofstream out("/home/ahmedel/projects/threadmetry/.cursor/debug-aa4848.log",
                    std::ios::app);
  if (!out) return;
  out << "{\"sessionId\":\"aa4848\",\"runId\":\"post-fix\",\"hypothesisId\":\"" << hypothesis_id
      << "\",\"location\":\"" << location << "\",\"message\":\"" << message << "\",\"data\":{"
      << data_json << "},\"timestamp\":" << ts << "}\n";
}
}  // namespace threadmetry::agent_debug
// #endregion agent log helpers
