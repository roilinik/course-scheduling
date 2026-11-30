#ifndef COURSE_H
#define COURSE_H

#include <string>

// A single course meeting on a given day.
// Times are minutes from the start of the day (e.g. 09:00 -> 540).
struct Course {
    std::string id;          // unique English name, no spaces (e.g. Operating_Systems)
    int start;               // start time in minutes
    int finish;              // finish time in minutes (start < finish)
    long long enrollments;   // positive number of enrolled students (weight)
};

#endif // COURSE_H
