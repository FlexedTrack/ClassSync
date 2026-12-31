// The timetable rules: days, times and conflict detection.
// Nothing in here knows about HTTP or the database.
#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

// One weekly time slot, e.g. Monday 09:00-10:30.
// Times are stored as minutes since midnight, so 09:00 is 540.
struct Meeting {
    int day = 0;  // 0 = Monday ... 6 = Sunday
    int start = 0;
    int end = 0;
};

// A class on a student's timetable. It can meet several times a week.
struct ClassInfo {
    std::int64_t id = 0;
    std::string course_code;
    std::string course_name;
    std::string instructor;
    std::string location;
    std::string color;
    std::string notes;
    std::vector<Meeting> meetings;
};

// A requested time slot that overlaps a class already on the timetable.
struct Conflict {
    std::int64_t class_id = 0;
    std::string course_code;
    std::string course_name;
    Meeting existing;
    Meeting requested;
};

// One line of a daily schedule: a class and the slot it occupies that day.
struct ScheduleEntry {
    ClassInfo info;
    Meeting meeting;
};

struct Today {
    std::string date;  // YYYY-MM-DD
    int day = 0;
};

// The parse functions return nullopt when the text is not valid.
std::optional<int> parse_day(const std::string& text);        // "Monday" -> 0
std::optional<int> parse_time(const std::string& text);       // "09:30"  -> 570
std::optional<int> day_of_date(const std::string& text);      // "2026-12-21" -> 0
std::string day_name(int day);
std::string format_time(int minutes);
Today today();

// True when two slots are on the same day and share any time.
// A class ending at 10:00 does not overlap one starting at 10:00.
bool overlaps(const Meeting& a, const Meeting& b);

// Compares the requested slots with every existing class. When editing a class,
// pass its id as ignore_class_id so it is not reported as conflicting with itself.
std::vector<Conflict> find_conflicts(const std::vector<Meeting>& requested,
                                     const std::vector<ClassInfo>& existing,
                                     std::int64_t ignore_class_id = 0);

// Everything happening on one day, earliest first.
std::vector<ScheduleEntry> schedule_for_day(const std::vector<ClassInfo>& classes, int day);
