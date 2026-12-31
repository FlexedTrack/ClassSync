#include "schedule.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <ctime>

namespace {

const std::array<std::string, 7> kDayNames = {
    "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday"};

// Reads `length` digits starting at `pos`, or returns -1 if any is not a digit.
int read_digits(const std::string& text, std::size_t pos, std::size_t length) {
    int value = 0;
    for (std::size_t i = pos; i < pos + length; ++i) {
        if (text[i] < '0' || text[i] > '9') return -1;
        value = value * 10 + (text[i] - '0');
    }
    return value;
}

}  // namespace

std::optional<int> parse_day(const std::string& text) {
    const auto same_letter = [](unsigned char a, unsigned char b) {
        return std::tolower(a) == std::tolower(b);
    };
    for (std::size_t i = 0; i < kDayNames.size(); ++i) {
        if (std::equal(text.begin(), text.end(), kDayNames[i].begin(), kDayNames[i].end(),
                       same_letter)) {
            return static_cast<int>(i);
        }
    }
    return std::nullopt;
}

std::optional<int> parse_time(const std::string& text) {
    if (text.size() != 5 || text[2] != ':') return std::nullopt;
    const int hours = read_digits(text, 0, 2);
    const int minutes = read_digits(text, 3, 2);
    if (hours < 0 || hours > 23 || minutes < 0 || minutes > 59) return std::nullopt;
    return hours * 60 + minutes;
}

std::optional<int> day_of_date(const std::string& text) {
    if (text.size() != 10 || text[4] != '-' || text[7] != '-') return std::nullopt;
    const int year = read_digits(text, 0, 4);
    const int month = read_digits(text, 5, 2);
    const int day = read_digits(text, 8, 2);
    if (year < 0 || month < 0 || day < 0) return std::nullopt;

    const std::chrono::year_month_day date{std::chrono::year{year},
                                           std::chrono::month{static_cast<unsigned>(month)},
                                           std::chrono::day{static_cast<unsigned>(day)}};
    if (!date.ok()) return std::nullopt;  // e.g. 30 February

    const std::chrono::weekday weekday{std::chrono::sys_days{date}};
    return static_cast<int>(weekday.iso_encoding()) - 1;  // ISO: Monday = 1
}

std::string day_name(int day) {
    return kDayNames.at(static_cast<std::size_t>(day));
}

std::string format_time(int minutes) {
    char buffer[16];
    std::snprintf(buffer, sizeof buffer, "%02d:%02d", minutes / 60, minutes % 60);
    return buffer;
}

Today today() {
    const std::time_t now = std::time(nullptr);
    std::tm local{};
#ifdef _WIN32
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    char buffer[16];
    std::strftime(buffer, sizeof buffer, "%Y-%m-%d", &local);
    return {buffer, (local.tm_wday + 6) % 7};  // tm_wday: Sunday = 0
}

bool overlaps(const Meeting& a, const Meeting& b) {
    return a.day == b.day && a.start < b.end && b.start < a.end;
}

std::vector<Conflict> find_conflicts(const std::vector<Meeting>& requested,
                                     const std::vector<ClassInfo>& existing,
                                     std::int64_t ignore_class_id) {
    std::vector<Conflict> conflicts;
    for (const ClassInfo& other : existing) {
        if (other.id == ignore_class_id) continue;
        for (const Meeting& theirs : other.meetings) {
            for (const Meeting& ours : requested) {
                if (overlaps(ours, theirs)) {
                    conflicts.push_back(
                        {other.id, other.course_code, other.course_name, theirs, ours});
                }
            }
        }
    }
    return conflicts;
}

std::vector<ScheduleEntry> schedule_for_day(const std::vector<ClassInfo>& classes, int day) {
    std::vector<ScheduleEntry> entries;
    for (const ClassInfo& info : classes) {
        for (const Meeting& meeting : info.meetings) {
            if (meeting.day == day) entries.push_back({info, meeting});
        }
    }
    std::sort(entries.begin(), entries.end(), [](const ScheduleEntry& a, const ScheduleEntry& b) {
        return a.meeting.start < b.meeting.start;
    });
    return entries;
}
