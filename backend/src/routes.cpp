#include "routes.h"

#include "auth.h"
#include "schedule.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <ctime>
#include <exception>
#include <string>
#include <utility>
#include <vector>

using crow::json::rvalue;  // JSON we received
using crow::json::wvalue;  // JSON we send

namespace {

constexpr std::size_t kMaxBodyBytes = 64 * 1024;
constexpr std::size_t kMaxMeetings = 20;
constexpr std::int64_t kSessionSeconds = 7 * 24 * 60 * 60;
const std::string kDefaultColor = "#4F46E5";

// Throw this anywhere in a route to stop and send an error to the client.
// `field` names the input that was wrong, so the frontend can highlight it.
struct ApiError {
    int status;
    std::string message;
    std::string field = "";
};

crow::response error_response(const ApiError& error) {
    wvalue body;
    body["error"] = error.message;
    if (!error.field.empty()) body["field"] = error.field;
    return crow::response(error.status, body);
}

std::int64_t now_seconds() {
    return static_cast<std::int64_t>(std::time(nullptr));
}

// --- Reading requests --------------------------------------------------------

rvalue read_json(const crow::request& req) {
    if (req.body.size() > kMaxBodyBytes) throw ApiError{413, "The request is too large"};
    rvalue body = crow::json::load(req.body);
    if (!body || body.t() != crow::json::type::Object) {
        throw ApiError{400, "The request body must be a JSON object"};
    }
    return body;
}

std::string trim(const std::string& text) {
    const char* const spaces = " \t\r\n";
    const auto first = text.find_first_not_of(spaces);
    if (first == std::string::npos) return "";
    return text.substr(first, text.find_last_not_of(spaces) - first + 1);
}

// Counts characters rather than bytes, so accented letters and emoji are not penalised.
std::size_t character_count(const std::string& utf8) {
    return static_cast<std::size_t>(std::count_if(utf8.begin(), utf8.end(), [](unsigned char c) {
        return (c & 0xC0) != 0x80;
    }));
}

// Reads a text field exactly as sent. A missing or null field counts as empty.
std::string read_raw_text(const rvalue& body, const std::string& field) {
    if (!body.has(field) || body[field].t() == crow::json::type::Null) return "";
    if (body[field].t() != crow::json::type::String) {
        throw ApiError{400, field + " must be text", field};
    }
    return body[field].s();
}

std::string read_text(const rvalue& body, const std::string& field, std::size_t max_length) {
    const std::string text = trim(read_raw_text(body, field));
    if (character_count(text) > max_length) {
        throw ApiError{400, field + " must be at most " + std::to_string(max_length) + " characters",
                       field};
    }
    return text;
}

std::string read_required_text(const rvalue& body, const std::string& field,
                               std::size_t max_length) {
    std::string text = read_text(body, field, max_length);
    if (text.empty()) throw ApiError{400, field + " is required", field};
    return text;
}

std::string read_email(const rvalue& body) {
    std::string email = read_required_text(body, "email", 254);
    std::transform(email.begin(), email.end(), email.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

    // Only catches obvious typos. Sending a message is the only real test of an address.
    const auto at = email.find('@');
    const auto dot = email.rfind('.');
    const bool has_space = std::any_of(email.begin(), email.end(),
                                       [](unsigned char c) { return c <= ' '; });
    const bool one_at = at != std::string::npos && email.find('@', at + 1) == std::string::npos;
    const bool looks_valid = one_at && at > 0 && dot != std::string::npos && dot > at + 1 &&
                             dot + 1 < email.size();
    if (has_space || !looks_valid) throw ApiError{400, "Enter a valid email address", "email"};
    return email;
}

std::string read_new_password(const rvalue& body) {
    const std::string password = read_raw_text(body, "password");  // spaces are allowed, so no trim
    const std::size_t length = character_count(password);
    if (length < 8 || length > 128) {
        throw ApiError{400, "password must be 8 to 128 characters", "password"};
    }
    return password;
}

std::string read_color(const rvalue& body) {
    const std::string color = read_text(body, "color", 7);
    if (color.empty()) return kDefaultColor;
    const bool valid = color.size() == 7 && color[0] == '#' &&
                       std::all_of(color.begin() + 1, color.end(),
                                   [](unsigned char c) { return std::isxdigit(c) != 0; });
    if (!valid) throw ApiError{400, "color must look like #4F46E5", "color"};
    return color;
}

std::vector<Meeting> read_meetings(const rvalue& body) {
    const auto fail = [](const std::string& message) { throw ApiError{400, message, "meetings"}; };

    if (!body.has("meetings") || body["meetings"].t() != crow::json::type::List ||
        body["meetings"].size() == 0) {
        fail("Add at least one meeting time");
    }
    if (body["meetings"].size() > kMaxMeetings) {
        fail("A class can have at most " + std::to_string(kMaxMeetings) + " meeting times");
    }

    std::vector<Meeting> meetings;
    for (const rvalue& item : body["meetings"]) {
        if (item.t() != crow::json::type::Object) {
            fail("Each meeting needs a day, start_time and end_time");
        }
        const auto day = parse_day(read_text(item, "day", 20));
        const auto start = parse_time(read_text(item, "start_time", 20));
        const auto end = parse_time(read_text(item, "end_time", 20));
        if (!day) fail("day must be a weekday name such as Monday");
        if (!start) fail("start_time must be a 24-hour time such as 09:00");
        if (!end) fail("end_time must be a 24-hour time such as 10:30");
        if (*end <= *start) fail("end_time must be later than start_time");

        const Meeting meeting{*day, *start, *end};
        for (const Meeting& other : meetings) {
            if (overlaps(meeting, other)) fail("Two meeting times of this class overlap each other");
        }
        meetings.push_back(meeting);
    }
    return meetings;
}

ClassInfo read_class(const crow::request& req) {
    const rvalue body = read_json(req);
    ClassInfo info;
    info.course_name = read_required_text(body, "course_name", 120);
    info.course_code = read_text(body, "course_code", 20);
    info.instructor = read_text(body, "instructor", 100);
    info.location = read_text(body, "location", 100);
    info.notes = read_text(body, "notes", 2000);
    info.color = read_color(body);
    info.meetings = read_meetings(body);
    return info;
}

// --- Writing responses -------------------------------------------------------

wvalue to_json(const User& user) {
    wvalue json;
    json["id"] = user.id;
    json["name"] = user.name;
    json["email"] = user.email;
    return json;
}

wvalue to_json(const Meeting& meeting) {
    wvalue json;
    json["day"] = day_name(meeting.day);
    json["start_time"] = format_time(meeting.start);
    json["end_time"] = format_time(meeting.end);
    return json;
}

// Declared here because the list version below needs to know about them.
wvalue to_json(const ClassInfo& info);
wvalue to_json(const Conflict& conflict);
wvalue to_json(const ScheduleEntry& entry);

// Turns a list of any of the types above into a JSON array.
template <typename T>
wvalue to_json(const std::vector<T>& items) {
    wvalue::list list;
    for (const T& item : items) list.push_back(to_json(item));
    return wvalue(std::move(list));
}

wvalue to_json(const ClassInfo& info) {
    wvalue json;
    json["id"] = info.id;
    json["course_code"] = info.course_code;
    json["course_name"] = info.course_name;
    json["instructor"] = info.instructor;
    json["location"] = info.location;
    json["color"] = info.color;
    json["notes"] = info.notes;
    json["meetings"] = to_json(info.meetings);
    return json;
}

wvalue to_json(const Conflict& conflict) {
    wvalue json;
    json["class_id"] = conflict.class_id;
    json["course_code"] = conflict.course_code;
    json["course_name"] = conflict.course_name;
    json["existing"] = to_json(conflict.existing);
    json["requested"] = to_json(conflict.requested);
    return json;
}

wvalue to_json(const ScheduleEntry& entry) {
    wvalue json;
    json["class_id"] = entry.info.id;
    json["course_code"] = entry.info.course_code;
    json["course_name"] = entry.info.course_name;
    json["instructor"] = entry.info.instructor;
    json["location"] = entry.info.location;
    json["color"] = entry.info.color;
    json["start_time"] = format_time(entry.meeting.start);
    json["end_time"] = format_time(entry.meeting.end);
    return json;
}

// The reply to adding or editing a class.
crow::response save_response(const SaveResult& result, int success_status) {
    if (result.status == SaveStatus::NotFound) throw ApiError{404, "Class not found"};

    wvalue body;
    if (result.status == SaveStatus::Conflict) {
        const Conflict& first = result.conflicts.front();
        body["error"] = "This overlaps with " + first.course_name + " on " +
                        day_name(first.existing.day) + " " + format_time(first.existing.start) +
                        "-" + format_time(first.existing.end);
        body["conflicts"] = to_json(result.conflicts);
        return crow::response(409, body);
    }
    body["class"] = to_json(result.saved);
    return crow::response(success_status, body);
}

// --- Login -------------------------------------------------------------------

// Reads the token from the "Authorization: Bearer <token>" header.
std::string read_token(const crow::request& req) {
    const std::string prefix = "Bearer ";
    const std::string& header = req.get_header_value("Authorization");
    if (header.rfind(prefix, 0) != 0) throw ApiError{401, "Please log in"};
    return header.substr(prefix.size());
}

User require_user(const crow::request& req, Database& database) {
    const auto user = database.find_user_by_session(hash_token(read_token(req)), now_seconds());
    if (!user) throw ApiError{401, "Please log in"};
    return *user;
}

crow::response start_session(Database& database, const User& user, int status) {
    const std::string token = create_token();
    const std::int64_t now = now_seconds();
    database.delete_expired_sessions(now);
    database.create_session(hash_token(token), user.id, now + kSessionSeconds);

    wvalue body;
    body["token"] = token;
    body["expires_in"] = kSessionSeconds;
    body["user"] = to_json(user);
    return crow::response(status, body);
}

void register_auth_routes(App& app, Database& database) {
    CROW_ROUTE(app, "/api/auth/register")
        .methods(crow::HTTPMethod::Post)([&database](const crow::request& req) {
            const rvalue body = read_json(req);
            const std::string name = read_required_text(body, "name", 100);
            const std::string email = read_email(body);
            const std::string password = read_new_password(body);

            const auto user = database.create_user(name, email, hash_password(password));
            if (!user) throw ApiError{409, "An account with this email already exists", "email"};
            return start_session(database, *user, 201);
        });

    CROW_ROUTE(app, "/api/auth/login")
        .methods(crow::HTTPMethod::Post)([&database](const crow::request& req) {
            // Used when the email is unknown, so that case takes as long as a wrong password
            // and the response time does not reveal who has an account.
            static const std::string unknown_user_hash = hash_password(create_token());

            const rvalue body = read_json(req);
            const std::string email = read_email(body);
            const std::string password = read_raw_text(body, "password");

            const auto user = database.find_user_by_email(email);
            const bool correct =
                verify_password(password, user ? user->password_hash : unknown_user_hash);
            if (!user || !correct) throw ApiError{401, "Incorrect email or password"};
            return start_session(database, *user, 200);
        });

    CROW_ROUTE(app, "/api/auth/logout")
        .methods(crow::HTTPMethod::Post)([&database](const crow::request& req) {
            database.delete_session(hash_token(read_token(req)));
            return crow::response(204);
        });

    CROW_ROUTE(app, "/api/auth/me")([&database](const crow::request& req) {
        wvalue body;
        body["user"] = to_json(require_user(req, database));
        return crow::response(body);
    });
}

// --- Classes -----------------------------------------------------------------

void register_class_routes(App& app, Database& database) {
    CROW_ROUTE(app, "/api/classes")([&database](const crow::request& req) {
        const User user = require_user(req, database);
        wvalue body;
        body["classes"] = to_json(database.list_classes(user.id));
        return crow::response(body);
    });

    CROW_ROUTE(app, "/api/classes")
        .methods(crow::HTTPMethod::Post)([&database](const crow::request& req) {
            const User user = require_user(req, database);
            return save_response(database.save_class(user.id, read_class(req)), 201);
        });

    CROW_ROUTE(app, "/api/classes/<uint>")
    ([&database](const crow::request& req, std::uint64_t id) {
        const User user = require_user(req, database);
        const auto info = database.find_class(user.id, static_cast<std::int64_t>(id));
        if (!info) throw ApiError{404, "Class not found"};
        wvalue body;
        body["class"] = to_json(*info);
        return crow::response(body);
    });

    CROW_ROUTE(app, "/api/classes/<uint>")
        .methods(crow::HTTPMethod::Put)([&database](const crow::request& req, std::uint64_t id) {
            const User user = require_user(req, database);
            ClassInfo info = read_class(req);
            info.id = static_cast<std::int64_t>(id);
            // save_class treats 0 as "add a new class", and no saved class ever has id 0.
            if (info.id == 0) throw ApiError{404, "Class not found"};
            return save_response(database.save_class(user.id, std::move(info)), 200);
        });

    CROW_ROUTE(app, "/api/classes/<uint>")
        .methods(crow::HTTPMethod::Delete)([&database](const crow::request& req, std::uint64_t id) {
            const User user = require_user(req, database);
            if (!database.delete_class(user.id, static_cast<std::int64_t>(id))) {
                throw ApiError{404, "Class not found"};
            }
            return crow::response(204);
        });

    // Lets the form warn about a clash while the user is still typing. Saves nothing.
    CROW_ROUTE(app, "/api/classes/check-conflicts")
        .methods(crow::HTTPMethod::Post)([&database](const crow::request& req) {
            const User user = require_user(req, database);
            const rvalue json = read_json(req);
            const std::vector<Meeting> meetings = read_meetings(json);

            std::int64_t ignore_class_id = 0;
            if (json.has("class_id") && json["class_id"].t() != crow::json::type::Null) {
                if (json["class_id"].t() != crow::json::type::Number) {
                    throw ApiError{400, "class_id must be a number", "class_id"};
                }
                ignore_class_id = json["class_id"].i();
            }

            const auto conflicts =
                find_conflicts(meetings, database.list_classes(user.id), ignore_class_id);
            wvalue body;
            body["has_conflict"] = !conflicts.empty();
            body["conflicts"] = to_json(conflicts);
            return crow::response(body);
        });
}

// --- Schedules ---------------------------------------------------------------

void register_schedule_routes(App& app, Database& database) {
    // ?date=2026-12-21 or ?day=Monday. With neither, today.
    CROW_ROUTE(app, "/api/schedule/daily")([&database](const crow::request& req) {
        const User user = require_user(req, database);
        const char* const date_param = req.url_params.get("date");
        const char* const day_param = req.url_params.get("day");
        if (date_param && day_param) throw ApiError{400, "Send either date or day, not both"};

        wvalue body;
        int day = 0;
        if (day_param) {
            const auto parsed = parse_day(day_param);
            if (!parsed) throw ApiError{400, "day must be a weekday name such as Monday", "day"};
            day = *parsed;
        } else if (date_param) {
            const auto parsed = day_of_date(date_param);
            if (!parsed) throw ApiError{400, "date must look like 2026-12-21", "date"};
            day = *parsed;
            body["date"] = std::string(date_param);
        } else {
            const Today now = today();
            day = now.day;
            body["date"] = now.date;
        }
        body["day"] = day_name(day);
        body["classes"] = to_json(schedule_for_day(database.list_classes(user.id), day));
        return crow::response(body);
    });

    CROW_ROUTE(app, "/api/schedule/weekly")([&database](const crow::request& req) {
        const User user = require_user(req, database);
        const std::vector<ClassInfo> classes = database.list_classes(user.id);
        wvalue::list days;
        for (int day = 0; day < 7; ++day) {
            wvalue column;
            column["day"] = day_name(day);
            column["classes"] = to_json(schedule_for_day(classes, day));
            days.push_back(std::move(column));
        }
        wvalue body;
        body["days"] = std::move(days);
        return crow::response(body);
    });
}

}  // namespace

void register_routes(App& app, Database& database) {
    // Every exception thrown by a route ends up here.
    app.exception_handler([](crow::response& res) {
        try {
            throw;
        } catch (const ApiError& error) {
            res = error_response(error);
        } catch (const std::exception& error) {
            // Details go to the server log only; they could reveal internals to a client.
            CROW_LOG_ERROR << "Request failed: " << error.what();
            res = error_response({500, "Something went wrong on the server"});
        }
    });

    CROW_CATCHALL_ROUTE(app)
    ([](crow::response& res) {
        const bool wrong_method = res.code == 405;
        res = wrong_method ? error_response({405, "This address does not support that method"})
                           : error_response({404, "There is nothing at this address"});
    });

    CROW_ROUTE(app, "/api/health")([] {
        wvalue body;
        body["status"] = "ok";
        return crow::response(body);
    });

    register_auth_routes(app, database);
    register_class_routes(app, database);
    register_schedule_routes(app, database);
}
