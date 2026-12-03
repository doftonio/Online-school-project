#include "../Header files/course.h"
#include "../Header files/teacher.h"
#include "../Header files/fieldRules.h"
#include <algorithm>
#include <iostream>
#include <format>

Course::Course(int courseId, std::string_view courseTitle)
    : id(courseId), title(courseTitle) {
    if (courseId <= 0) {
        throw InvalidInputDataException(std::format("Course ID must be positive: provided {}", courseId));
    }
    if (courseTitle.empty()) {
        throw InvalidInputDataException("Course title cannot be empty.");
    }
    requireStorableText(courseTitle, "Course title");
}

Course& Course::operator+=(Teacher* teacher) {
    if (!teacher) {
        throw InvalidInputDataException(std::format(R"(Cannot assign null teacher pointer to course "{}".)", title));
    }

    if (teachers.size() >= MAX_TEACHERS_PER_COURSE) {
        throw CapacityExceededException(std::format(
            R"(Capacity limit reached: Maximum {} teachers allowed for course "{}".)",
            MAX_TEACHERS_PER_COURSE, title));
    }

    if (std::ranges::find(teachers, teacher) != teachers.end()) {
        throw DuplicateEntityException(std::format(
            R"(Teacher [ID: {}] is already assigned to course "{}".)",
            teacher->getId(), title));
    }

    teachers.push_back(teacher);
    return *this;
}

Course& Course::operator-=(Teacher* teacher) {
    if (!teacher) {
        throw InvalidInputDataException(std::format(R"(Cannot remove null teacher pointer from course "{}".)", title));
    }
    if (std::erase(teachers, teacher) == 0) {
        throw EntityNotFoundException(std::format(
            R"(Teacher [ID: {}] is not assigned to course "{}".)",
            teacher->getId(), title));
    }
    return *this;
}

Course& Course::operator-=(int teacherId) {
    if (teacherId <= 0) {
        throw InvalidInputDataException(std::format("Teacher ID must be positive: provided {}", teacherId));
    }
    if (const auto erasedCount = std::erase_if(teachers, [teacherId](const Teacher* t) {
            return t && t->getId() == teacherId;
        });
        erasedCount == 0) {
        throw EntityNotFoundException(std::format(
            R"(Teacher with ID {} is not assigned to course "{}".)",
            teacherId, title));
    }
    return *this;
}

void Course::detachTeacherIfAssigned(int teacherId) noexcept {
    std::erase_if(teachers, [teacherId](const Teacher* t) {
        return t && t->getId() == teacherId;
    });
}

bool Course::isTeacherAssignedToAnyActivity(int teacherId) const noexcept {
    return std::ranges::any_of(activities, [teacherId](const std::unique_ptr<CourseActivity>& act) {
        return act && act->getTeacher() && act->getTeacher()->getId() == teacherId;
    });
}

void Course::addActivity(std::unique_ptr<CourseActivity> activity) {
    if (!activity) {
        throw InvalidInputDataException(std::format(R"(Cannot add null activity to course "{}".)", title));
    }
    activities.push_back(std::move(activity));
}

std::size_t Course::removeActivitiesByType(ActivityType type) {
    return std::erase_if(activities, [type](const std::unique_ptr<CourseActivity>& act) {
        return act && act->getType() == type;
    });
}

CourseActivity* Course::findFirstActivity(ActivityType type) const {
    const auto it = std::ranges::find_if(activities, [type](const std::unique_ptr<CourseActivity>& act) {
        return act && act->getType() == type;
    });
    return it != activities.end() ? it->get() : nullptr;
}

void Course::printFullCourseInfo() const {
    std::cout << "\nCourse: " << title << " (ID: " << id << ")\nTeachers:\n";
    for (const auto* t : teachers) {
        if (t) {
            std::cout << "  - " << t->getFullName() << " (" << t->getDepartment() << ")\n";
        }
    }
    std::cout << "Course Activities:\n";
    for (const auto& act : activities) {
        if (act) {
            act->printDetails();
        }
    }
}
