#ifndef FACULTY_H
#define FACULTY_H

#include <string>
#include <string_view>
#include <map>
#include <memory>
#include <ranges>
#include "teacher.h"
#include "course.h"
#include "../Exceptions/exceptions.h"

class Faculty {
private:
    std::string name;
    // std::map keyed by the unique ID. Searching/sorting by name, department or hours is
    // NOT done on these containers: the analytics service copies the data into vectors of
    // result structs and sorts/filters those. The map serves the ID-based operations:
    // the uniqueness check on create, getTeacher/getCourse (assign teacher, add activity,
    // open/remove course) and link validation while loading a file - O(log n) instead of
    // a linear scan, with the uniqueness of the key enforced by the container itself.
    // Iteration is in ascending ID order, so menus, saved files and reports are
    // deterministic; unique_ptr keeps object addresses stable for the raw Teacher* links.
    std::map<int, std::unique_ptr<Teacher>> allTeachers;
    std::map<int, std::unique_ptr<Course>> allCourses;

public:
    explicit Faculty(std::string_view facultyName);

    const std::string& getName() const noexcept { return name; }
    // Read-only views over the stored objects (the map keys are an internal detail).
    auto getTeachers() const noexcept { return std::views::values(allTeachers); }
    auto getCourses() const noexcept { return std::views::values(allCourses); }

    Teacher* createTeacher(int id, std::string_view first, std::string_view last, std::string_view middle, std::string_view dept);
    Course* createCourse(int id, std::string_view title);

    void removeTeacher(int teacherId);
    void removeCourse(int courseId);

    Teacher* findTeacher(int teacherId) const;
    Course* findCourse(int courseId) const;

    Teacher* getTeacher(int teacherId) const;
    Course* getCourse(int courseId) const;
};

#endif
