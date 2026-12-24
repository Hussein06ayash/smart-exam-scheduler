#pragma once
// ---------------------------------------------------------------------------
// Entity - abstract base class for everything we store in a Repository<T>.
// Each entity knows its unique key, how to serialize itself to JSON and how
// to describe itself in one line. Repository<T> relies only on this
// interface, which is what lets one template manage students, courses and
// exams alike (polymorphism + generic programming).
// ---------------------------------------------------------------------------
#include "Json.h"

#include <string>

class Entity {
public:
    virtual ~Entity();

    virtual std::string key() const = 0;      // unique ID used as the map key
    virtual JsonValue toJson() const = 0;     // serialized form for the .json file
    virtual std::string summary() const = 0;  // one-line human readable description

protected:
    Entity() = default;
    Entity(const Entity&) = default;
    Entity(Entity&&) = default;
    Entity& operator=(const Entity&) = default;
    Entity& operator=(Entity&&) = default;
};
