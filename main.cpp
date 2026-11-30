#include <cstddef>
#include <iostream>
#include <vector>

#include "Algorithms.h"

namespace {

void printCourse(const Course& c) {
    std::cout << c.id << ' ' << c.start << ' ' << c.finish << ' '
              << c.enrollments << '\n';
}

// Prints a single-classroom selection: "<count> <total>" and then the courses.
void printSelection(const char* title, const std::vector<Course>& chosen) {
    std::cout << title << '\n';
    std::cout << chosen.size() << ' ' << totalEnrollments(chosen) << '\n';
    for (std::size_t i = 0; i < chosen.size(); ++i) {
        printCourse(chosen[i]);
    }
}

void printRooms(const std::vector<std::vector<Course>>& rooms) {
    std::cout << "ROOMS" << '\n';
    std::cout << rooms.size() << '\n';
    for (std::size_t r = 0; r < rooms.size(); ++r) {
        for (std::size_t i = 0; i < rooms[r].size(); ++i) {
            std::cout << (r + 1) << ' ';
            printCourse(rooms[r][i]);
        }
    }
}

}  // namespace

int main() {
    std::ios::sync_with_stdio(false);

    std::size_t n = 0;
    if (!(std::cin >> n)) {
        n = 0;
    }

    // Original input list (kept unchanged).
    std::vector<Course> original;
    original.reserve(n);
    for (std::size_t i = 0; i < n; ++i) {
        Course c;
        std::cin >> c.id >> c.start >> c.finish >> c.enrollments;
        original.push_back(c);
    }

    // COUNT and ENROLLMENTS work on a copy sorted by finish time.
    std::vector<Course> byFinish(original);
    mergeSort(byFinish);
    std::vector<Course> countResult = selectCourses(byFinish);
    std::vector<Course> enrollResult = selectCoursesDP(byFinish);

    // ROOMS receives the original list and sorts its own copy by start time.
    std::vector<std::vector<Course>> roomsResult = allocateClassrooms(original);

    printSelection("COUNT", countResult);
    printRooms(roomsResult);
    printSelection("ENROLLMENTS", enrollResult);
    return 0;
}
