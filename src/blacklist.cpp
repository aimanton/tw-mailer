#include "blacklist.h"

#include <cstdio>
#include <ctime>
#include <fstream>
#include <map>
#include <mutex>

///////////////////////////////////////////////////////////////////////////////

// protects the blacklist file and failedAttempts
static std::mutex blacklistMutex;
static std::string blacklistPath;
// failed logins per IP since the last success / blacklisting. Per IP and not
// per connection: otherwise reconnecting would give 3 new attempts.
static std::map<std::string, int> failedAttempts;

///////////////////////////////////////////////////////////////////////////////

// Reads all entries that are still active (ip -> timestamp), expired ones are
// skipped. A missing file is no error: nobody is blacklisted yet.
// Must be called while blacklistMutex is locked.
static std::map<std::string, long long> readBlacklist() {
  std::map<std::string, long long> entries;
  std::ifstream file(blacklistPath);
  const long long now = time(nullptr);
  std::string ip;
  long long timestamp;
  while (file >> ip >> timestamp) {
    // a timestamp in the future (clock was changed) would block for too long
    if (timestamp <= now && now - timestamp < BLACKLIST_SECONDS) {
      entries[ip] = timestamp;
    }
  }
  return entries;
}

// Adds the IP with the current time and removes expired entries from the file.
// Must be called while blacklistMutex is locked.
static bool addToBlacklist(const std::string& ip) {
  std::map<std::string, long long> entries = readBlacklist();
  entries[ip] = time(nullptr);

  std::ofstream file(blacklistPath, std::ios::trunc);
  for (const auto& entry : entries) {
    file << entry.first << " " << entry.second << "\n";
  }
  file.close();
  if (!file) {
    fprintf(stderr, "Cannot write blacklist '%s'\n", blacklistPath.c_str());
    return false;
  }
  return true;
}

///////////////////////////////////////////////////////////////////////////////

void blacklistInit(const std::string& path) { blacklistPath = path; }

int blacklistSecondsLeft(const std::string& ip) {
  std::lock_guard<std::mutex> lock(blacklistMutex);
  const std::map<std::string, long long> entries = readBlacklist();
  auto it = entries.find(ip);
  if (it == entries.end()) {
    return 0;
  }
  const long long left = it->second + BLACKLIST_SECONDS - time(nullptr);
  return left > 0 ? static_cast<int>(left) : 0;
}

int loginFailed(const std::string& ip) {
  std::lock_guard<std::mutex> lock(blacklistMutex);
  const int attempts = ++failedAttempts[ip];
  if (attempts < MAX_LOGIN_ATTEMPTS) {
    return MAX_LOGIN_ATTEMPTS - attempts;
  }
  // after the blacklisting the IP gets new attempts. If the file could not be
  // written the counter stays, so the next failed login tries it again.
  if (addToBlacklist(ip)) {
    failedAttempts.erase(ip);
  }
  return 0;
}

void loginSucceeded(const std::string& ip) {
  std::lock_guard<std::mutex> lock(blacklistMutex);
  failedAttempts.erase(ip);
}
