
#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

struct Meeting {
    int day = 0;  // 0 = Monday ... 6 = Sunday
    int start = 0;
    int end = 0;
};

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

struct Conflict {
    std::int64_t class_id = 0;
    std::string course_code;
    std::string course_name;
    Meeting existing;
    Meeting requested;
};

struct ScheduleEntry {
    ClassInfo info;
    Meeting meeting;
};

struct Today {
    std::string date;  
    int day = 0;
};

std::optional<int> parse_day(const std::string& text);        
std::optional<int> parse_time(const std::string& text);       
std::optional<int> day_of_date(const std::string& text);      
std::string day_name(int day);
std::string format_time(int minutes);
Today today();


bool overlaps(const Meeting& a, const Meeting& b);


std::vector<Conflict> find_conflicts(const std::vector<Meeting>& requested,
                                     const std::vector<ClassInfo>& existing,
                                     std::int64_t ignore_class_id = 0);


std::vector<ScheduleEntry> schedule_for_day(const std::vector<ClassInfo>& classes, int day);
