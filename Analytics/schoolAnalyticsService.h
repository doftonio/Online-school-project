#ifndef SCHOOL_ANALYTICS_SERVICE_H
#define SCHOOL_ANALYTICS_SERVICE_H

#include <cstddef>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include "../Header files/courseActivity.h"
#include "../Header files/faculty.h"

struct TeacherWorkloadInfo {
    int teacherId{0};
    std::string fullName;
    std::string department;
    int assignedCoursesCount{0};
    int contactHours{0};
    int selfStudyHours{0};
    int annualWorkloadHours{0};
};

struct CourseSummary {
    int courseId{0};
    std::string title;
    std::size_t teachersCount{0};
    std::size_t activitiesCount{0};
    int totalContactHours{0};
    int totalSelfStudyHours{0};
};

struct FacultyStatistics {
    std::size_t totalTeachers{0};
    std::size_t totalCourses{0};
    std::size_t uniqueDepartmentsCount{0};
    int totalContactHours{0};
    int totalSelfStudyHours{0};
    double averageContactHoursPerTeacher{0.0};
};

// Container choices (see also Faculty / Course):
//  - std::vector   : results of search/sort/statistics (built once, sorted in place, read
//                    sequentially; contiguous memory and random access are what sort needs);
//  - std::map      : grouping teachers by department and classifying hours by activity type
//                    (keys are unique and the report must list groups in sorted order);
//  - std::set      : unique department names (automatic de-duplication + sorted output);
//  - std::unordered_map : per-teacher accumulators keyed by ID (O(1) average accumulation
//                    inside a single pass; no ordering is needed for intermediate data).
class SchoolAnalyticsService {
public:
    static std::string_view activityTypeToString(ActivityType type) noexcept;

    static std::vector<TeacherWorkloadInfo> buildTeacherWorkloads(const Faculty& faculty);
    static std::vector<CourseSummary> buildCourseSummaries(const Faculty& faculty);

    static std::vector<TeacherWorkloadInfo> sortTeachersByContactHours(const Faculty& faculty, bool descending = true);
    static std::vector<TeacherWorkloadInfo> sortTeachersByFullName(const Faculty& faculty, bool ascending = true);
    static std::vector<TeacherWorkloadInfo> sortTeachersByDepartment(const Faculty& faculty, bool ascending = true);
    static std::vector<TeacherWorkloadInfo> sortTeachersByDepartmentAndContactHours(
        const Faculty& faculty, bool deptAscending = true, bool hoursDescending = true);

    static std::vector<CourseSummary> sortCoursesByContactHours(const Faculty& faculty, bool descending = true);
    static std::vector<CourseSummary> sortCoursesByTitle(const Faculty& faculty, bool ascending = true);
    static std::vector<CourseSummary> sortCoursesByTeachersCount(const Faculty& faculty, bool descending = true);
    static std::vector<CourseSummary> sortCoursesByTeachersCountAndContactHours(
        const Faculty& faculty, bool teachersDescending = true, bool hoursDescending = true);

    static std::vector<TeacherWorkloadInfo> findTeachersByDepartment(const Faculty& faculty, std::string_view department);
    static std::vector<TeacherWorkloadInfo> findTeachersByMinContactHours(const Faculty& faculty, int minContactHours);
    static std::vector<TeacherWorkloadInfo> findTeachersByDepartmentAndMinContactHours(
        const Faculty& faculty, std::string_view department, int minContactHours);

    static std::vector<CourseSummary> findCoursesByTitleKeyword(const Faculty& faculty, std::string_view keyword);
    static std::vector<CourseSummary> findCoursesByActivityType(const Faculty& faculty, ActivityType activityType);
    static std::vector<CourseSummary> findCoursesByMinTotalHours(const Faculty& faculty, int minTotalContactHours);
    static std::vector<CourseSummary> findCoursesWithActivityAndMinTotalHours(
        const Faculty& faculty, ActivityType activityType, int minTotalContactHours);

    static std::optional<std::pair<TeacherWorkloadInfo, TeacherWorkloadInfo>> findTeacherWithMinAndMaxContactHours(
        const Faculty& faculty);
    static std::optional<std::pair<CourseSummary, CourseSummary>> findCourseWithMinAndMaxContactHours(
        const Faculty& faculty);

    static std::size_t countTeachersWithMinContactHours(const Faculty& faculty, int minContactHours);
    static std::size_t countCoursesWithMinTeachers(const Faculty& faculty, std::size_t minTeachers);

    static std::map<std::string, std::vector<const Teacher*>, std::less<>> groupTeachersByDepartment(const Faculty& faculty);
    static std::map<ActivityType, int> classifyContactHoursByActivityType(const Faculty& faculty);
    static std::set<std::string, std::less<>> getUniqueDepartments(const Faculty& faculty);

    static FacultyStatistics calculateFacultyStatistics(const Faculty& faculty);

private:
    struct TeacherStats {
        int coursesCount{0};
        int contactHours{0};
        int selfStudyHours{0};
    };

    static bool hasActivityOfType(const Course& course, ActivityType type);
    static std::unordered_map<int, TeacherStats> buildTeacherStatsMap(const Faculty& faculty);
    static void accumulateCourseStats(const Course& course, std::unordered_map<int, TeacherStats>& statsMap);
    static CourseSummary summarizeCourse(const Course& course);
};

#endif
