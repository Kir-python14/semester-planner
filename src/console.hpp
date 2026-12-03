#pragma once

#include "planner.hpp"

namespace planner {

class Console final {
public:
    explicit Console(Planner& planner) : planner_(planner) {}
    void Run() const;

private:
    void ShowEvents(std::optional<DateRange> dates = std::nullopt) const;

    Planner& planner_;
};

}  // namespace planner
