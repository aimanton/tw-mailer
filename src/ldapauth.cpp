#include "ldapauth.h"

#include <cstdio>
#include <ldap.h>
#include <sys/time.h>

///////////////////////////////////////////////////////////////////////////////

constexpr const char* LDAP_SERVER_URI = "ldap://ldap.technikum-wien.at:389";
constexpr const char* LDAP_USER_BASE = "ou=people,dc=technikum-wien,dc=at";
constexpr int LDAP_TIMEOUT_SECONDS = 10;

///////////////////////////////////////////////////////////////////////////////

bool ldapInit() {
  // handle = nullptr: the options are the defaults for all later connections
  // https://linux.die.net/man/3/ldap_set_option
  const int version = LDAP_VERSION3;
  const timeval timeout{LDAP_TIMEOUT_SECONDS, 0};
  return ldap_set_option(nullptr, LDAP_OPT_PROTOCOL_VERSION, &version) ==
             LDAP_OPT_SUCCESS &&
         // connecting / waiting for an answer: without these, a client thread
         // could hang for minutes if the LDAP server is not reachable
         ldap_set_option(nullptr, LDAP_OPT_NETWORK_TIMEOUT, &timeout) ==
             LDAP_OPT_SUCCESS &&
         ldap_set_option(nullptr, LDAP_OPT_TIMEOUT, &timeout) ==
             LDAP_OPT_SUCCESS;
}

LoginResult ldapLogin(const std::string& username,
                      const std::string& password) {
  // IMPORTANT: a bind with an empty password is an "unauthenticated bind"
  // (RFC 4513, 5.1.2). Servers may answer it with success, so anybody could log
  // in as anybody.
  if (username.empty() || password.empty()) {
    return LoginResult::WRONG_CREDENTIALS;
  }

  // https://linux.die.net/man/3/ldap_initialize
  // only creates the handle, the connection is opened by the first operation
  LDAP* handle = nullptr;
  int rc = ldap_initialize(&handle, LDAP_SERVER_URI);
  if (rc != LDAP_SUCCESS) {
    fprintf(stderr, "ldap_initialize: %s\n", ldap_err2string(rc));
    return LoginResult::UNAVAILABLE;
  }

  // encrypt the connection BEFORE the password is sent (like ldapsearch -ZZ)
  // https://linux.die.net/man/3/ldap_start_tls_s
  rc = ldap_start_tls_s(handle, nullptr, nullptr);
  if (rc != LDAP_SUCCESS) {
    fprintf(stderr, "ldap_start_tls_s: %s\n", ldap_err2string(rc));
    ldap_unbind_ext_s(handle, nullptr, nullptr);
    return LoginResult::UNAVAILABLE;
  }

  // the bind is the actual login: the LDAP server compares the password
  // https://linux.die.net/man/3/ldap_sasl_bind_s
  std::string dn = "uid=" + username + "," + LDAP_USER_BASE;
  BerValue credentials;
  credentials.bv_val = const_cast<char*>(password.data());
  credentials.bv_len = password.size();
  rc = ldap_sasl_bind_s(handle, dn.c_str(), LDAP_SASL_SIMPLE, &credentials,
                        nullptr, nullptr, nullptr);
  ldap_unbind_ext_s(handle, nullptr, nullptr); // also frees the handle

  if (rc == LDAP_SUCCESS) {
    return LoginResult::OK;
  }
  if (rc == LDAP_INVALID_CREDENTIALS) {
    return LoginResult::WRONG_CREDENTIALS;
  }
  fprintf(stderr, "ldap_sasl_bind_s: %s\n", ldap_err2string(rc));
  return LoginResult::UNAVAILABLE;
}
