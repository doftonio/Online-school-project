#include "../Header files/faculty.h"
#include "../Header files/fieldRules.h"
#include <algorithm>
#include <format>

Faculty::Faculty(std::string_view facultyName) : name(facultyName) {
    if (facultyName.empty()) {
        throw InvalidInputDataException("Faculty name cannot be empty.");
    }
    requireStorableText(facultyName, "Faculty name");
}

Teacher* Faculty::createTeacher(int id, std::string_view first, std::string_view last, std::string_view middle, std::string_view dept) {
    if (id <= 0) {
        throw InvalidInputDataException(std::format("Teacher ID must be positive: provided {}", id));
    }
    if (findTeacher(id) != nullptr) {
        throw DuplicateEntityException(std::format(R"(Teacher with ID {} already exists in faculty "{}".)", id, name));
    }
    auto teacher = std::make_unique<Teacher>(id, first, last, middle, dept);
    Teacher* raw = teacher.get();
    allTeachers.push_back(std::move(teacher));
    return raw;
}

Course* Faculty::createCourse(int id, std::string_view title) {
    if (id <= 0) {
        throw InvalidInputDataException(std::format("Course ID must be positive: provided {}", id));
    }
    if (findCourse(id) != nullptr) {
        throw DuplicateEntityException(std::format(R"(Course with ID {} already exists in faculty "{}".)", id, name));
    }
    auto course = std::make_unique<Course>(id, title);
    Course* raw = course.get();
    allCourses.push_back(std::move(course));
    return raw;
}

void Faculty::removeTeacher(int teacherId) {
    if (teacherId <= 0) {
        throw InvalidInputDataException(std::format("Teacher ID must be positive: provided {}", teacherId));
    }
    if (findTeacher(teacherId) == nullptr) {
        throw EntityNotFoundException(std::format(R"(Teacher with ID {} was not found in faculty "{}".)", teacherId, name));
    }

    const bool leadsActivities = std::ranges::any_of(allCourses, [teacherId](const std::unique_ptr<Course>& c) {
        return c && c->isTeacherAssignedToAnyActivity(teacherId);
    });
    if (leadsActivities) {
        throw InvalidInputDataException(std::format(
            "Cannot remove teacher [ID: {}] while they are assigned to active course activities.", teacherId));
    }

    for (auto& c : allCourses) {
        if (c) {
            c->detachTeacherIfAssigned(teacherId);
        }
    }

    std::erase_if(allTeachers, [teacherId](const std::unique_ptr<Teacher>& t) {
        return t && t->getId() == teacherId;
    });
}

void Faculty::removeCourse(int courseId) {
    if (courseId <= 0) {
        throw InvalidInputDataException(std::format("Course ID must be positive: provided {}", courseId));
    }
    const auto erasedCount = std::erase_if(allCourses, [courseId](const std::unique_ptr<Course>& c) {
        return c && c->getId() == courseId;
    });
    if (erasedCount == 0) {
        throw EntityNotFoundException(std::format(R"(Course with ID {} was not found in faculty "{}".)", courseId, name));
    }
}

Teacher* Faculty::findTeacher(int teacherId) const {
    if (teacherId <= 0) {
        return nullptr;
    }
    const auto it = std::ranges::find_if(allTeachers, [teacherId](const std::unique_ptr<Teacher>& t) {
        return t && t->getId() == teacherId;
    });
    return it != allTeachers.end() ? it->get() : nullptr;
}

Course* Faculty::findCourse(int courseId) const {
    if (courseId <= 0) {
        return nullptr;
    }
    const auto it = std::ranges::find_if(allCourses, [courseId](const std::unique_ptr<Course>& c) {
        return c && c->getId() == courseId;
    });
    return it != allCourses.end() ? it->get() : nullptr;
}

Teacher* Faculty::getTeacher(int teacherId) const {
    Teacher* t = findTeacher(teacherId);
    if (!t) {
        throw EntityNotFoundException(std::format(R"(Teacher with ID {} was not found in faculty "{}".)", teacherId, name));
    }
    return t;
}

Course* Faculty::getCourse(int courseId) const {
    Course* c = findCourse(courseId);
    if (!c) {
        throw EntityNotFoundException(std::format(R"(Course with ID {} was not found in faculty "{}".)", courseId, name));
    }
    return c;
}
