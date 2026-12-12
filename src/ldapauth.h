#pragma once

#include <string>

enum class LoginResult {
  OK,                // username and password are correct
  WRONG_CREDENTIALS, // the LDAP server refused username / password
  UNAVAILABLE        // LDAP server not reachable, TLS failed, ...
};

// Global LDAP settings (version, timeouts). Call once in main() BEFORE any
// thread is started: the first libldap call initializes shared library state.
bool ldapInit();

// Checks the credentials with a bind on the LDAP server of the FH.
// Opens its own connection, so it can be called from several threads at once.
// The username must be validated BEFORE (it becomes part of the DN).
LoginResult ldapLogin(const std::string& username, const std::string& password);
