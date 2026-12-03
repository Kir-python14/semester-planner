#pragma once

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

namespace planner {

// Each stored value has an integer id.
template <typename T>
class Repository final {
public:
    void Add(T&& value) {
        items_.push_back(std::move(value));
    }

    const T& Get(int id) const {
        return items_[IndexOf(id)];
    }

    void Replace(int id, T&& value) {
        items_[IndexOf(id)] = std::move(value);
    }

    void Remove(int id) {
        items_.erase(items_.begin() + IndexOf(id));
    }

    const std::vector<T>& Items() const {
        return items_;
    }

private:
    std::ptrdiff_t IndexOf(int id) const {
        const auto item = std::ranges::find(items_, id, &T::id);
        if (item == items_.end()) {
            throw std::invalid_argument("Событие с таким ID не найдено.");
        }
        return item - items_.begin();
    }

    std::vector<T> items_;
};

}  // namespace planner
