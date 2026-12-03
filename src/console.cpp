#include "console.hpp"

#include <array>
#include <exception>
#include <iostream>
#include <limits>
#include <sstream>

namespace planner {
namespace {

constexpr std::array<std::string_view, 4> kTypes{"пара", "дедлайн", "экзамен", "личная задача"};
constexpr std::array<std::string_view, 3> kPriorities{"низкий", "средний", "высокий"};
constexpr std::string_view kMenu = R"(
Планировщик учебного семестра
1. Все события
2. События на дату
3. События на неделю
4. Добавить событие
5. Редактировать событие
6. Удалить событие
0. Выход
)";

struct EndOfInput {};

std::string ReadLine(std::string_view prompt) {
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) {
        throw EndOfInput{};
    }
    return line;
}

int ReadNumber(std::string_view prompt, int minimum, int maximum) {
    while (true) {
        std::istringstream input(ReadLine(prompt));
        int value{};
        if (input >> value && (input >> std::ws).eof() && minimum <= value && value <= maximum) {
            return value;
        }
        std::cout << "Введите целое число от " << minimum << " до " << maximum << ".\n";
    }
}

Day ReadDate(std::string_view prompt) {
    while (true) {
        if (const auto date = ParseDate(ReadLine(prompt))) {
            return *date;
        }
        std::cout << "Введите существующую дату в формате ГГГГ-ММ-ДД.\n";
    }
}

std::string ReadTitle() {
    while (true) {
        auto title = ReadLine("Название: ");
        if (IsValidTitle(title)) {
            return title;
        }
        std::cout << "Введите непустое название в одну строку.\n";
    }
}

int ReadType(bool filter) {
    std::cout << "Тип (1 — пара, 2 — дедлайн, 3 — экзамен, 4 — личная задача";
    if (filter) {
        std::cout << ", 0 — любой";
    }
    return ReadNumber("): ", filter ? 0 : 1, static_cast<int>(kTypes.size()));
}

int ReadPriority(bool filter) {
    std::cout << "Приоритет (1 — низкий, 2 — средний, 3 — высокий";
    if (filter) {
        std::cout << ", 0 — любой";
    }
    return ReadNumber("): ", filter ? 0 : 1, static_cast<int>(kPriorities.size()));
}

Event ReadEvent() {
    return {0, ReadTitle(), ReadDate("Дата (ГГГГ-ММ-ДД): "),
            static_cast<EventType>(ReadType(false)), static_cast<Priority>(ReadPriority(false))};
}

int ReadId() {
    return ReadNumber("ID события: ", 1, std::numeric_limits<int>::max());
}

void PrintEvent(const Event& event) {
    const auto type = kTypes[static_cast<std::size_t>(event.type) - 1];
    const auto priority = kPriorities[static_cast<std::size_t>(event.priority) - 1];
    std::cout << '#' << event.id << " | " << FormatDate(event.date) << " | " << type
              << " | " << priority << " | " << event.title << '\n';
}

}  // namespace

void Console::ShowEvents(std::optional<DateRange> dates) const {
    EventFilter filter;
    filter.dates = dates;
    if (const int type = ReadType(true); type != 0) {
        filter.type = static_cast<EventType>(type);
    }
    if (const int priority = ReadPriority(true); priority != 0) {
        filter.priority = static_cast<Priority>(priority);
    }

    const auto events = planner_.List(filter);
    if (events.empty()) {
        std::cout << "Событий нет.\n";
    }
    for (const Event& event : events) {
        PrintEvent(event);
    }
}

void Console::Run() const {
    try {
        while (true) {
            std::cout << kMenu;
            const int action = ReadNumber("Выбор: ", 0, 6);
            try {
                switch (action) {
                    case 0:
                        return;
                    case 1:
                        ShowEvents();
                        break;
                    case 2: {
                        const Day date = ReadDate("Дата (ГГГГ-ММ-ДД): ");
                        ShowEvents(DateRange{date, date});
                        break;
                    }
                    case 3:
                        ShowEvents(WeekOf(ReadDate("Любая дата нужной недели (ГГГГ-ММ-ДД): ")));
                        break;
                    case 4: {
                        const int id = planner_.Add(ReadEvent());
                        std::cout << "Событие #" << id << " сохранено.\n";
                        break;
                    }
                    case 5: {
                        const int id = ReadId();
                        PrintEvent(planner_.Get(id));
                        std::cout << "Введите данные события заново.\n";
                        planner_.Edit(id, ReadEvent());
                        std::cout << "Изменения сохранены.\n";
                        break;
                    }
                    case 6:
                        planner_.Remove(ReadId());
                        std::cout << "Событие удалено.\n";
                        break;
                }
            } catch (const std::exception& error) {
                std::cout << "Ошибка: " << error.what() << '\n';
            }
        }
    } catch (const EndOfInput&) {
        std::cout << "\nВвод завершён.\n";
    }
}

}  // namespace planner
