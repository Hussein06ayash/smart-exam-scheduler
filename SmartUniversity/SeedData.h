#pragma once
// ---------------------------------------------------------------------------
// SeedData - builds the starter dataset the first time the program runs
// (or when you choose "Reset to starter data"), so the demo never starts
// from empty files.
//
//  * a small university: 16 courses, 30 students in 4 year-groups, one final
//    exam per course. Registrations come from a fixed-seed std::mt19937, so
//    every machine (MSVC, GCC, Clang) generates exactly the same data.
//  * our group (personal component): 3 members with their real courses and
//    the official exam dates published by the university.
// ---------------------------------------------------------------------------
class University;

class SeedData {
public:
    static constexpr unsigned kSeed = 258;

    static void populate(University& university, unsigned seed = kSeed);
    static void addOurGroup(University& university);
};
