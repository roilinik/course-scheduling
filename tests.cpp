#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "doctest.h"
#include "Algorithms.h"

#include <cstddef>
#include <random>
#include <string>
#include <vector>

// ===========================================================================
// Test helpers
// ===========================================================================

namespace {

Course mk(const std::string& id, int start, int finish, long long enrollments) {
    Course c;
    c.id = id;
    c.start = start;
    c.finish = finish;
    c.enrollments = enrollments;
    return c;
}

bool sameCourse(const Course& a, const Course& b) {
    return a.id == b.id && a.start == b.start && a.finish == b.finish &&
           a.enrollments == b.enrollments;
}

bool sameList(const std::vector<Course>& a, const std::vector<Course>& b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (!sameCourse(a[i], b[i])) return false;
    }
    return true;
}

std::vector<std::string> ids(const std::vector<Course>& list) {
    std::vector<std::string> out;
    for (std::size_t i = 0; i < list.size(); ++i) out.push_back(list[i].id);
    return out;
}

// True if `c` appears in `input` with exactly the same fields.
bool takenFromInput(const Course& c, const std::vector<Course>& input) {
    for (std::size_t i = 0; i < input.size(); ++i) {
        if (sameCourse(c, input[i])) return true;
    }
    return false;
}

// `b` is a permutation of `a` (same records, ids are unique).
bool isPermutation(const std::vector<Course>& a, const std::vector<Course>& b) {
    if (a.size() != b.size()) return false;
    std::vector<bool> used(b.size(), false);
    for (std::size_t i = 0; i < a.size(); ++i) {
        bool found = false;
        for (std::size_t j = 0; j < b.size(); ++j) {
            if (!used[j] && sameCourse(a[i], b[j])) {
                used[j] = true;
                found = true;
                break;
            }
        }
        if (!found) return false;
    }
    return true;
}

bool sortedByFinishOrder(const std::vector<Course>& v) {
    for (std::size_t i = 1; i < v.size(); ++i) {
        const Course& a = v[i - 1];
        const Course& b = v[i];
        if (a.finish != b.finish) { if (a.finish > b.finish) return false; continue; }
        if (a.start != b.start) { if (a.start > b.start) return false; continue; }
        if (!(a.id < b.id)) return false;
    }
    return true;
}

bool sortedByStartOrder(const std::vector<Course>& v) {
    for (std::size_t i = 1; i < v.size(); ++i) {
        const Course& a = v[i - 1];
        const Course& b = v[i];
        if (a.start != b.start) { if (a.start > b.start) return false; continue; }
        if (a.finish != b.finish) { if (a.finish > b.finish) return false; continue; }
        if (!(a.id < b.id)) return false;
    }
    return true;
}

// A single-classroom selection is valid if: every course comes from the input
// unchanged, no id repeats, and the courses are in time order with no overlap
// (each course finishes no later than the next one starts).
bool validSingleRoom(const std::vector<Course>& chosen,
                     const std::vector<Course>& input) {
    for (std::size_t i = 0; i < chosen.size(); ++i) {
        if (!takenFromInput(chosen[i], input)) return false;
        for (std::size_t j = i + 1; j < chosen.size(); ++j) {
            if (chosen[i].id == chosen[j].id) return false;
            if (coursesOverlap(chosen[i], chosen[j])) return false;
        }
        if (i > 0 && chosen[i - 1].finish > chosen[i].start) return false;
    }
    return true;
}

// A classroom allocation is valid if: no room is empty, every input course
// appears exactly once (unchanged), and each room is in time order with no
// overlap.
bool validRooms(const std::vector<std::vector<Course>>& rooms,
                const std::vector<Course>& input) {
    std::vector<Course> all;
    for (std::size_t r = 0; r < rooms.size(); ++r) {
        if (rooms[r].empty()) return false;
        if (!validSingleRoom(rooms[r], input)) return false;
        for (std::size_t i = 0; i < rooms[r].size(); ++i) all.push_back(rooms[r][i]);
    }
    return isPermutation(input, all);
}

// Independent lower bound for ROOMS: the maximum number of courses taking
// place at the same moment. The maximum is reached at some start time.
std::size_t maxSimultaneous(const std::vector<Course>& courses) {
    std::size_t best = 0;
    for (std::size_t i = 0; i < courses.size(); ++i) {
        int t = courses[i].start;
        std::size_t active = 0;
        for (std::size_t j = 0; j < courses.size(); ++j) {
            if (courses[j].start <= t && t < courses[j].finish) ++active;
        }
        if (active > best) best = active;
    }
    return best;
}

// Random generator with a fixed seed. std::mt19937 is fully specified by the
// standard, and we avoid std::uniform_int_distribution (implementation
// defined), so the inputs are reproducible with any compiler.
const unsigned RANDOM_SEED = 20261130u;

int randIn(std::mt19937& rng, int lo, int hi) {  // inclusive
    return lo + static_cast<int>(rng() % static_cast<unsigned>(hi - lo + 1));
}

// Two styles: "fine" (any minute, many partial overlaps) and "coarse"
// (multiples of 5, many equal and touching end points).
std::vector<Course> randomCourses(std::mt19937& rng, std::size_t n, bool coarse) {
    std::vector<Course> v;
    for (std::size_t i = 0; i < n; ++i) {
        int start, finish;
        if (coarse) {
            start = 5 * randIn(rng, 0, 8);
            finish = start + 5 * randIn(rng, 1, 3);
        } else {
            start = randIn(rng, 0, 40);
            finish = start + randIn(rng, 1, 12);
        }
        long long w = randIn(rng, 1, 20);
        v.push_back(mk("C" + std::to_string(i), start, finish, w));
    }
    return v;
}

struct Results {
    std::vector<Course> count;
    std::vector<std::vector<Course>> rooms;
    std::vector<Course> enroll;
};

// Same pipeline as main.cpp.
Results runAll(const std::vector<Course>& input) {
    Results r;
    std::vector<Course> sorted(input);
    mergeSort(sorted);
    r.count = selectCourses(sorted);
    r.enroll = selectCoursesDP(sorted);
    r.rooms = allocateClassrooms(input);
    return r;
}

}  // namespace

// ===========================================================================
// Assignment examples (expected outputs given in the assignment)
// ===========================================================================

TEST_CASE("sample: Algorithms, Databases, Operating_Systems") {
    std::vector<Course> in;
    in.push_back(mk("Algorithms", 540, 600, 4));
    in.push_back(mk("Databases", 600, 660, 4));
    in.push_back(mk("Operating_Systems", 540, 660, 11));
    Results r = runAll(in);

    REQUIRE(r.count.size() == 2);
    CHECK(sameCourse(r.count[0], in[0]));
    CHECK(sameCourse(r.count[1], in[1]));
    CHECK(totalEnrollments(r.count) == 8);

    REQUIRE(r.rooms.size() == 2);
    REQUIRE(r.rooms[0].size() == 2);
    REQUIRE(r.rooms[1].size() == 1);
    CHECK(r.rooms[0][0].id == "Algorithms");
    CHECK(r.rooms[0][1].id == "Databases");
    CHECK(r.rooms[1][0].id == "Operating_Systems");

    REQUIRE(r.enroll.size() == 1);
    CHECK(sameCourse(r.enroll[0], in[2]));
    CHECK(totalEnrollments(r.enroll) == 11);
}

TEST_CASE("empty input: all lists empty, 0 rooms, 0 enrollments") {
    std::vector<Course> in;
    Results r = runAll(in);
    CHECK(r.count.empty());
    CHECK(r.rooms.empty());
    CHECK(r.enroll.empty());
    CHECK(totalEnrollments(r.enroll) == 0);
    CHECK(optimalCountExhaustive(in) == 0);
    CHECK(minClassroomsExhaustive(in) == 0);
    CHECK(optimalEnrollmentsExhaustive(in) == 0);
}

TEST_CASE("ties sample: equal times and enrollments resolved by id") {
    std::vector<Course> in;
    in.push_back(mk("Databases", 540, 600, 5));
    in.push_back(mk("Algorithms", 540, 600, 5));
    in.push_back(mk("Operating_Systems", 600, 660, 2));
    Results r = runAll(in);

    CHECK(ids(r.count) == std::vector<std::string>{"Algorithms", "Operating_Systems"});
    CHECK(totalEnrollments(r.count) == 7);

    REQUIRE(r.rooms.size() == 2);
    CHECK(ids(r.rooms[0]) == std::vector<std::string>{"Algorithms", "Operating_Systems"});
    CHECK(ids(r.rooms[1]) == std::vector<std::string>{"Databases"});

    // Tie between Algorithms and Databases: the DP keeps the first course in
    // sort order (Algorithms) because Databases is excluded on a tie.
    CHECK(ids(r.enroll) == std::vector<std::string>{"Algorithms", "Operating_Systems"});
    CHECK(totalEnrollments(r.enroll) == 7);
}

// ===========================================================================
// Merge sort
// Bugs targeted: wrong tie-breaking, lost/duplicated records during merge,
// modified fields, wrong order chosen for ROOMS.
// ===========================================================================

TEST_CASE("mergeSort: finish, then start, then id") {
    std::vector<Course> v;
    v.push_back(mk("E", 10, 30, 1));
    v.push_back(mk("B", 5, 20, 2));
    v.push_back(mk("D", 10, 20, 3));
    v.push_back(mk("C", 10, 20, 4));
    v.push_back(mk("A", 0, 40, 5));
    std::vector<Course> orig(v);
    mergeSort(v);
    CHECK(ids(v) == std::vector<std::string>{"B", "C", "D", "E", "A"});
    CHECK(isPermutation(orig, v));
    CHECK(sortedByFinishOrder(v));
}

TEST_CASE("mergeSortByStart: start, then finish, then id") {
    std::vector<Course> v;
    v.push_back(mk("E", 10, 30, 1));
    v.push_back(mk("B", 5, 20, 2));
    v.push_back(mk("D", 10, 20, 3));
    v.push_back(mk("C", 10, 20, 4));
    v.push_back(mk("A", 0, 40, 5));
    std::vector<Course> orig(v);
    mergeSortByStart(v);
    CHECK(ids(v) == std::vector<std::string>{"A", "B", "C", "D", "E"});
    CHECK(isPermutation(orig, v));
    CHECK(sortedByStartOrder(v));
}

TEST_CASE("mergeSort: empty, single, reverse order, odd sizes") {
    std::vector<Course> empty;
    mergeSort(empty);
    CHECK(empty.empty());

    std::vector<Course> one(1, mk("Only", 1, 2, 3));
    mergeSort(one);
    REQUIRE(one.size() == 1);
    CHECK(sameCourse(one[0], mk("Only", 1, 2, 3)));

    for (int n = 2; n <= 17; ++n) {
        std::vector<Course> v;
        for (int i = n; i > 0; --i) v.push_back(mk("X" + std::to_string(i), i, i + 1, i));
        std::vector<Course> orig(v);
        mergeSort(v);
        CHECK(sortedByFinishOrder(v));
        CHECK(isPermutation(orig, v));
    }
}

TEST_CASE("mergeSort: random inputs keep all records and are sorted") {
    std::mt19937 rng(RANDOM_SEED);
    for (int iter = 0; iter < 300; ++iter) {
        std::vector<Course> v = randomCourses(rng, static_cast<std::size_t>(randIn(rng, 0, 60)), iter % 2 == 0);
        std::vector<Course> a(v), b(v);
        mergeSort(a);
        mergeSortByStart(b);
        CHECK(sortedByFinishOrder(a));
        CHECK(sortedByStartOrder(b));
        CHECK(isPermutation(v, a));
        CHECK(isPermutation(v, b));
    }
}

// ===========================================================================
// COUNT (greedy)
// Bugs targeted: using '>' instead of '>=' for touching courses, comparing to
// the wrong course, being affected by enrollments.
// ===========================================================================

TEST_CASE("COUNT: single course") {
    std::vector<Course> in(1, mk("Solo", 100, 200, 7));
    Results r = runAll(in);
    REQUIRE(r.count.size() == 1);
    CHECK(sameCourse(r.count[0], in[0]));
    REQUIRE(r.rooms.size() == 1);
    CHECK(ids(r.rooms[0]) == std::vector<std::string>{"Solo"});
    REQUIRE(r.enroll.size() == 1);
    CHECK(totalEnrollments(r.enroll) == 7);
}

TEST_CASE("COUNT: touching end points can share a room") {
    std::vector<Course> in;
    in.push_back(mk("C", 120, 180, 1));
    in.push_back(mk("A", 0, 60, 1));
    in.push_back(mk("B", 60, 120, 1));
    Results r = runAll(in);
    CHECK(ids(r.count) == std::vector<std::string>{"A", "B", "C"});
    REQUIRE(r.rooms.size() == 1);
    CHECK(ids(r.rooms[0]) == std::vector<std::string>{"A", "B", "C"});
    CHECK(ids(r.enroll) == std::vector<std::string>{"A", "B", "C"});
}

TEST_CASE("COUNT: all courses overlap -> one course, n rooms") {
    std::vector<Course> in;
    in.push_back(mk("A", 0, 100, 3));
    in.push_back(mk("B", 10, 90, 9));
    in.push_back(mk("C", 20, 80, 5));
    in.push_back(mk("D", 30, 70, 1));
    Results r = runAll(in);
    REQUIRE(r.count.size() == 1);
    CHECK(r.count[0].id == "D");  // earliest finish
    CHECK(r.rooms.size() == 4);
    REQUIRE(r.enroll.size() == 1);
    CHECK(r.enroll[0].id == "B");  // largest weight
}

TEST_CASE("COUNT: enrollments do not affect the choice") {
    std::vector<Course> in;
    in.push_back(mk("Big", 0, 100, 1000));
    in.push_back(mk("S1", 0, 50, 1));
    in.push_back(mk("S2", 50, 100, 1));
    Results r = runAll(in);
    CHECK(ids(r.count) == std::vector<std::string>{"S1", "S2"});
    CHECK(ids(r.enroll) == std::vector<std::string>{"Big"});
}

TEST_CASE("COUNT: counterexample to 'earliest start first' and 'shortest first'") {
    // Earliest start would pick Long only (1 course); greedy by finish picks 2.
    std::vector<Course> in;
    in.push_back(mk("Long", 0, 100, 1));
    in.push_back(mk("A", 10, 20, 1));
    in.push_back(mk("B", 30, 40, 1));
    std::vector<Course> s(in);
    mergeSort(s);
    CHECK(selectCourses(s).size() == 2);

    // Shortest first would pick Mid only (1 course); greedy by finish picks 2.
    std::vector<Course> in2;
    in2.push_back(mk("Left", 0, 50, 1));
    in2.push_back(mk("Mid", 45, 60, 1));
    in2.push_back(mk("Right", 55, 100, 1));
    std::vector<Course> s2(in2);
    mergeSort(s2);
    CHECK(ids(selectCourses(s2)) == std::vector<std::string>{"Left", "Right"});
}

// ===========================================================================
// ROOMS (greedy by start time)
// Bugs targeted: not reusing a freed room, opening rooms too early, wrong
// room choice on ties, empty rooms, courses lost or duplicated.
// ===========================================================================

TEST_CASE("ROOMS: reuse a freed room and open a new room when needed") {
    std::vector<Course> in;
    in.push_back(mk("A", 0, 60, 1));
    in.push_back(mk("B", 30, 90, 1));  // overlaps A -> new room 2
    in.push_back(mk("C", 60, 120, 1)); // room 1 is free at 60 -> reuse
    in.push_back(mk("D", 70, 80, 1));  // rooms 1,2 busy -> new room 3
    std::vector<std::vector<Course>> rooms = allocateClassrooms(in);
    REQUIRE(rooms.size() == 3);
    CHECK(ids(rooms[0]) == std::vector<std::string>{"A", "C"});
    CHECK(ids(rooms[1]) == std::vector<std::string>{"B"});
    CHECK(ids(rooms[2]) == std::vector<std::string>{"D"});
    CHECK(validRooms(rooms, in));
}

TEST_CASE("ROOMS: choose the free room with the earliest last finish") {
    std::vector<Course> in;
    in.push_back(mk("A", 500, 600, 1));  // room 1, free at 600
    in.push_back(mk("B", 520, 580, 1));  // room 2, free at 580
    in.push_back(mk("C", 600, 700, 1));  // both free; room 2 finishes earlier
    std::vector<std::vector<Course>> rooms = allocateClassrooms(in);
    REQUIRE(rooms.size() == 2);
    CHECK(ids(rooms[0]) == std::vector<std::string>{"A"});
    CHECK(ids(rooms[1]) == std::vector<std::string>{"B", "C"});
}

TEST_CASE("ROOMS: equal last finish -> smallest room number") {
    std::vector<Course> in;
    in.push_back(mk("B", 0, 60, 1));
    in.push_back(mk("A", 0, 60, 1));
    in.push_back(mk("C", 60, 90, 1));
    std::vector<std::vector<Course>> rooms = allocateClassrooms(in);
    REQUIRE(rooms.size() == 2);
    CHECK(ids(rooms[0]) == std::vector<std::string>{"A", "C"});
    CHECK(ids(rooms[1]) == std::vector<std::string>{"B"});
}

TEST_CASE("ROOMS: identical times with different ids, unsorted input not modified") {
    std::vector<Course> in;
    in.push_back(mk("Z", 10, 20, 1));
    in.push_back(mk("Y", 10, 20, 2));
    in.push_back(mk("X", 10, 20, 3));
    std::vector<Course> copy(in);
    std::vector<std::vector<Course>> rooms = allocateClassrooms(in);
    CHECK(sameList(in, copy));
    REQUIRE(rooms.size() == 3);
    CHECK(rooms[0][0].id == "X");
    CHECK(rooms[1][0].id == "Y");
    CHECK(rooms[2][0].id == "Z");
}

// ===========================================================================
// ENROLLMENTS (dynamic programming)
// Bugs targeted: wrong predecessor p(j), off-by-one in the table, wrong
// reconstruction, wrong tie rule, returning the value without the courses.
// ===========================================================================

TEST_CASE("p(j) critique: the predecessor is not always j-1") {
    // Sorted by finish: A(600), B(640), C(700). For C, the previous course B
    // overlaps it (640 > 610), but A is compatible (600 <= 610).
    // The wrong rule "p[j] = j-1 if compatible else -1" gives p[C] = -1;
    // the correct value is p[C] = 0 (A). Optimum is A + C = 9, while the wrong
    // rule would only reach max(B, A, C) = 5.
    std::vector<Course> in;
    in.push_back(mk("C", 610, 700, 4));
    in.push_back(mk("A", 540, 600, 5));
    in.push_back(mk("B", 560, 640, 3));
    std::vector<Course> s(in);
    mergeSort(s);
    REQUIRE(ids(s) == std::vector<std::string>{"A", "B", "C"});

    std::vector<int> p = computePredecessorsLinear(s);
    CHECK(p == std::vector<int>{-1, -1, 0});
    CHECK(computePredecessorsBinary(s) == p);

    std::vector<Course> chosen = selectCoursesDP(s);
    CHECK(ids(chosen) == std::vector<std::string>{"A", "C"});
    CHECK(totalEnrollments(chosen) == 9);
    CHECK(optimalEnrollmentsExhaustive(in) == 9);
}

TEST_CASE("p(j): no previous course, several candidates, equal finish times") {
    std::vector<Course> s;
    s.push_back(mk("A", 0, 10, 1));
    s.push_back(mk("B", 0, 10, 1));
    s.push_back(mk("C", 5, 20, 1));
    s.push_back(mk("D", 10, 30, 1));  // A and B both end at 10 -> last one: B
    s.push_back(mk("E", 30, 40, 1));  // touches D
    mergeSort(s);
    std::vector<int> p = computePredecessorsLinear(s);
    CHECK(p == std::vector<int>{-1, -1, -1, 1, 3});
    CHECK(computePredecessorsBinary(s) == p);
}

TEST_CASE("ENROLLMENTS: gap between max count and max enrollments") {
    std::vector<Course> in;
    in.push_back(mk("A", 0, 30, 2));
    in.push_back(mk("B", 30, 60, 2));
    in.push_back(mk("C", 60, 90, 2));
    in.push_back(mk("Heavy", 20, 70, 10));
    Results r = runAll(in);
    CHECK(r.count.size() == 3);
    CHECK(totalEnrollments(r.count) == 6);
    CHECK(ids(r.enroll) == std::vector<std::string>{"Heavy"});
    CHECK(totalEnrollments(r.enroll) == 10);
}

TEST_CASE("ENROLLMENTS: on a tie the current course is not included") {
    // Sorted: X(0-10,5), Z(0-20,10), Y(10-20,5). M = 5, 10, 10.
    // At Y: take = 5 + M[X] = 10 == skip = 10 -> Y is not included -> {Z}.
    std::vector<Course> in;
    in.push_back(mk("X", 0, 10, 5));
    in.push_back(mk("Y", 10, 20, 5));
    in.push_back(mk("Z", 0, 20, 10));
    std::vector<Course> s(in);
    mergeSort(s);
    std::vector<Course> chosen = selectCoursesDP(s);
    CHECK(ids(chosen) == std::vector<std::string>{"Z"});
    CHECK(totalEnrollments(chosen) == 10);
    CHECK(sameList(selectCoursesDPBinary(s), chosen));
}

TEST_CASE("ENROLLMENTS: input vector is not modified") {
    std::vector<Course> in;
    in.push_back(mk("A", 0, 30, 2));
    in.push_back(mk("B", 10, 40, 5));
    in.push_back(mk("C", 30, 60, 4));
    mergeSort(in);
    std::vector<Course> copy(in);
    selectCourses(in);
    selectCoursesDP(in);
    selectCoursesDPBinary(in);
    CHECK(sameList(in, copy));
}

TEST_CASE("ENROLLMENTS: large values use long long") {
    std::vector<Course> in;
    in.push_back(mk("A", 0, 10, 3000000000LL));
    in.push_back(mk("B", 10, 20, 3000000000LL));
    Results r = runAll(in);
    CHECK(totalEnrollments(r.enroll) == 6000000000LL);
}

// ===========================================================================
// Exhaustive functions on hand-made inputs
// ===========================================================================

TEST_CASE("exhaustive functions: known small cases") {
    std::vector<Course> in;
    in.push_back(mk("Algorithms", 540, 600, 4));
    in.push_back(mk("Databases", 600, 660, 4));
    in.push_back(mk("Operating_Systems", 540, 660, 11));
    CHECK(optimalCountExhaustive(in) == 2);
    CHECK(minClassroomsExhaustive(in) == 2);
    CHECK(optimalEnrollmentsExhaustive(in) == 11);

    std::vector<Course> allOverlap;
    for (int i = 0; i < 5; ++i) allOverlap.push_back(mk("O" + std::to_string(i), i, 100, 1));
    CHECK(optimalCountExhaustive(allOverlap) == 1);
    CHECK(minClassroomsExhaustive(allOverlap) == 5);

    std::vector<Course> chain;
    for (int i = 0; i < 5; ++i) chain.push_back(mk("K" + std::to_string(i), 10 * i, 10 * i + 10, 1));
    CHECK(optimalCountExhaustive(chain) == 5);
    CHECK(minClassroomsExhaustive(chain) == 1);
    CHECK(optimalEnrollmentsExhaustive(chain) == 5);
}

// ===========================================================================
// Random inputs with up to 5 courses: compare with the exhaustive solutions
// ===========================================================================

TEST_CASE("random n<=5: all three results match the exhaustive optimum") {
    std::mt19937 rng(RANDOM_SEED);
    const int ITERATIONS = 3000;
    for (int iter = 0; iter < ITERATIONS; ++iter) {
        std::size_t n = static_cast<std::size_t>(randIn(rng, 0, 5));
        std::vector<Course> in = randomCourses(rng, n, iter % 2 == 0);
        std::vector<Course> copy(in);
        Results r = runAll(in);
        CAPTURE(iter);

        // COUNT
        CHECK(validSingleRoom(r.count, in));
        CHECK(r.count.size() == optimalCountExhaustive(in));

        // ROOMS
        CHECK(validRooms(r.rooms, in));
        CHECK(r.rooms.size() == minClassroomsExhaustive(in));
        CHECK(r.rooms.size() == maxSimultaneous(in));

        // ENROLLMENTS (linear and binary predecessor search)
        std::vector<Course> s(in);
        mergeSort(s);
        std::vector<Course> enrollBinary = selectCoursesDPBinary(s);
        CHECK(validSingleRoom(r.enroll, in));
        CHECK(totalEnrollments(r.enroll) == optimalEnrollmentsExhaustive(in));
        CHECK(computePredecessorsLinear(s) == computePredecessorsBinary(s));
        CHECK(sameList(r.enroll, enrollBinary));
        CHECK(totalEnrollments(enrollBinary) == optimalEnrollmentsExhaustive(in));

        // The original input is never modified.
        CHECK(sameList(in, copy));
    }
}

// ===========================================================================
// Random inputs with more than 5 courses: validity only (no exhaustive)
// ===========================================================================

TEST_CASE("random n>5: valid results, rooms equal max overlap, DP versions agree") {
    std::mt19937 rng(RANDOM_SEED + 1);
    const int ITERATIONS = 500;
    for (int iter = 0; iter < ITERATIONS; ++iter) {
        std::size_t n = static_cast<std::size_t>(randIn(rng, 6, 80));
        std::vector<Course> in = randomCourses(rng, n, iter % 2 == 0);
        Results r = runAll(in);
        CAPTURE(iter);

        CHECK(validSingleRoom(r.count, in));
        CHECK(validRooms(r.rooms, in));
        CHECK(r.rooms.size() == maxSimultaneous(in));
        CHECK(validSingleRoom(r.enroll, in));

        // The DP maximises enrollments over all valid selections, so it is at
        // least the total of the COUNT selection; COUNT maximises the size.
        CHECK(totalEnrollments(r.enroll) >= totalEnrollments(r.count));
        CHECK(r.count.size() >= r.enroll.size());

        std::vector<Course> s(in);
        mergeSort(s);
        CHECK(computePredecessorsLinear(s) == computePredecessorsBinary(s));
        CHECK(sameList(r.enroll, selectCoursesDPBinary(s)));
    }
}
