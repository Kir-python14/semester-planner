#include "planner.hpp"

#include "collection.hpp"

#include <limits>
#include <stdexcept>
#include <tuple>
#include <utility>

namespace planner {

Planner::Planner(std::unique_ptr<EventStorage> storage) : storage_(std::move(storage)) {
    if (!storage_) {
        throw std::invalid_argument("Требуется хранилище расписания.");
    }
    schedule_ = storage_->Load();
}

int Planner::Add(Event&& event) {
    Validate(event);
    if (schedule_.next_id == std::numeric_limits<int>::max()) {
        throw std::overflow_error("Закончились ID событий.");
    }
    Schedule updated = schedule_;
    const int id = updated.next_id++;
    event.id = id;
    updated.events.Add(std::move(event));
    Commit(std::move(updated));
    return id;
}

void Planner::Edit(int id, Event&& replacement) {
    Validate(replacement);
    Schedule updated = schedule_;
    replacement.id = id;
    updated.events.Replace(id, std::move(replacement));
    Commit(std::move(updated));
}

void Planner::Remove(int id) {
    Schedule updated = schedule_;
    updated.events.Remove(id);
    Commit(std::move(updated));
}

const Event& Planner::Get(int id) const {
    return schedule_.events.Get(id);
}

std::vector<Event> Planner::List(const EventFilter& filter) const {
    auto events = Filter(schedule_.events.Items(), [&filter](const Event& event) {
        const bool in_range = !filter.dates
            || (event.date >= filter.dates->first && event.date <= filter.dates->last);
        return in_range && (!filter.type || event.type == *filter.type)
            && (!filter.priority || event.priority == *filter.priority);
    });
    SortBy(events, [](const Event& event) {
        return std::tuple(event.date, -static_cast<int>(event.priority), event.id);
    });
    return events;
}

void Planner::Commit(Schedule&& updated) {
    // Keep the current schedule if writing its replacement fails.
    storage_->Save(updated);
    schedule_ = std::move(updated);
}

}  // namespace planner
