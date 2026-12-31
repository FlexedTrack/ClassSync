// All SQL lives behind this class. Data is kept in a single SQLite file.
#pragma once

#include "schedule.h"

#include <cstdint>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

struct sqlite3;

struct User {
    std::int64_t id = 0;
    std::string name;
    std::string email;
    std::string password_hash;
};

enum class SaveStatus { Saved, NotFound, Conflict };

struct SaveResult {
    SaveStatus status = SaveStatus::Saved;
    ClassInfo saved;                  // filled in when status is Saved
    std::vector<Conflict> conflicts;  // filled in when status is Conflict
};

class Database {
public:
    // Opens the file, creating it and its tables if needed. ":memory:" makes a temporary one.
    explicit Database(const std::string& path);
    ~Database();
    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    // Returns nullopt when the email address is already registered.
    std::optional<User> create_user(const std::string& name, const std::string& email,
                                    const std::string& password_hash);
    std::optional<User> find_user_by_email(const std::string& email);

    // Sessions: who is logged in. Times are seconds since 1970.
    void create_session(const std::string& token_hash, std::int64_t user_id, std::int64_t expires_at);
    std::optional<User> find_user_by_session(const std::string& token_hash, std::int64_t now);
    void delete_session(const std::string& token_hash);
    void delete_expired_sessions(std::int64_t now);

    // Every class call takes the user's id, so one user can never reach another's classes.
    std::vector<ClassInfo> list_classes(std::int64_t user_id);
    std::optional<ClassInfo> find_class(std::int64_t user_id, std::int64_t class_id);
    bool delete_class(std::int64_t user_id, std::int64_t class_id);

    // Saves a class unless it overlaps another one. An id of 0 adds a new class;
    // any other id replaces that class.
    SaveResult save_class(std::int64_t user_id, ClassInfo info);

private:
    void execute(const char* sql);
    std::vector<Meeting> load_meetings(std::int64_t class_id);
    std::vector<ClassInfo> load_classes(std::int64_t user_id);

    sqlite3* db_ = nullptr;
    // Crow handles requests on several threads, which share this one connection.
    std::mutex mutex_;
};
