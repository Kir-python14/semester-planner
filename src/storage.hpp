#pragma once

#include "event.hpp"
#include "repository.hpp"

#include <cstdio>
#include <filesystem>
#include <memory>

namespace planner {

struct Schedule {
    Repository<Event> events;
    int next_id = 1;
};

class EventStorage {
public:
    virtual ~EventStorage() = default;
    virtual Schedule Load() const = 0;
    virtual void Save(const Schedule& schedule) const = 0;
};

class FileEventStorage final : public EventStorage {
public:
    explicit FileEventStorage(std::filesystem::path path);
    Schedule Load() const override;
    void Save(const Schedule& schedule) const override;

private:
    std::filesystem::path path_;
    std::unique_ptr<std::FILE, decltype(&std::fclose)> lock_;
};

}  // namespace planner
