#ifndef ALGORITHMS_H
#define ALGORITHMS_H

#include <string>
#include <vector>
#include <cstddef>

#include "Course.h"

// ---------------------------------------------------------------------------
// Required functions (signatures as given in the assignment)
// ---------------------------------------------------------------------------

// Merge sort by (finish, start, id) ascending. Only reorders the records.
void mergeSort(std::vector<Course>& courses);

// COUNT: greedy maximum number of non-overlapping courses in one classroom.
// Input must be sorted by mergeSort (finish order). Returns the chosen records.
std::vector<Course> selectCourses(
    const std::vector<Course>& sortedCourses);

// ENROLLMENTS: dynamic programming maximum total enrollments in one classroom.
// Input must be sorted by mergeSort (finish order). Predecessors are found by
// a backward linear scan (O(n^2) total). Returns the chosen records.
std::vector<Course> selectCoursesDP(
    const std::vector<Course>& sortedCourses);

// Exhaustive check (testing only, at most 5 courses, any order):
// maximum number of pairwise non-overlapping courses.
std::size_t optimalCountExhaustive(
    const std::vector<Course>& courses);

// ROOMS: assigns every course to a classroom using the minimum number of
// classrooms. Input in any order; it is not modified. Each inner vector is one
// classroom (room 1 first) with its courses in the order they take place.
std::vector<std::vector<Course>> allocateClassrooms(
    const std::vector<Course>& courses);

// Exhaustive check (testing only, at most 5 courses, any order):
// minimum number of classrooms over all partitions of the courses.
std::size_t minClassroomsExhaustive(
    const std::vector<Course>& courses);

// Exhaustive check (testing only, at most 5 courses, any order):
// maximum total enrollments of a pairwise non-overlapping subset.
long long optimalEnrollmentsExhaustive(
    const std::vector<Course>& courses);

// ---------------------------------------------------------------------------
// Optional extension: same as selectCoursesDP, but predecessors are found by
// binary search (O(n log n) total including the sort). The DP table and the
// reconstruction are shared with selectCoursesDP.
// ---------------------------------------------------------------------------
std::vector<Course> selectCoursesDPBinary(
    const std::vector<Course>& sortedCourses);

// ---------------------------------------------------------------------------
// Helper functions
// ---------------------------------------------------------------------------

// Merge sort by (start, finish, id) ascending. Used by allocateClassrooms.
void mergeSortByStart(std::vector<Course>& courses);

// True if the two courses overlap in time. Touching end points
// (a.finish == b.start) do NOT overlap.
bool coursesOverlap(const Course& a, const Course& b);

// p[j] = largest index i < j with sorted[i].finish <= sorted[j].start,
// or -1 if no such course exists. Input must be sorted by finish order.
// Linear version: backward scan from j-1.
std::vector<int> computePredecessorsLinear(
    const std::vector<Course>& sortedCourses);

// Same result as computePredecessorsLinear, using binary search.
std::vector<int> computePredecessorsBinary(
    const std::vector<Course>& sortedCourses);

// Sum of enrollments of a list of courses.
long long totalEnrollments(const std::vector<Course>& courses);

#endif // ALGORITHMS_H
