#include "database.h"

#include <sqlite3.h>

#include <algorithm>
#include <stdexcept>

namespace {

const char* const kSchema = R"sql(
    CREATE TABLE IF NOT EXISTS users (
        id            INTEGER PRIMARY KEY AUTOINCREMENT,
        name          TEXT NOT NULL,
        email         TEXT NOT NULL UNIQUE,
        password_hash TEXT NOT NULL,
        created_at    TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP
    );

    CREATE TABLE IF NOT EXISTS sessions (
        token_hash TEXT PRIMARY KEY,
        user_id    INTEGER NOT NULL REFERENCES users(id) ON DELETE CASCADE,
        expires_at INTEGER NOT NULL
    );

    CREATE TABLE IF NOT EXISTS classes (
        id          INTEGER PRIMARY KEY AUTOINCREMENT,
        user_id     INTEGER NOT NULL REFERENCES users(id) ON DELETE CASCADE,
        course_code TEXT NOT NULL,
        course_name TEXT NOT NULL,
        instructor  TEXT NOT NULL,
        location    TEXT NOT NULL,
        color       TEXT NOT NULL,
        notes       TEXT NOT NULL
    );
    CREATE INDEX IF NOT EXISTS classes_by_user ON classes(user_id);

    -- One row per weekly time slot. Times are minutes since midnight.
    CREATE TABLE IF NOT EXISTS meetings (
        id           INTEGER PRIMARY KEY AUTOINCREMENT,
        class_id     INTEGER NOT NULL REFERENCES classes(id) ON DELETE CASCADE,
        day          INTEGER NOT NULL CHECK (day BETWEEN 0 AND 6),
        start_minute INTEGER NOT NULL,
        end_minute   INTEGER NOT NULL CHECK (end_minute > start_minute)
    );
    CREATE INDEX IF NOT EXISTS meetings_by_class ON meetings(class_id);
)sql";

const std::string kClassColumns =
    "id, course_code, course_name, instructor, location, color, notes";

// A prepared SQL statement. Values are always passed through bind() and never pasted
// into the SQL text, which is what prevents SQL injection.
class Statement {
public:
    Statement(sqlite3* db, const std::string& sql) : db_(db) {
        check(sqlite3_prepare_v2(db, sql.c_str(), -1, &statement_, nullptr));
    }
    ~Statement() { sqlite3_finalize(statement_); }
    Statement(const Statement&) = delete;
    Statement& operator=(const Statement&) = delete;

    // Each call fills in the next ? in the SQL.
    Statement& bind(std::int64_t value) {
        check(sqlite3_bind_int64(statement_, ++bound_, value));
        return *this;
    }
    Statement& bind(const std::string& value) {
        check(sqlite3_bind_text(statement_, ++bound_, value.data(), static_cast<int>(value.size()),
                                SQLITE_TRANSIENT));
        return *this;
    }

    // Runs the statement, or moves to its next row. Returns false when there are no more rows.
    bool step() {
        const int result = sqlite3_step(statement_);
        if (result == SQLITE_ROW) return true;
        if (result == SQLITE_DONE) return false;
        throw std::runtime_error(std::string("Database error: ") + sqlite3_errmsg(db_));
    }

    std::int64_t integer(int column) { return sqlite3_column_int64(statement_, column); }
    std::string text(int column) {
        const auto* value = reinterpret_cast<const char*>(sqlite3_column_text(statement_, column));
        const int size = sqlite3_column_bytes(statement_, column);
        return value ? std::string(value, static_cast<std::size_t>(size)) : std::string();
    }

private:
    void check(int result) {
        if (result != SQLITE_OK) {
            throw std::runtime_error(std::string("Database error: ") + sqlite3_errmsg(db_));
        }
    }

    sqlite3* db_;
    sqlite3_stmt* statement_ = nullptr;
    int bound_ = 0;
};

// Undoes everything since it was created unless commit() is called.
class Transaction {
public:
    explicit Transaction(sqlite3* db) : db_(db) { Statement(db_, "BEGIN IMMEDIATE").step(); }
    ~Transaction() {
        if (!done_) sqlite3_exec(db_, "ROLLBACK", nullptr, nullptr, nullptr);
    }
    Transaction(const Transaction&) = delete;
    Transaction& operator=(const Transaction&) = delete;

    void commit() {
        Statement(db_, "COMMIT").step();
        done_ = true;
    }

private:
    sqlite3* db_;
    bool done_ = false;
};

User read_user(Statement& row) {
    return {row.integer(0), row.text(1), row.text(2), row.text(3)};
}

// Expects the columns listed in kClassColumns.
ClassInfo read_class(Statement& row) {
    ClassInfo info;
    info.id = row.integer(0);
    info.course_code = row.text(1);
    info.course_name = row.text(2);
    info.instructor = row.text(3);
    info.location = row.text(4);
    info.color = row.text(5);
    info.notes = row.text(6);
    return info;
}

}  // namespace

Database::Database(const std::string& path) {
    if (sqlite3_open(path.c_str(), &db_) != SQLITE_OK) {
        const std::string reason = sqlite3_errmsg(db_);
        sqlite3_close(db_);
        throw std::runtime_error("Could not open the database " + path + ": " + reason);
    }
    try {
        sqlite3_busy_timeout(db_, 5000);
        execute("PRAGMA foreign_keys = ON");  // SQLite ignores REFERENCES without this
        execute("PRAGMA journal_mode = WAL");
        execute(kSchema);
    } catch (...) {
        sqlite3_close(db_);
        throw;
    }
}

Database::~Database() {
    sqlite3_close(db_);
}

void Database::execute(const char* sql) {
    char* message = nullptr;
    if (sqlite3_exec(db_, sql, nullptr, nullptr, &message) != SQLITE_OK) {
        const std::string reason = message ? message : "unknown error";
        sqlite3_free(message);
        throw std::runtime_error("Database error: " + reason);
    }
}

// --- Users -------------------------------------------------------------------

std::optional<User> Database::create_user(const std::string& name, const std::string& email,
                                          const std::string& password_hash) {
    const std::lock_guard lock(mutex_);
    Statement insert(db_,
                     "INSERT INTO users (name, email, password_hash) VALUES (?, ?, ?) "
                     "ON CONFLICT (email) DO NOTHING "
                     "RETURNING id, name, email, password_hash");
    insert.bind(name).bind(email).bind(password_hash);
    if (!insert.step()) return std::nullopt;
    User user = read_user(insert);
    insert.step();  // finish the statement so the insert is committed
    return user;
}

std::optional<User> Database::find_user_by_email(const std::string& email) {
    const std::lock_guard lock(mutex_);
    Statement query(db_, "SELECT id, name, email, password_hash FROM users WHERE email = ?");
    query.bind(email);
    if (!query.step()) return std::nullopt;
    return read_user(query);
}

// --- Sessions ----------------------------------------------------------------

void Database::create_session(const std::string& token_hash, std::int64_t user_id,
                              std::int64_t expires_at) {
    const std::lock_guard lock(mutex_);
    Statement insert(db_, "INSERT INTO sessions (token_hash, user_id, expires_at) VALUES (?, ?, ?)");
    insert.bind(token_hash).bind(user_id).bind(expires_at).step();
}

std::optional<User> Database::find_user_by_session(const std::string& token_hash,
                                                   std::int64_t now) {
    const std::lock_guard lock(mutex_);
    Statement query(db_,
                    "SELECT users.id, users.name, users.email, users.password_hash "
                    "FROM sessions JOIN users ON users.id = sessions.user_id "
                    "WHERE sessions.token_hash = ? AND sessions.expires_at > ?");
    query.bind(token_hash).bind(now);
    if (!query.step()) return std::nullopt;
    return read_user(query);
}

void Database::delete_session(const std::string& token_hash) {
    const std::lock_guard lock(mutex_);
    Statement(db_, "DELETE FROM sessions WHERE token_hash = ?").bind(token_hash).step();
}

void Database::delete_expired_sessions(std::int64_t now) {
    const std::lock_guard lock(mutex_);
    Statement(db_, "DELETE FROM sessions WHERE expires_at <= ?").bind(now).step();
}

// --- Classes -----------------------------------------------------------------

std::vector<Meeting> Database::load_meetings(std::int64_t class_id) {
    std::vector<Meeting> meetings;
    Statement query(db_,
                    "SELECT day, start_minute, end_minute FROM meetings "
                    "WHERE class_id = ? ORDER BY day, start_minute");
    query.bind(class_id);
    while (query.step()) {
        meetings.push_back({static_cast<int>(query.integer(0)), static_cast<int>(query.integer(1)),
                            static_cast<int>(query.integer(2))});
    }
    return meetings;
}

std::vector<ClassInfo> Database::load_classes(std::int64_t user_id) {
    std::vector<ClassInfo> classes;
    Statement query(db_, "SELECT " + kClassColumns +
                             " FROM classes WHERE user_id = ? ORDER BY course_name, id");
    query.bind(user_id);
    while (query.step()) {
        classes.push_back(read_class(query));
        classes.back().meetings = load_meetings(classes.back().id);
    }
    return classes;
}

std::vector<ClassInfo> Database::list_classes(std::int64_t user_id) {
    const std::lock_guard lock(mutex_);
    return load_classes(user_id);
}

std::optional<ClassInfo> Database::find_class(std::int64_t user_id, std::int64_t class_id) {
    const std::lock_guard lock(mutex_);
    Statement query(db_, "SELECT " + kClassColumns + " FROM classes WHERE id = ? AND user_id = ?");
    query.bind(class_id).bind(user_id);
    if (!query.step()) return std::nullopt;
    ClassInfo info = read_class(query);
    info.meetings = load_meetings(info.id);
    return info;
}

bool Database::delete_class(std::int64_t user_id, std::int64_t class_id) {
    const std::lock_guard lock(mutex_);
    Statement(db_, "DELETE FROM classes WHERE id = ? AND user_id = ?")
        .bind(class_id)
        .bind(user_id)
        .step();
    return sqlite3_changes(db_) > 0;
}

SaveResult Database::save_class(std::int64_t user_id, ClassInfo info) {
    const std::lock_guard lock(mutex_);
    // The conflict check and the save share one transaction. Otherwise two requests arriving
    // together could both pass the check and leave overlapping classes behind.
    Transaction transaction(db_);

    const std::vector<ClassInfo> existing = load_classes(user_id);
    const bool is_new = info.id == 0;
    if (!is_new && std::none_of(existing.begin(), existing.end(),
                                [&](const ClassInfo& other) { return other.id == info.id; })) {
        return {SaveStatus::NotFound, {}, {}};
    }

    std::vector<Conflict> conflicts = find_conflicts(info.meetings, existing, info.id);
    if (!conflicts.empty()) return {SaveStatus::Conflict, {}, std::move(conflicts)};

    if (is_new) {
        Statement insert(db_,
                         "INSERT INTO classes (user_id, course_code, course_name, instructor, "
                         "location, color, notes) VALUES (?, ?, ?, ?, ?, ?, ?)");
        insert.bind(user_id)
            .bind(info.course_code)
            .bind(info.course_name)
            .bind(info.instructor)
            .bind(info.location)
            .bind(info.color)
            .bind(info.notes)
            .step();
        info.id = sqlite3_last_insert_rowid(db_);
    } else {
        Statement update(db_,
                         "UPDATE classes SET course_code = ?, course_name = ?, instructor = ?, "
                         "location = ?, color = ?, notes = ? WHERE id = ?");
        update.bind(info.course_code)
            .bind(info.course_name)
            .bind(info.instructor)
            .bind(info.location)
            .bind(info.color)
            .bind(info.notes)
            .bind(info.id)
            .step();
        Statement(db_, "DELETE FROM meetings WHERE class_id = ?").bind(info.id).step();
    }

    for (const Meeting& meeting : info.meetings) {
        Statement insert(db_,
                         "INSERT INTO meetings (class_id, day, start_minute, end_minute) "
                         "VALUES (?, ?, ?, ?)");
        insert.bind(info.id).bind(meeting.day).bind(meeting.start).bind(meeting.end).step();
    }
    info.meetings = load_meetings(info.id);  // same order as every other response

    transaction.commit();
    return {SaveStatus::Saved, std::move(info), {}};
}
