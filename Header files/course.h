#ifndef COURSE_H
#define COURSE_H

#include <string>
#include <string_view>
#include <memory>
#include <vector>
#include <list>
#include <cstddef>
#include <span>
#include <iostream>
#include <format>
#include "courseActivity.h"
#include "../Exceptions/exceptions.h"

class Teacher;

class Course {
public:
    static constexpr std::size_t MAX_TEACHERS_PER_COURSE = 5;

private:
    int id{0};
    std::string title;
    // vector: at most MAX_TEACHERS_PER_COURSE (5) non-owning links; the order of assignment
    // is kept and contiguous storage is the cheapest option for such a tiny sequence.
    std::vector<Teacher*> teachers;
    // list: activities are only traversed sequentially and are removed in bulk by type from
    // arbitrary positions (erase_if); nodes are never moved or reallocated, so removal
    // does not invalidate or shift the remaining owned activities.
    std::list<std::unique_ptr<CourseActivity>> activities;

public:
    Course() = default;
    Course(int courseId, std::string_view courseTitle);
    Course(Course&&) noexcept = default;
    Course& operator=(Course&&) noexcept = default;
    Course(const Course&) = delete;
    Course& operator=(const Course&) = delete;

    int getId() const noexcept { return id; }
    const std::string& getTitle() const noexcept { return title; }
    std::span<const Teacher* const> getTeachers() const noexcept { return teachers; }
    const std::list<std::unique_ptr<CourseActivity>>& getActivities() const noexcept { return activities; }

    bool operator==(const Course& other) const noexcept {
        return id == other.id;
    }

    friend std::ostream& operator<<(std::ostream& os, const Course& course) {
        os << std::format("Course [ID: {}] {}", course.id, course.title);
        return os;
    }

    Course& operator+=(Teacher* teacher);
    Course& operator-=(Teacher* teacher);
    Course& operator-=(int teacherId);

    void detachTeacherIfAssigned(int teacherId) noexcept;
    bool isTeacherAssignedToAnyActivity(int teacherId) const noexcept;

    void addActivity(std::unique_ptr<CourseActivity> activity);
    std::size_t removeActivitiesByType(ActivityType type);
    CourseActivity* findFirstActivity(ActivityType type) const;

    void printFullCourseInfo() const;
};

#endif
