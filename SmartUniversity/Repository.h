#pragma once
// ---------------------------------------------------------------------------
// Repository<T> - a generic, ordered collection of entities keyed by ID.
//
// One template serves Student, Course and Exam. The static_assert makes sure
// T really is an Entity, and T::fromJson/T::toJson give us JSON loading and
// saving for free. Backed by std::map so listings are always sorted by ID.
//
// (Templates have to live in a header, so there is no Repository.cpp.)
// ---------------------------------------------------------------------------
#include "Entity.h"
#include "Json.h"

#include <cstddef>
#include <map>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

template <typename T>
class Repository {
    static_assert(std::is_base_of<Entity, T>::value, "Repository<T> requires T to derive from Entity");

public:
    bool contains(const std::string& key) const { return items_.count(key) > 0; }

    const T* find(const std::string& key) const {
        const auto it = items_.find(key);
        return it == items_.end() ? nullptr : &it->second;
    }

    T* find(const std::string& key) {
        const auto it = items_.find(key);
        return it == items_.end() ? nullptr : &it->second;
    }

    // Returns false (and changes nothing) if the key already exists.
    bool add(const T& item) { return items_.emplace(item.key(), item).second; }

    // Replaces an existing item with the same key; false if it does not exist.
    bool update(const T& item) {
        const auto it = items_.find(item.key());
        if (it == items_.end()) {
            return false;
        }
        it->second = item;
        return true;
    }

    bool remove(const std::string& key) { return items_.erase(key) > 0; }

    std::size_t size() const noexcept { return items_.size(); }
    bool empty() const noexcept { return items_.empty(); }
    void clear() noexcept { items_.clear(); }

    std::vector<const T*> all() const {
        std::vector<const T*> out;
        out.reserve(items_.size());
        for (const auto& entry : items_) {
            out.push_back(&entry.second);
        }
        return out;
    }

    template <typename Predicate>
    std::vector<const T*> where(Predicate predicate) const {
        std::vector<const T*> out;
        for (const auto& entry : items_) {
            if (predicate(entry.second)) {
                out.push_back(&entry.second);
            }
        }
        return out;
    }

    std::vector<std::string> keys() const {
        std::vector<std::string> out;
        out.reserve(items_.size());
        for (const auto& entry : items_) {
            out.push_back(entry.first);
        }
        return out;
    }

    typename std::map<std::string, T>::const_iterator begin() const noexcept { return items_.begin(); }
    typename std::map<std::string, T>::const_iterator end() const noexcept { return items_.end(); }

    JsonValue toJson() const {
        JsonValue arr = JsonValue::makeArray();
        for (const auto& entry : items_) {
            arr.push(entry.second.toJson());
        }
        return arr;
    }

    // Loads every valid element; bad or duplicate records are skipped and
    // described in `warnings` instead of aborting the whole load.
    void loadFromJson(const JsonValue& array, const std::string& what, std::vector<std::string>& warnings) {
        if (!array.isArray()) {
            throw JsonError(what + " file must contain a JSON array [ ... ]");
        }
        items_.clear();
        for (std::size_t i = 0; i < array.size(); ++i) {
            try {
                T item = T::fromJson(array.at(i));
                if (!add(item)) {
                    warnings.push_back(what + " #" + std::to_string(i + 1) + ": duplicate ID " + item.key() +
                                       " skipped");
                }
            } catch (const std::exception& ex) {
                warnings.push_back(what + " #" + std::to_string(i + 1) + " skipped: " + ex.what());
            }
        }
    }

private:
    std::map<std::string, T> items_;
};
