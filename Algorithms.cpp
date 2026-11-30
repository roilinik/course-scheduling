#include "Algorithms.h"

#include <cstddef>
#include <string>
#include <vector>

// ===========================================================================
// Comparators
// ===========================================================================

namespace {

// Order for COUNT and ENROLLMENTS: finish, then start, then id (ascending).
bool lessByFinish(const Course& a, const Course& b) {
    if (a.finish != b.finish) return a.finish < b.finish;
    if (a.start != b.start) return a.start < b.start;
    return a.id < b.id;
}

// Order for ROOMS: start, then finish, then id (ascending).
bool lessByStart(const Course& a, const Course& b) {
    if (a.start != b.start) return a.start < b.start;
    if (a.finish != b.finish) return a.finish < b.finish;
    return a.id < b.id;
}

typedef bool (*CourseLess)(const Course&, const Course&);

// ===========================================================================
// Merge sort (shared implementation for both orders)
// ===========================================================================

// Merges the sorted ranges [left, mid) and [mid, right) of `courses`
// using `buffer` as temporary storage.
void merge(std::vector<Course>& courses, std::vector<Course>& buffer,
           std::size_t left, std::size_t mid, std::size_t right,
           CourseLess less) {
    std::size_t i = left;
    std::size_t j = mid;
    std::size_t k = left;
    while (i < mid && j < right) {
        // Take from the right half only if it is strictly smaller,
        // so equal elements keep their relative order (stable).
        if (less(courses[j], courses[i])) {
            buffer[k++] = courses[j++];
        } else {
            buffer[k++] = courses[i++];
        }
    }
    while (i < mid) buffer[k++] = courses[i++];
    while (j < right) buffer[k++] = courses[j++];
    for (std::size_t t = left; t < right; ++t) {
        courses[t] = buffer[t];
    }
}

// Recursively sorts the range [left, right).
void mergeSortRange(std::vector<Course>& courses, std::vector<Course>& buffer,
                    std::size_t left, std::size_t right, CourseLess less) {
    if (right - left <= 1) return;  // base case: 0 or 1 element is sorted
    std::size_t mid = left + (right - left) / 2;
    mergeSortRange(courses, buffer, left, mid, less);
    mergeSortRange(courses, buffer, mid, right, less);
    merge(courses, buffer, left, mid, right, less);
}

void mergeSortWith(std::vector<Course>& courses, CourseLess less) {
    if (courses.size() <= 1) return;
    std::vector<Course> buffer(courses.size());
    mergeSortRange(courses, buffer, 0, courses.size(), less);
}

// ===========================================================================
// Weighted interval scheduling: shared DP table + reconstruction
// ===========================================================================

// sortedCourses is in finish order, p holds the predecessor of each course
// (-1 if none). Table M has n+1 cells: M[0] = 0 and M[j] is the maximum total
// enrollments using only the first j courses (indices 0..j-1):
//   M[j] = max( M[j-1], w(j-1) + M[p[j-1] + 1] ).
// Reconstruction: a course is included only if including it is STRICTLY
// better than skipping it (on a tie the course is not included).
std::vector<Course> solveWeightedDP(const std::vector<Course>& sortedCourses,
                                    const std::vector<int>& p) {
    const std::size_t n = sortedCourses.size();
    std::vector<long long> M(n + 1, 0);
    for (std::size_t j = 1; j <= n; ++j) {
        const Course& c = sortedCourses[j - 1];
        long long skip = M[j - 1];
        long long take = c.enrollments + M[static_cast<std::size_t>(p[j - 1] + 1)];
        M[j] = (take > skip) ? take : skip;
    }

    std::vector<Course> chosenReversed;
    std::size_t j = n;
    while (j > 0) {
        const Course& c = sortedCourses[j - 1];
        long long take = c.enrollments + M[static_cast<std::size_t>(p[j - 1] + 1)];
        if (take > M[j - 1]) {
            chosenReversed.push_back(c);
            j = static_cast<std::size_t>(p[j - 1] + 1);
        } else {
            --j;
        }
    }

    std::vector<Course> chosen;
    chosen.reserve(chosenReversed.size());
    for (std::size_t i = chosenReversed.size(); i > 0; --i) {
        chosen.push_back(chosenReversed[i - 1]);
    }
    return chosen;
}

}  // namespace

// ===========================================================================
// Public helpers
// ===========================================================================

void mergeSort(std::vector<Course>& courses) {
    mergeSortWith(courses, lessByFinish);
}

void mergeSortByStart(std::vector<Course>& courses) {
    mergeSortWith(courses, lessByStart);
}

bool coursesOverlap(const Course& a, const Course& b) {
    return a.start < b.finish && b.start < a.finish;
}

long long totalEnrollments(const std::vector<Course>& courses) {
    long long sum = 0;
    for (std::size_t i = 0; i < courses.size(); ++i) {
        sum += courses[i].enrollments;
    }
    return sum;
}

std::vector<int> computePredecessorsLinear(
    const std::vector<Course>& sortedCourses) {
    const std::size_t n = sortedCourses.size();
    std::vector<int> p(n, -1);
    for (std::size_t j = 0; j < n; ++j) {
        // Scan backwards; the first compatible course found is the last one,
        // because the list is sorted by finish time.
        for (std::size_t i = j; i > 0; --i) {
            if (sortedCourses[i - 1].finish <= sortedCourses[j].start) {
                p[j] = static_cast<int>(i - 1);
                break;
            }
        }
    }
    return p;
}

std::vector<int> computePredecessorsBinary(
    const std::vector<Course>& sortedCourses) {
    const std::size_t n = sortedCourses.size();
    std::vector<int> p(n, -1);
    for (std::size_t j = 0; j < n; ++j) {
        // Finish times are non-decreasing, so the predicate
        // "finish[i] <= start[j]" is true on a prefix of [0, j).
        // Find the first index in [0, j) where it is false.
        std::size_t lo = 0;
        std::size_t hi = j;
        while (lo < hi) {
            std::size_t mid = lo + (hi - lo) / 2;
            if (sortedCourses[mid].finish <= sortedCourses[j].start) {
                lo = mid + 1;
            } else {
                hi = mid;
            }
        }
        p[j] = static_cast<int>(lo) - 1;
    }
    return p;
}

// ===========================================================================
// COUNT: greedy by earliest finish time
// ===========================================================================

std::vector<Course> selectCourses(const std::vector<Course>& sortedCourses) {
    std::vector<Course> chosen;
    bool hasLast = false;
    int lastFinish = 0;
    for (std::size_t i = 0; i < sortedCourses.size(); ++i) {
        const Course& c = sortedCourses[i];
        if (!hasLast || c.start >= lastFinish) {
            chosen.push_back(c);
            lastFinish = c.finish;
            hasLast = true;
        }
    }
    return chosen;
}

// ===========================================================================
// ENROLLMENTS: dynamic programming
// ===========================================================================

std::vector<Course> selectCoursesDP(const std::vector<Course>& sortedCourses) {
    return solveWeightedDP(sortedCourses,
                           computePredecessorsLinear(sortedCourses));
}

std::vector<Course> selectCoursesDPBinary(
    const std::vector<Course>& sortedCourses) {
    return solveWeightedDP(sortedCourses,
                           computePredecessorsBinary(sortedCourses));
}

// ===========================================================================
// ROOMS: greedy by start time, simple scan over open classrooms
// ===========================================================================

std::vector<std::vector<Course>> allocateClassrooms(
    const std::vector<Course>& courses) {
    std::vector<Course> sorted(courses);
    mergeSortByStart(sorted);

    std::vector<std::vector<Course>> rooms;
    std::vector<int> lastFinish;  // lastFinish[r] = finish of last course in room r

    for (std::size_t i = 0; i < sorted.size(); ++i) {
        const Course& c = sorted[i];
        // Among the rooms that are free by c.start, pick the one with the
        // earliest last finish time; on a tie, the smallest room number
        // (strict '<' while scanning in increasing room order).
        bool found = false;
        std::size_t best = 0;
        for (std::size_t r = 0; r < rooms.size(); ++r) {
            if (lastFinish[r] <= c.start) {
                if (!found || lastFinish[r] < lastFinish[best]) {
                    best = r;
                    found = true;
                }
            }
        }
        if (found) {
            rooms[best].push_back(c);
            lastFinish[best] = c.finish;
        } else {
            rooms.push_back(std::vector<Course>(1, c));
            lastFinish.push_back(c.finish);
        }
    }
    return rooms;
}

// ===========================================================================
// Exhaustive checks (testing only, at most 5 courses)
// ===========================================================================

namespace {

// True if the subset given by `mask` contains no overlapping pair.
bool subsetIsCompatible(const std::vector<Course>& courses, unsigned mask) {
    const std::size_t n = courses.size();
    for (std::size_t a = 0; a < n; ++a) {
        if (!(mask & (1u << a))) continue;
        for (std::size_t b = a + 1; b < n; ++b) {
            if (!(mask & (1u << b))) continue;
            if (coursesOverlap(courses[a], courses[b])) return false;
        }
    }
    return true;
}

// Enumerates all partitions of the courses into classrooms as restricted
// growth strings: course i goes to an existing room 0..roomsUsed-1 or opens
// room roomsUsed. This skips partitions that differ only by room numbers.
// Each complete partition is validated (no overlap inside any room).
void enumeratePartitions(const std::vector<Course>& courses,
                         std::vector<std::size_t>& roomOf, std::size_t i,
                         std::size_t roomsUsed, std::size_t& best) {
    const std::size_t n = courses.size();
    if (i == n) {
        for (std::size_t a = 0; a < n; ++a) {
            for (std::size_t b = a + 1; b < n; ++b) {
                if (roomOf[a] == roomOf[b] &&
                    coursesOverlap(courses[a], courses[b])) {
                    return;  // invalid partition
                }
            }
        }
        if (roomsUsed < best) best = roomsUsed;
        return;
    }
    for (std::size_t r = 0; r <= roomsUsed; ++r) {
        roomOf[i] = r;
        enumeratePartitions(courses, roomOf, i + 1,
                            (r == roomsUsed) ? roomsUsed + 1 : roomsUsed, best);
    }
}

}  // namespace

std::size_t optimalCountExhaustive(const std::vector<Course>& courses) {
    const std::size_t n = courses.size();
    std::size_t best = 0;
    for (unsigned mask = 0; mask < (1u << n); ++mask) {
        if (!subsetIsCompatible(courses, mask)) continue;
        std::size_t count = 0;
        for (std::size_t a = 0; a < n; ++a) {
            if (mask & (1u << a)) ++count;
        }
        if (count > best) best = count;
    }
    return best;
}

long long optimalEnrollmentsExhaustive(const std::vector<Course>& courses) {
    const std::size_t n = courses.size();
    long long best = 0;
    for (unsigned mask = 0; mask < (1u << n); ++mask) {
        if (!subsetIsCompatible(courses, mask)) continue;
        long long sum = 0;
        for (std::size_t a = 0; a < n; ++a) {
            if (mask & (1u << a)) sum += courses[a].enrollments;
        }
        if (sum > best) best = sum;
    }
    return best;
}

std::size_t minClassroomsExhaustive(const std::vector<Course>& courses) {
    const std::size_t n = courses.size();
    if (n == 0) return 0;
    std::vector<std::size_t> roomOf(n, 0);
    std::size_t best = n;  // one room per course is always valid
    enumeratePartitions(courses, roomOf, 0, 0, best);
    return best;
}
