// Password hashing and login tokens, built on OpenSSL.
#pragma once

#include <string>

std::string hash_password(const std::string& password);

bool verify_password(const std::string& password, const std::string& stored_hash);

std::string create_token();

std::string hash_token(const std::string& token);
