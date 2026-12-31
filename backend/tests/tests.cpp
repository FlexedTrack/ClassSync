// Run with: mingw32-make test
//
// Sends requests straight to the routes, with no network and a temporary
// in-memory database, so running this never touches timetable.db.

#include "auth.h"
#include "database.h"
#include "routes.h"
#include "schedule.h"

#include <filesystem>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

namespace {

int passed = 0;
int failed = 0;

void check(bool ok, const std::string& what) {
    if (ok) {
        ++passed;
    } else {
        ++failed;
        std::cout << "FAILED: " << what << "\n";
    }
}

struct Reply {
    int status = 0;
    std::string text;
    crow::json::rvalue json;
};

// Acts as the frontend. `token` is sent with every request once it is set.
struct Client {
    App& app;
    std::string token = "";

    Reply send(crow::HTTPMethod method, const std::string& url, const std::string& body = "") {
        crow::request req;
        req.method = method;
        req.raw_url = url;
        req.url = url.substr(0, url.find('?'));
        req.url_params = crow::query_string(url);
        req.body = body;
        if (!token.empty()) req.add_header("Authorization", "Bearer " + token);

        crow::response res;
        app.handle_full(req, res);
        return {res.code, res.body, crow::json::load(res.body)};
    }
    Reply get(const std::string& url) { return send(crow::HTTPMethod::Get, url); }
    Reply post(const std::string& url, const std::string& body = "") {
        return send(crow::HTTPMethod::Post, url, body);
    }
    Reply put(const std::string& url, const std::string& body) {
        return send(crow::HTTPMethod::Put, url, body);
    }
    Reply remove(const std::string& url) { return send(crow::HTTPMethod::Delete, url); }
};

void expect(const Reply& reply, int status, const std::string& what) {
    check(reply.status == status, what + " - expected " + std::to_string(status) + ", got " +
                                      std::to_string(reply.status) + " " + reply.text);
}

std::string meeting(const std::string& day, const std::string& start, const std::string& end) {
    return R"({"day":")" + day + R"(","start_time":")" + start + R"(","end_time":")" + end + R"("})";
}

std::string class_body(const std::string& name, const std::string& meetings) {
    return R"({"course_name":")" + name + R"(","meetings":[)" + meetings + "]}";
}

// Creates an account and returns a client that is logged in to it.
Client new_user(App& app, const std::string& email) {
    Client client{app};
    const Reply reply = client.post(
        "/api/auth/register", R"({"name":"Test","email":")" + email + R"(","password":"password1"})");
    expect(reply, 201, "register " + email);
    if (reply.status == 201) client.token = reply.json["token"].s();
    return client;
}

void test_schedule_rules() {
    check(parse_day("monday") == 0 && parse_day("SUNDAY") == 6, "day names ignore case");
    check(!parse_day("Mon") && !parse_day(""), "unknown day names are rejected");
    check(parse_time("00:00") == 0 && parse_time("23:59") == 1439, "valid times");
    for (const char* bad : {"24:00", "12:60", "9:00", "09-00", "ab:cd", "", "09:00 "}) {
        check(!parse_time(bad), std::string("rejects time '") + bad + "'");
    }
    check(format_time(545) == "09:05", "times are zero padded");
    check(day_of_date("2026-12-21") == 0, "21 Dec 2026 is a Monday");
    check(day_of_date("2028-02-29") == 1, "29 Feb 2028 is a Tuesday");
    check(!day_of_date("2026-02-29") && !day_of_date("2026-13-01"), "impossible dates are rejected");

    const Meeting base{0, 540, 600};  // Monday 09:00-10:00
    check(overlaps(base, {0, 570, 630}), "overlap at the end");
    check(overlaps(base, {0, 510, 541}), "overlap at the start by one minute");
    check(overlaps(base, {0, 550, 560}), "slot inside another");
    check(overlaps(base, {0, 500, 700}), "slot around another");
    check(overlaps(base, base), "identical slots");
    check(!overlaps(base, {0, 600, 660}), "back to back is fine");
    check(!overlaps(base, {0, 480, 540}), "back to back before is fine");
    check(!overlaps(base, {1, 540, 600}), "same time on another day is fine");
}

void test_passwords() {
    const std::string hash = hash_password("correct horse");
    check(hash.find("correct horse") == std::string::npos, "the hash does not contain the password");
    check(verify_password("correct horse", hash), "right password");
    check(!verify_password("correct horsf", hash), "wrong password");
    check(hash_password("correct horse") != hash, "the same password hashes differently each time");
}

void test_accounts(App& app, Database& database) {
    Client client{app};
    const std::string url = "/api/auth/register";
    expect(client.post(url, "not json"), 400, "broken JSON");
    expect(client.post(url, "[1]"), 400, "JSON that is not an object");
    expect(client.post(url, R"({"name":5,"email":"a@b.co","password":"password1"})"), 400, "name is a number");
    expect(client.post(url, R"({"name":" ","email":"a@b.co","password":"password1"})"), 400, "blank name");
    expect(client.post(url, R"({"name":"A","email":"a@b.co","password":"short"})"), 400, "short password");
    for (const char* bad : {"plain", "@b.co", "a@", "a@b", "a@b.", "a@@b.co", "a b@c.co"}) {
        expect(client.post(url, std::string(R"({"name":"A","password":"password1","email":")") + bad + "\"}"),
               400, std::string("bad email ") + bad);
    }
    expect(client.post(url, std::string(70000, ' ')), 413, "oversized request");

    const Reply created =
        client.post(url, R"({"name":"Sam","email":" Sam@Example.com ","password":"password1"})");
    expect(created, 201, "register");
    check(created.json["user"]["email"].s() == "sam@example.com", "email is trimmed and lowercased");
    check(created.text.find("password") == std::string::npos, "the reply never includes the password hash");

    const Reply duplicate = client.post(url, R"({"name":"S","email":"SAM@example.com","password":"password1"})");
    expect(duplicate, 409, "duplicate email");
    check(duplicate.json["field"].s() == "email", "the error names the field");

    const std::string login = "/api/auth/login";
    const Reply wrong = client.post(login, R"({"email":"sam@example.com","password":"password2"})");
    const Reply unknown = client.post(login, R"({"email":"nobody@example.com","password":"password1"})");
    expect(wrong, 401, "wrong password");
    expect(unknown, 401, "unknown email");
    check(wrong.text == unknown.text, "login errors do not reveal which emails exist");
    expect(client.post(login, R"({"email":"' OR '1'='1'--@x.co","password":"password1"})"), 400, "SQL in email");

    const Reply session = client.post(login, R"({"email":"Sam@example.com","password":"password1"})");
    expect(session, 200, "login");

    expect(client.get("/api/auth/me"), 401, "no token");
    client.token = "made-up";
    expect(client.get("/api/auth/me"), 401, "invalid token");
    client.token = session.json["token"].s();
    expect(client.get("/api/auth/me"), 200, "valid token");
    expect(client.post("/api/auth/logout"), 204, "log out");
    expect(client.get("/api/auth/me"), 401, "the token stops working after logout");

    const auto user = database.find_user_by_email("sam@example.com");
    database.create_session(hash_token("old"), user->id, 1000);
    client.token = "old";
    expect(client.get("/api/auth/me"), 401, "expired session");
}

void test_classes(App& app) {
    Client client = new_user(app, "classes@example.com");

    const Reply created = client.post("/api/classes", R"({
        "course_code": "CS101", "course_name": "Intro to Programming", "instructor": "Dr. Müller",
        "location": "Room 12", "color": "#FF8800", "notes": "Bring a laptop\nand a \"charger\"",
        "meetings": [{"day": "Wednesday", "start_time": "09:00", "end_time": "10:30"},
                     {"day": "monday", "start_time": "09:00", "end_time": "10:30"}]})");
    expect(created, 201, "add a class");
    const std::string url = "/api/classes/" + std::to_string(created.json["class"]["id"].i());

    const Reply details = client.get(url);
    expect(details, 200, "course details");
    const auto& info = details.json["class"];
    check(info["instructor"].s() == std::string("Dr. Müller"), "accented letters survive");
    check(info["notes"].s() == std::string("Bring a laptop\nand a \"charger\""), "quotes and newlines survive");
    check(info["meetings"].size() == 2 && info["meetings"][0]["day"].s() == std::string("Monday"),
          "meetings are sorted by day");

    // Conflicts
    const Reply clash = client.post("/api/classes", class_body("Maths", meeting("Monday", "10:00", "11:00")));
    expect(clash, 409, "overlapping class");
    check(clash.json["conflicts"].size() == 1 &&
              clash.json["conflicts"][0]["course_code"].s() == std::string("CS101") &&
              clash.json["conflicts"][0]["existing"]["end_time"].s() == std::string("10:30"),
          "the conflict says what it clashes with");
    check(client.get("/api/classes").json["classes"].size() == 1, "a conflicting class is not saved");

    const Reply maths = client.post("/api/classes", class_body("Maths", meeting("Monday", "10:30", "11:30")));
    expect(maths, 201, "back-to-back class");
    check(maths.json["class"]["color"].s() == std::string("#4F46E5"), "default color");
    const std::int64_t maths_id = maths.json["class"]["id"].i();
    const std::string maths_url = "/api/classes/" + std::to_string(maths_id);

    const std::string check_url = "/api/classes/check-conflicts";
    const std::string slot = R"({"meetings":[)" + meeting("Monday", "10:45", "11:45") + "]";
    const Reply checked = client.post(check_url, slot + "}");
    expect(checked, 200, "check conflicts");
    check(checked.json["has_conflict"].b(), "the check finds the clash");
    const Reply ignoring = client.post(check_url, slot + R"(,"class_id":)" + std::to_string(maths_id) + "}");
    check(!ignoring.json["has_conflict"].b(), "a class does not clash with itself");
    expect(client.post(check_url, slot + R"(,"class_id":"x"})"), 400, "class_id is text");

    // Editing
    expect(client.put(maths_url, class_body("Maths II", meeting("Monday", "10:45", "11:45"))), 200,
           "move a class so it overlaps its own old time");
    expect(client.put(maths_url, class_body("Maths II", meeting("Wednesday", "10:00", "11:00"))), 409,
           "move a class onto another");
    const Reply after = client.get(maths_url);
    check(after.json["class"]["course_name"].s() == std::string("Maths II") &&
              after.json["class"]["meetings"].size() == 1 &&
              after.json["class"]["meetings"][0]["start_time"].s() == std::string("10:45"),
          "a rejected edit changes nothing");
    expect(client.put("/api/classes/999999", class_body("X", meeting("Friday", "10:00", "11:00"))), 404,
           "edit a missing class");
    expect(client.put("/api/classes/0", class_body("X", meeting("Friday", "10:00", "11:00"))), 404,
           "id 0 does not create a class");

    // Validation
    const auto add = [&](const std::string& name, const std::string& meetings) {
        return client.post("/api/classes", class_body(name, meetings));
    };
    expect(add("", meeting("Friday", "10:00", "11:00")), 400, "no name");
    expect(add(std::string(121, 'x'), meeting("Friday", "10:00", "11:00")), 400, "name too long");
    expect(add("X", ""), 400, "no meetings");
    expect(add("X", "5"), 400, "meeting is a number");
    expect(add("X", meeting("Someday", "10:00", "11:00")), 400, "bad day");
    expect(add("X", meeting("Friday", "10", "11:00")), 400, "bad time");
    expect(add("X", meeting("Friday", "11:00", "11:00")), 400, "zero length");
    expect(add("X", meeting("Friday", "12:00", "11:00")), 400, "ends before it starts");
    expect(add("X", meeting("Friday", "10:00", "11:00") + "," + meeting("Friday", "10:30", "12:00")), 400,
           "a class that overlaps itself");
    expect(client.post("/api/classes", R"({"course_name":"X","color":"red","meetings":[)" +
                                           meeting("Friday", "10:00", "11:00") + "]}"),
           400, "bad color");

    // Schedules
    const Reply monday = client.get("/api/schedule/daily?date=2026-12-21");
    expect(monday, 200, "daily schedule by date");
    check(monday.json["day"].s() == std::string("Monday") && monday.json["classes"].size() == 2 &&
              monday.json["classes"][0]["start_time"].s() == std::string("09:00") &&
              monday.json["classes"][1]["start_time"].s() == std::string("10:45"),
          "the daily schedule is in time order");
    check(client.get("/api/schedule/daily?day=wednesday").json["classes"].size() == 1, "daily schedule by day");
    check(client.get("/api/schedule/daily?day=Sunday").json["classes"].size() == 0, "an empty day");
    check(client.get("/api/schedule/daily").json["day"].s() == day_name(today().day), "defaults to today");
    expect(client.get("/api/schedule/daily?day=x"), 400, "bad day");
    expect(client.get("/api/schedule/daily?date=2026-02-30"), 400, "bad date");
    expect(client.get("/api/schedule/daily?date=2026-12-21&day=Monday"), 400, "both date and day");
    const Reply week = client.get("/api/schedule/weekly");
    check(week.json["days"].size() == 7 && week.json["days"][0]["classes"].size() == 2 &&
              week.json["days"][2]["classes"].size() == 1 && week.json["days"][6]["classes"].size() == 0,
          "weekly timetable");

    // Another student must not see or change any of this.
    Client other = new_user(app, "other@example.com");
    check(other.get("/api/classes").json["classes"].size() == 0, "another user's list is empty");
    expect(other.get(url), 404, "another user cannot read the class");
    expect(other.put(url, class_body("Hacked", meeting("Friday", "10:00", "11:00"))), 404,
           "another user cannot edit the class");
    expect(other.remove(url), 404, "another user cannot delete the class");
    expect(other.post("/api/classes", class_body("Same slot", meeting("Monday", "09:00", "10:00"))), 201,
           "users do not conflict with each other");

    // Deleting
    expect(client.remove(url), 204, "delete a class");
    expect(client.get(url), 404, "a deleted class is gone");
    expect(client.remove(url), 404, "delete twice");
    expect(client.post("/api/classes", class_body("New", meeting("Wednesday", "09:00", "10:00"))), 201,
           "deleting a class frees its time slot");
}

void test_unknown_addresses(App& app) {
    Client client{app};
    expect(client.get("/api/health"), 200, "health");
    const Reply missing = client.get("/api/nope");
    expect(missing, 404, "unknown address");
    check(missing.json.has("error"), "404 replies are JSON");
    expect(client.remove("/api/auth/login"), 405, "wrong method");
    for (const char* url : {"/api/classes", "/api/classes/1", "/api/schedule/daily", "/api/schedule/weekly"}) {
        expect(client.get(url), 401, std::string("login needed for ") + url);
    }
}

// Many requests for the same slot at the same moment: exactly one may win.
void test_simultaneous_saves(App& app) {
    Client client = new_user(app, "race@example.com");
    std::vector<int> statuses(16);
    std::vector<std::thread> threads;
    for (std::size_t i = 0; i < statuses.size(); ++i) {
        threads.emplace_back([&, i] {
            Client copy = client;
            statuses[i] = copy.post("/api/classes", class_body("Race", meeting("Monday", "09:00", "10:00"))).status;
        });
    }
    for (std::thread& thread : threads) thread.join();

    int saved = 0, rejected = 0;
    for (const int status : statuses) {
        saved += status == 201;
        rejected += status == 409;
    }
    check(saved == 1 && rejected == 15, "only one of 16 simultaneous saves succeeds");
}

// Input nobody would type by accident. The server must answer with an error and keep going.
void test_hostile_input(App& app) {
    Client client = new_user(app, "hostile@example.com");
    const auto repeat = [](const std::string& text, int times) {
        std::string result;
        for (int i = 0; i < times; ++i) result += text;
        return result;
    };
    expect(client.post("/api/classes", repeat("[", 60000)), 400, "deeply nested lists");
    expect(client.post("/api/classes", repeat("{\"a\":", 10000)), 400, "deeply nested objects");
    expect(client.post("/api/classes", "{\"a\":" + repeat("[", 900) + repeat("]", 900) + "}"), 400,
           "valid JSON nested 900 deep");
    for (const char* id : {"abc", "-1", "99999999999999999999999", "18446744073709551615"}) {
        expect(client.get(std::string("/api/classes/") + id), 404, std::string("class id ") + id);
    }
    const std::string name = "'); DROP TABLE classes; --";
    const Reply saved = client.post("/api/classes", class_body(name, meeting("Friday", "10:00", "11:00")));
    expect(saved, 201, "a name containing SQL is just text");
    check(client.get("/api/classes").json["classes"][0]["course_name"].s() == name, "and is stored unchanged");
}

// Accounts, logins and classes must still be there after the server restarts.
void test_restart() {
    const auto path = std::filesystem::temp_directory_path() / "timetable_backend_tests.db";
    const auto delete_files = [&] {
        for (const char* suffix : {"", "-wal", "-shm"}) std::filesystem::remove(path.string() + suffix);
    };
    delete_files();
    std::int64_t class_id = 0;
    {
        Database database(path.string());
        const auto user = database.create_user("Sam", "sam@example.com", "hash");
        database.create_session("session", user->id, 2000);
        ClassInfo info;
        info.course_name = "Art";
        info.meetings = {{0, 540, 600}};
        class_id = database.save_class(user->id, info).saved.id;
    }
    {
        Database database(path.string());
        const auto user = database.find_user_by_session("session", 1000);
        check(user && user->email == "sam@example.com", "still logged in after a restart");
        const auto info = user ? database.find_class(user->id, class_id) : std::nullopt;
        check(info && info->course_name == "Art" && info->meetings.size() == 1, "classes survive a restart");
    }
    delete_files();
}

}  // namespace

int main() {
    Database database(":memory:");
    App app;
    app.loglevel(crow::LogLevel::Error);
    register_routes(app, database);
    app.validate();

    test_schedule_rules();
    test_passwords();
    test_accounts(app, database);
    test_classes(app);
    test_unknown_addresses(app);
    test_simultaneous_saves(app);
    test_hostile_input(app);
    test_restart();

    std::cout << passed << " checks passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}
