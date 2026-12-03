#include "event.hpp"

#include <charconv>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace planner {

std::optional<Day> ParseDate(std::string_view text) {
    if (text.size() != 10 || text[4] != '-' || text[7] != '-') {
        return std::nullopt;
    }

    int year{};
    unsigned month{}, day{};
    const auto end = text.data() + text.size();
    const auto y = std::from_chars(text.data(), text.data() + 4, year);
    const auto m = std::from_chars(text.data() + 5, text.data() + 7, month);
    const auto d = std::from_chars(text.data() + 8, end, day);
    if (y.ptr != text.data() + 4 || m.ptr != text.data() + 7 || d.ptr != end
        || year < 1 || month < 1 || month > 12 || day < 1 || day > 31) {
        return std::nullopt;
    }

    const auto date = std::chrono::year{year} / month / day;
    if (!date.ok()) {
        return std::nullopt;
    }
    return Day{date};
}

std::string FormatDate(Day date) {
    const std::chrono::year_month_day calendar{date};
    std::ostringstream text;
    text << std::setfill('0') << std::setw(4) << int(calendar.year()) << '-'
         << std::setw(2) << unsigned(calendar.month()) << '-'
         << std::setw(2) << unsigned(calendar.day());
    return text.str();
}

DateRange WeekOf(Day date) {
    const auto weekday = std::chrono::weekday{date}.iso_encoding();
    const Day monday = date - std::chrono::days{weekday - 1};
    return {monday, monday + std::chrono::days{6}};
}

bool IsValidTitle(std::string_view title) {
    return title.find_first_not_of(" \t\r\n\v\f") != std::string_view::npos
        && title.find_first_of("\r\n") == std::string_view::npos;
}

void Validate(const Event& event) {
    if (!IsValidTitle(event.title)) {
        throw std::invalid_argument("Введите непустое название в одну строку.");
    }
    if (event.date < Day{std::chrono::year{1} / 1 / 1}
        || event.date > Day{std::chrono::year{9999} / 12 / 31}) {
        throw std::invalid_argument("Дата выходит за диапазон 0001–9999.");
    }
    if (event.type < EventType::Class || event.type > EventType::Personal) {
        throw std::invalid_argument("Неизвестный тип события.");
    }
    if (event.priority < Priority::Low || event.priority > Priority::High) {
        throw std::invalid_argument("Неизвестный приоритет.");
    }
}

}  // namespace planner
