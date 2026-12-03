#include "../Header files/menu.h"
#include "../Header files/faculty.h"
#include "../Header files/course.h"
#include "../Header files/teacher.h"
#include "../Header files/labActivity.h"
#include "../Header files/practiceActivity.h"
#include "../Header files/lectureActivity.h"
#include "../Analytics/schoolAnalyticsService.h"
#include "../Storage/fileStorageService.h"
#include "../Storage/logger.h"
#include "../Exceptions/exceptions.h"
#include <iostream>
#include <string>
#include <string_view>
#include <initializer_list>
#include <memory>
#include <limits>
#include <utility>
#include <vector>
#include <format>

namespace {

void clearStreamState() {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

// A failure to write the event log must never break the operation that is being logged
// (or crash the program from inside a catch handler), so log errors are only reported.
void reportLogFailure(const AppException& ex) {
    std::cerr << "[Log Warning] " << ex.what() << "\n";
}

void logInfo(std::string_view message) {
    try { Logger::info(message); } catch (const AppException& ex) { reportLogFailure(ex); }
}

void logWarn(std::string_view message) {
    try { Logger::warn(message); } catch (const AppException& ex) { reportLogFailure(ex); }
}

void logError(std::string_view message) {
    try { Logger::error(message); } catch (const AppException& ex) { reportLogFailure(ex); }
}

int readInt(std::string_view prompt) {
    std::cout << prompt;
    int val = 0;
    while (!(std::cin >> val)) {
        clearStreamState();
        std::cout << "Invalid input. Please enter an integer: ";
    }
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    return val;
}

std::string readLine(std::string_view prompt) {
    std::cout << prompt;
    std::string val;
    std::getline(std::cin, val);
    return val;
}

std::string readLineWithDefault(std::string_view prompt, std::string_view defaultValue) {
    std::cout << std::format("{} [default: {}]: ", prompt, defaultValue);
    std::string val;
    std::getline(std::cin, val);
    if (val.empty()) {
        return std::string(defaultValue);
    }
    return val;
}

int promptMenuChoice(std::initializer_list<std::string_view> options, std::string_view exitLabel = "Back") {
    std::size_t index = 1;
    for (std::string_view option : options) {
        std::cout << std::format("{}. {}\n", index++, option);
    }
    std::cout << std::format("0. {}\n", exitLabel);
    return readInt("Select: ");
}

void triggerAutoSave(const Faculty& faculty, std::string_view actionDescription) {
    try {
        const std::string savedPath = FileStorageService::saveState(faculty, FileStorageService::AUTOSAVE_FILE);
        logInfo(std::format(R"({} | Auto-saved state to "{}".)", actionDescription, savedPath));
    } catch (const AppException& ex) {
        logError(std::format("Auto-save failed after {}: {}", actionDescription, ex.what()));
        std::cout << "[Auto-Save Warning] " << ex.what() << "\n";
    }
}

template <typename Action>
void executeMenuAction(std::string_view context, Action&& action, bool resetStreamOnFail = false) {
    try {
        std::forward<Action>(action)();
    } catch (const DuplicateEntityException& ex) {
        if (resetStreamOnFail && std::cin.fail()) clearStreamState();
        logWarn(std::format("{}: {}", context, ex.what()));
        std::cout << "[Duplicate Error] " << ex.what() << "\n";
    } catch (const EntityNotFoundException& ex) {
        if (resetStreamOnFail && std::cin.fail()) clearStreamState();
        logWarn(std::format("{}: {}", context, ex.what()));
        std::cout << "[Not Found Error] " << ex.what() << "\n";
    } catch (const CapacityExceededException& ex) {
        if (resetStreamOnFail && std::cin.fail()) clearStreamState();
        logWarn(std::format("{}: {}", context, ex.what()));
        std::cout << "[Capacity Limit Error] " << ex.what() << "\n";
    } catch (const InvalidInputDataException& ex) {
        if (resetStreamOnFail && std::cin.fail()) clearStreamState();
        logWarn(std::format("{}: {}", context, ex.what()));
        std::cout << "[Validation Error] " << ex.what() << "\n";
    } catch (const FileStorageException& ex) {
        if (resetStreamOnFail && std::cin.fail()) clearStreamState();
        logError(std::format("{}: {}", context, ex.what()));
        std::cout << "[Storage Error] " << ex.what() << "\n";
    } catch (const AppException& ex) {
        if (resetStreamOnFail && std::cin.fail()) clearStreamState();
        logError(std::format("{}: {}", context, ex.what()));
        std::cout << "[System Error] " << ex.what() << "\n";
    }
}

ActivityType parseActivityTypeChoice(int typeChoice) {
    if (typeChoice == 1) return ActivityType::Lecture;
    if (typeChoice == 2) return ActivityType::Lab;
    if (typeChoice == 3) return ActivityType::Practice;
    throw InvalidInputDataException("Invalid activity type choice.");
}

std::unique_ptr<CourseActivity> createActivityFromInput(ActivityType type, int lessons, Teacher* teacher) {
    if (type == ActivityType::Lecture) {
        const int topics = readInt("Enter topics count: ");
        const int hours = readInt("Enter lecture hours: ");
        return std::make_unique<LectureActivity>(lessons, teacher, topics, hours);
    }
    if (type == ActivityType::Lab) {
        const int labs = readInt("Enter total labs count: ");
        const int minScore = readInt("Enter minimum passing score: ");
        return std::make_unique<LabActivity>(lessons, teacher, labs, minScore);
    }
    const int tests = readInt("Enter tests count: ");
    const int tasks = readInt("Enter tasks count: ");
    const int calcs = readInt("Enter calculations count: ");
    return std::make_unique<PracticeActivity>(lessons, teacher, tests, tasks, calcs);
}

void printTeacherWorkloads(const std::vector<TeacherWorkloadInfo>& items) {
    if (items.empty()) {
        std::cout << "  (No matching teachers)\n";
        return;
    }
    for (const auto& info : items) {
        std::cout << std::format(
            "  [ID: {}] {} | Dept: {} | Courses: {} | Contact: {}h | Self-Study: {}h | Annual: {}h\n",
            info.teacherId, info.fullName, info.department, info.assignedCoursesCount,
            info.contactHours, info.selfStudyHours, info.annualWorkloadHours);
    }
}

void printCourseSummaries(const std::vector<CourseSummary>& items) {
    if (items.empty()) {
        std::cout << "  (No matching courses)\n";
        return;
    }
    for (const auto& summary : items) {
        std::cout << std::format(
            "  [ID: {}] {} | Teachers: {} | Activities: {} | Contact: {}h | Self-Study: {}h\n",
            summary.courseId, summary.title, summary.teachersCount, summary.activitiesCount,
            summary.totalContactHours, summary.totalSelfStudyHours);
    }
}

void handleSearchTeachers(const Faculty& faculty) {
    std::cout << "\n--- Search Teachers ---\n";
    executeMenuAction("Teacher search failed", [&faculty]() {
        const int mode = promptMenuChoice({
            "By department (single criterion)",
            "By minimum contact hours (single criterion)",
            "By department and minimum contact hours (combined)"
        }, "Cancel");
        if (mode == 1) {
            const std::string dept = readLine("Enter department name: ");
            if (dept.empty()) {
                throw InvalidInputDataException("Department cannot be empty.");
            }
            printTeacherWorkloads(SchoolAnalyticsService::findTeachersByDepartment(faculty, dept));
        } else if (mode == 2) {
            const int minHours = readInt("Enter minimum contact hours: ");
            if (minHours < 0) {
                throw InvalidInputDataException("Minimum hours cannot be negative.");
            }
            printTeacherWorkloads(SchoolAnalyticsService::findTeachersByMinContactHours(faculty, minHours));
        } else if (mode == 3) {
            const std::string dept = readLine("Enter department name: ");
            if (dept.empty()) {
                throw InvalidInputDataException("Department cannot be empty.");
            }
            const int minHours = readInt("Enter minimum contact hours: ");
            if (minHours < 0) {
                throw InvalidInputDataException("Minimum hours cannot be negative.");
            }
            printTeacherWorkloads(
                SchoolAnalyticsService::findTeachersByDepartmentAndMinContactHours(faculty, dept, minHours));
        }
    });
}

void handleSortTeachers(const Faculty& faculty) {
    std::cout << "\n--- Sort Teachers ---\n";
    const int mode = promptMenuChoice({
        "By contact hours (descending)",
        "By contact hours (ascending)",
        "By department (A-Z)",
        "By department (Z-A)",
        "By full name (A-Z)",
        "By department (A-Z), then contact hours (descending) [combined]"
    }, "Cancel");
    if (mode == 1) {
        printTeacherWorkloads(SchoolAnalyticsService::sortTeachersByContactHours(faculty, true));
    } else if (mode == 2) {
        printTeacherWorkloads(SchoolAnalyticsService::sortTeachersByContactHours(faculty, false));
    } else if (mode == 3) {
        printTeacherWorkloads(SchoolAnalyticsService::sortTeachersByDepartment(faculty, true));
    } else if (mode == 4) {
        printTeacherWorkloads(SchoolAnalyticsService::sortTeachersByDepartment(faculty, false));
    } else if (mode == 5) {
        printTeacherWorkloads(SchoolAnalyticsService::sortTeachersByFullName(faculty, true));
    } else if (mode == 6) {
        printTeacherWorkloads(SchoolAnalyticsService::sortTeachersByDepartmentAndContactHours(faculty, true, true));
    }
}

void handleTeacherStatsAndBounds(const Faculty& faculty) {
    std::cout << "\n--- Teacher Min/Max & Count ---\n";
    if (const auto minMax = SchoolAnalyticsService::findTeacherWithMinAndMaxContactHours(faculty); minMax.has_value()) {
        const auto& [minT, maxT] = *minMax;
        std::cout << std::format("Min contact hours: [ID: {}] {} ({}h)\n",
                                 minT.teacherId, minT.fullName, minT.contactHours);
        std::cout << std::format("Max contact hours: [ID: {}] {} ({}h)\n",
                                 maxT.teacherId, maxT.fullName, maxT.contactHours);
    } else {
        std::cout << "No teachers available.\n";
    }

    executeMenuAction("Teacher count failed", [&faculty]() {
        const int minHours = readInt("Minimum contact hours threshold: ");
        if (minHours < 0) {
            throw InvalidInputDataException("Threshold cannot be negative.");
        }
        std::cout << std::format("Teachers with >= {} contact hours: {}\n",
                                 minHours, SchoolAnalyticsService::countTeachersWithMinContactHours(faculty, minHours));
    });
}

void handleSearchCourses(const Faculty& faculty) {
    std::cout << "\n--- Search Courses ---\n";
    executeMenuAction("Course search failed", [&faculty]() {
        const int mode = promptMenuChoice({
            "By title keyword (single criterion)",
            "By activity type (single criterion)",
            "By minimum total contact hours (single criterion)",
            "By activity type and minimum total contact hours (combined)"
        }, "Cancel");
        if (mode == 1) {
            const std::string keyword = readLine("Enter title keyword: ");
            if (keyword.empty()) {
                throw InvalidInputDataException("Keyword cannot be empty.");
            }
            printCourseSummaries(SchoolAnalyticsService::findCoursesByTitleKeyword(faculty, keyword));
        } else if (mode == 2) {
            std::cout << "1. Lecture\n2. Lab\n3. Practice\n";
            const ActivityType actType = parseActivityTypeChoice(readInt("Select activity type: "));
            printCourseSummaries(SchoolAnalyticsService::findCoursesByActivityType(faculty, actType));
        } else if (mode == 3) {
            const int minHours = readInt("Enter minimum total contact hours: ");
            if (minHours < 0) {
                throw InvalidInputDataException("Minimum hours cannot be negative.");
            }
            printCourseSummaries(SchoolAnalyticsService::findCoursesByMinTotalHours(faculty, minHours));
        } else if (mode == 4) {
            std::cout << "1. Lecture\n2. Lab\n3. Practice\n";
            const ActivityType actType = parseActivityTypeChoice(readInt("Select activity type: "));
            const int minHours = readInt("Enter minimum total contact hours: ");
            if (minHours < 0) {
                throw InvalidInputDataException("Minimum hours cannot be negative.");
            }
            printCourseSummaries(
                SchoolAnalyticsService::findCoursesWithActivityAndMinTotalHours(faculty, actType, minHours));
        }
    });
}

void handleSortCourses(const Faculty& faculty) {
    std::cout << "\n--- Sort Courses ---\n";
    const int mode = promptMenuChoice({
        "By contact hours (descending)",
        "By contact hours (ascending)",
        "By assigned teachers count (descending)",
        "By assigned teachers count (ascending)",
        "By title (A-Z)",
        "By teachers count (descending), then contact hours (descending) [combined]"
    }, "Cancel");
    if (mode == 1) {
        printCourseSummaries(SchoolAnalyticsService::sortCoursesByContactHours(faculty, true));
    } else if (mode == 2) {
        printCourseSummaries(SchoolAnalyticsService::sortCoursesByContactHours(faculty, false));
    } else if (mode == 3) {
        printCourseSummaries(SchoolAnalyticsService::sortCoursesByTeachersCount(faculty, true));
    } else if (mode == 4) {
        printCourseSummaries(SchoolAnalyticsService::sortCoursesByTeachersCount(faculty, false));
    } else if (mode == 5) {
        printCourseSummaries(SchoolAnalyticsService::sortCoursesByTitle(faculty, true));
    } else if (mode == 6) {
        printCourseSummaries(SchoolAnalyticsService::sortCoursesByTeachersCountAndContactHours(faculty, true, true));
    }
}

void handleCourseStatsAndBounds(const Faculty& faculty) {
    std::cout << "\n--- Course Min/Max & Count ---\n";
    if (const auto minMax = SchoolAnalyticsService::findCourseWithMinAndMaxContactHours(faculty); minMax.has_value()) {
        const auto& [minC, maxC] = *minMax;
        std::cout << std::format("Min contact hours: [ID: {}] {} ({}h)\n",
                                 minC.courseId, minC.title, minC.totalContactHours);
        std::cout << std::format("Max contact hours: [ID: {}] {} ({}h)\n",
                                 maxC.courseId, maxC.title, maxC.totalContactHours);
    } else {
        std::cout << "No courses available.\n";
    }

    executeMenuAction("Course count failed", [&faculty]() {
        const int minTeachers = readInt("Minimum assigned teachers threshold: ");
        if (minTeachers < 0) {
            throw InvalidInputDataException("Threshold cannot be negative.");
        }
        std::cout << std::format("Courses with >= {} assigned teachers: {}\n",
                                 minTeachers,
                                 SchoolAnalyticsService::countCoursesWithMinTeachers(
                                     faculty, static_cast<std::size_t>(minTeachers)));
    });
}

void handleFacultyStatisticsAndGrouping(const Faculty& faculty) {
    std::cout << "\n--- Faculty Statistics, Grouping & Classification ---\n";
    const auto stats = SchoolAnalyticsService::calculateFacultyStatistics(faculty);
    std::cout << std::format("Faculty               : {}\n", faculty.getName());
    std::cout << std::format("Total Teachers        : {}\n", stats.totalTeachers);
    std::cout << std::format("Total Courses         : {}\n", stats.totalCourses);
    std::cout << std::format("Unique Departments    : {}\n", stats.uniqueDepartmentsCount);
    std::cout << std::format("Total Contact Hours   : {}h\n", stats.totalContactHours);
    std::cout << std::format("Total Self-Study Hours: {}h\n", stats.totalSelfStudyHours);
    std::cout << std::format("Avg Contact Hrs/Teach.: {:.2f}h\n", stats.averageContactHoursPerTeacher);

    std::cout << "\nTeachers by Department:\n";
    for (const auto& [dept, teachers] : SchoolAnalyticsService::groupTeachersByDepartment(faculty)) {
        std::cout << std::format("  {} ({}):\n", dept, teachers.size());
        for (const auto* t : teachers) {
            if (t) {
                std::cout << std::format("    - [ID: {}] {}\n", t->getId(), t->getFullName());
            }
        }
    }

    std::cout << "\nContact Hours by Activity Type:\n";
    for (const auto& [type, hours] : SchoolAnalyticsService::classifyContactHoursByActivityType(faculty)) {
        std::cout << std::format("  - {:<10}: {}h\n", SchoolAnalyticsService::activityTypeToString(type), hours);
    }
}

}

void handleAddTeacher(Faculty& faculty) {
    std::cout << "\n--- Add New Teacher ---\n";
    executeMenuAction("Failed to add teacher", [&faculty]() {
        Teacher tempTeacher;
        std::cin >> tempTeacher;

        const Teacher* created = faculty.createTeacher(
            tempTeacher.getId(),
            tempTeacher.getFirstName(),
            tempTeacher.getLastName(),
            tempTeacher.getMiddleName(),
            tempTeacher.getDepartment()
        );

        if (created) {
            std::cout << "Teacher added successfully: " << *created << "\n";
            triggerAutoSave(faculty, std::format("Added teacher ID {}", created->getId()));
        }
    }, true);
}

void handleRemoveTeacher(Faculty& faculty) {
    std::cout << "\n--- Remove Teacher ---\n";
    executeMenuAction("Failed to remove teacher", [&faculty]() {
        const int teacherId = readInt("Enter Teacher ID to remove: ");
        faculty.removeTeacher(teacherId);
        std::cout << std::format("Teacher [ID: {}] removed.\n", teacherId);
        triggerAutoSave(faculty, std::format("Removed teacher ID {}", teacherId));
    });
}

void handleCreateCourse(Faculty& faculty) {
    std::cout << "\n--- Create Course ---\n";
    executeMenuAction("Failed to create course", [&faculty]() {
        const int id = readInt("Enter Course ID: ");
        const std::string title = readLine("Enter Course Title: ");

        const Course* created = faculty.createCourse(id, title);
        if (created) {
            std::cout << "Course created successfully: " << *created << "\n";
            triggerAutoSave(faculty, std::format(R"(Created course ID {} ("{}"))", created->getId(), created->getTitle()));
        }
    });
}

void handleRemoveCourse(Faculty& faculty) {
    std::cout << "\n--- Remove Course ---\n";
    executeMenuAction("Failed to remove course", [&faculty]() {
        const int courseId = readInt("Enter Course ID to remove: ");
        faculty.removeCourse(courseId);
        std::cout << std::format("Course [ID: {}] removed.\n", courseId);
        triggerAutoSave(faculty, std::format("Removed course ID {}", courseId));
    });
}

void handleAssignTeacherToCourse(const Faculty& faculty, Course* course) {
    if (!course) return;
    std::cout << "\n--- Assign Teacher to Course ---\n";
    executeMenuAction("Failed to assign teacher", [&faculty, course]() {
        const int teacherId = readInt("Enter Teacher ID: ");
        Teacher* teacher = faculty.getTeacher(teacherId);
        *course += teacher;
        std::cout << "Teacher assigned.\n";
        triggerAutoSave(faculty, std::format("Assigned teacher ID {} to course ID {}", teacherId, course->getId()));
    });
}

void handleRemoveTeacherFromCourse(const Faculty& faculty, Course* course) {
    if (!course) return;
    std::cout << "\n--- Remove Teacher from Course ---\n";
    executeMenuAction("Failed to remove teacher", [&faculty, course]() {
        const int teacherId = readInt("Enter Teacher ID to remove: ");
        *course -= teacherId;
        std::cout << "Teacher removed from course.\n";
        triggerAutoSave(faculty, std::format("Removed teacher ID {} from course ID {}", teacherId, course->getId()));
    });
}

void handleAddActivityToCourse(const Faculty& faculty, Course* course) {
    if (!course) return;
    std::cout << "\n--- Add Activity to Course ---\n"
              << "1. Lecture\n"
              << "2. Lab\n"
              << "3. Practice\n";
    executeMenuAction("Failed to add activity", [&faculty, course]() {
        const int typeChoice = readInt("Select type: ");
        const ActivityType type = parseActivityTypeChoice(typeChoice);
        const int lessons = readInt("Enter number of lessons: ");
        const int teacherId = readInt("Enter Teacher ID: ");
        Teacher* teacher = faculty.getTeacher(teacherId);

        auto activity = createActivityFromInput(type, lessons, teacher);
        const std::string_view label = SchoolAnalyticsService::activityTypeToString(type);
        course->addActivity(std::move(activity));
        std::cout << label << " activity added.\n";
        triggerAutoSave(faculty, std::format("Added {} activity to course ID {}", label, course->getId()));
    });
}

void handleRemoveActivitiesByType(const Faculty& faculty, Course* course) {
    if (!course) return;
    std::cout << "\n--- Remove Activities by Type ---\n"
              << "1. Lecture\n"
              << "2. Lab\n"
              << "3. Practice\n";
    executeMenuAction("Failed to remove activities", [&faculty, course]() {
        const int typeChoice = readInt("Select type to remove: ");
        const ActivityType type = parseActivityTypeChoice(typeChoice);
        const std::string_view label = SchoolAnalyticsService::activityTypeToString(type);
        const std::size_t removedCount = course->removeActivitiesByType(type);
        if (removedCount == 0) {
            throw EntityNotFoundException(std::format(
                R"(No {} activities found in course "{}".)", label, course->getTitle()));
        }
        std::cout << std::format("Removed {} {} activity(ies).\n", removedCount, label);
        triggerAutoSave(faculty, std::format("Removed {} {} activity(ies) from course ID {}",
                                             removedCount, label, course->getId()));
    });
}

void handleManualSave(const Faculty& faculty) {
    std::cout << "\n--- Manual Save ---\n";
    executeMenuAction("Manual save failed", [&faculty]() {
        const std::string inputPath = readLineWithDefault("Enter save file name or path", FileStorageService::DEFAULT_MANUAL_FILE);
        const std::string savedPath = FileStorageService::saveState(faculty, inputPath);
        logInfo(std::format(R"(Manual save completed to "{}".)", savedPath));
        std::cout << std::format(R"(Saved to "{}".)", savedPath) << "\n";
    });
}

void handleManualLoad(Faculty& faculty) {
    std::cout << "\n--- Manual Load ---\n";
    executeMenuAction("Manual load failed", [&faculty]() {
        const std::string inputPath = readLineWithDefault("Enter save file name or path", FileStorageService::DEFAULT_MANUAL_FILE);
        const std::string loadedPath = FileStorageService::loadState(faculty, inputPath);
        logInfo(std::format(R"(Manual load completed from "{}".)", loadedPath));
        std::cout << std::format(R"(Loaded from "{}".)", loadedPath) << "\n";
        triggerAutoSave(faculty, std::format(R"(Synchronized autosave after loading "{}")", loadedPath));
    });
}

void handleExportReport(const Faculty& faculty) {
    std::cout << "\n--- Export Text Report ---\n";
    executeMenuAction("Report export failed", [&faculty]() {
        const std::string inputPath = readLineWithDefault("Enter report file name or path", FileStorageService::DEFAULT_REPORT_FILE);
        const std::string reportPath = FileStorageService::exportReport(faculty, inputPath);
        logInfo(std::format(R"(Text report exported to "{}".)", reportPath));
        std::cout << std::format(R"(Report exported to "{}".)", reportPath) << "\n";
    });
}

void handleViewLog() {
    executeMenuAction("Log view failed", []() {
        const auto entries = Logger::readEntries(Logger::DEFAULT_LOG_FILE);
        std::cout << "\n--- System Event Log (" << Logger::DEFAULT_LOG_FILE << ") ---\n";
        if (entries.empty()) {
            std::cout << "(log is empty)\n";
            return;
        }
        for (const auto& entry : entries) {
            std::cout << entry << "\n";
        }
    });
}

void showCourseDetailsSubmenu(const Faculty& faculty, Course* course) {
    if (!course) return;
    int choice = -1;
    while (choice != 0) {
        std::cout << "\n=== Course: " << course->getTitle() << " (ID: " << course->getId() << ") ===\n";
        choice = promptMenuChoice({
            "Print full course info & activities",
            "Assign teacher to course",
            "Remove teacher from course",
            "Add activity to course",
            "Remove activities by type"
        });
        if (choice == 1) course->printFullCourseInfo();
        else if (choice == 2) handleAssignTeacherToCourse(faculty, course);
        else if (choice == 3) handleRemoveTeacherFromCourse(faculty, course);
        else if (choice == 4) handleAddActivityToCourse(faculty, course);
        else if (choice == 5) handleRemoveActivitiesByType(faculty, course);
    }
}

void showTeachersSubmenu(Faculty& faculty) {
    int choice = -1;
    while (choice != 0) {
        std::cout << "\n--- Faculty Teachers (" << faculty.getTeachers().size() << ") ---\n";
        for (const auto& t : faculty.getTeachers()) {
            if (t) t->printInfo();
        }
        choice = promptMenuChoice({
            "Add teacher",
            "Remove teacher by ID",
            "Search teachers",
            "Sort teachers",
            "Min/max hours & count"
        });
        if (choice == 1) handleAddTeacher(faculty);
        else if (choice == 2) handleRemoveTeacher(faculty);
        else if (choice == 3) handleSearchTeachers(faculty);
        else if (choice == 4) handleSortTeachers(faculty);
        else if (choice == 5) handleTeacherStatsAndBounds(faculty);
    }
}

void showCoursesSubmenu(Faculty& faculty) {
    int choice = -1;
    while (choice != 0) {
        std::cout << "\n--- Faculty Courses (" << faculty.getCourses().size() << ") ---\n";
        for (const auto& c : faculty.getCourses()) {
            if (c) std::cout << "ID: " << c->getId() << " | Title: " << c->getTitle() << "\n";
        }
        choice = promptMenuChoice({
            "Create course",
            "Remove course by ID",
            "Open course",
            "Search courses",
            "Sort courses",
            "Min/max hours & count"
        });
        if (choice == 1) {
            handleCreateCourse(faculty);
        } else if (choice == 2) {
            handleRemoveCourse(faculty);
        } else if (choice == 3) {
            executeMenuAction("Failed to open course", [&faculty]() {
                const int cId = readInt("Enter course ID: ");
                Course* c = faculty.getCourse(cId);
                showCourseDetailsSubmenu(faculty, c);
            });
        } else if (choice == 4) {
            handleSearchCourses(faculty);
        } else if (choice == 5) {
            handleSortCourses(faculty);
        } else if (choice == 6) {
            handleCourseStatsAndBounds(faculty);
        }
    }
}

void runMainMenu(Faculty& faculty) {
    int choice = -1;
    while (choice != 0) {
        std::cout << "\n========================================\n"
                  << "   Online School System: " << faculty.getName() << "\n"
                  << "========================================\n";
        choice = promptMenuChoice({
            "Teachers",
            "Courses",
            "Statistics, Grouping & Classification",
            "Save state to file",
            "Load state from file",
            "Export text report",
            "View system event log"
        }, "Exit");
        if (choice == 1) showTeachersSubmenu(faculty);
        else if (choice == 2) showCoursesSubmenu(faculty);
        else if (choice == 3) handleFacultyStatisticsAndGrouping(faculty);
        else if (choice == 4) handleManualSave(faculty);
        else if (choice == 5) handleManualLoad(faculty);
        else if (choice == 6) handleExportReport(faculty);
        else if (choice == 7) handleViewLog();
    }
}
