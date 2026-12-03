#pragma once

#include <chrono>
#include <optional>
#include <string>
#include <string_view>

namespace planner {

using Day = std::chrono::sys_days;

enum class EventType { Class = 1, Deadline, Exam, Personal };
enum class Priority { Low = 1, Medium, High };

struct Event {
    int id{};
    std::string title;
    Day date{};
    EventType type{};
    Priority priority{};
};

struct DateRange {
    Day first;
    Day last;
};

struct EventFilter {
    std::optional<DateRange> dates;
    std::optional<EventType> type;
    std::optional<Priority> priority;
};

std::optional<Day> ParseDate(std::string_view text);
std::string FormatDate(Day date);
DateRange WeekOf(Day date);
bool IsValidTitle(std::string_view title);
void Validate(const Event& event);

}  // namespace planner
