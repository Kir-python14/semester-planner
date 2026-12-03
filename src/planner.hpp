#pragma once

#include "storage.hpp"

namespace planner {

class Planner final {
public:
    explicit Planner(std::unique_ptr<EventStorage> storage);

    int Add(Event&& event);
    void Edit(int id, Event&& replacement);
    void Remove(int id);
    const Event& Get(int id) const;
    std::vector<Event> List(const EventFilter& filter) const;

private:
    void Commit(Schedule&& updated);

    std::unique_ptr<EventStorage> storage_;
    Schedule schedule_;
};

}  // namespace planner
