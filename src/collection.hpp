#pragma once

#include <algorithm>
#include <iterator>
#include <vector>

namespace planner {

template <typename T, typename Predicate>
std::vector<T> Filter(const std::vector<T>& values, Predicate matches) {
    std::vector<T> result;
    std::copy_if(values.begin(), values.end(), std::back_inserter(result), matches);
    return result;
}

template <typename T, typename Key>
void SortBy(std::vector<T>& values, Key key) {
    std::ranges::sort(values, {}, key);
}

}  // namespace planner
