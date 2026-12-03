#ifndef FACULTY_H
#define FACULTY_H

#include <string>
#include <string_view>
#include <memory>
#include <vector>
#include "teacher.h"
#include "course.h"
#include "../Exceptions/exceptions.h"

class Faculty {
private:
    std::string name;
    std::vector<std::unique_ptr<Teacher>> allTeachers;
    std::vector<std::unique_ptr<Course>> allCourses;

public:
    explicit Faculty(std::string_view facultyName);

    const std::string& getName() const noexcept { return name; }
    const std::vector<std::unique_ptr<Teacher>>& getTeachers() const noexcept { return allTeachers; }
    const std::vector<std::unique_ptr<Course>>& getCourses() const noexcept { return allCourses; }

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
