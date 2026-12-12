#pragma once

#include <string>

// Limits the login attempts per client IP: after MAX_LOGIN_ATTEMPTS failed
// logins the IP is blacklisted for BLACKLIST_SECONDS.
// All functions may be called from several threads at once.
constexpr int MAX_LOGIN_ATTEMPTS = 3;
constexpr int BLACKLIST_SECONDS = 60;

// Sets the path of the blacklist file. Call once in main() BEFORE any thread is
// started. The folder must exist, the file is created when it is needed.
// File content, one line per IP: <ip> <unix timestamp of the blacklisting>\n
void blacklistInit(const std::string& path);

// Seconds until the IP may log in again, 0 = the IP is not blacklisted.
int blacklistSecondsLeft(const std::string& ip);

// Counts a failed login. Returns how many attempts are left, 0 = the IP has
// just been blacklisted.
int loginFailed(const std::string& ip);

// Resets the failed attempts of the IP.
void loginSucceeded(const std::string& ip);
