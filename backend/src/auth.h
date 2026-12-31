// Password hashing and login tokens, built on OpenSSL.
#pragma once

#include <string>

// Returns a salted hash that is safe to store. The password itself is never saved.
// Format: pbkdf2_sha256$<iterations>$<salt hex>$<hash hex>
std::string hash_password(const std::string& password);

// Checks a password against a value made by hash_password.
bool verify_password(const std::string& password, const std::string& stored_hash);

// Creates the random token a user sends with each request after logging in.
std::string create_token();

// The database stores this instead of the token, so a leaked database
// does not let anyone log in as an existing user.
std::string hash_token(const std::string& token);
