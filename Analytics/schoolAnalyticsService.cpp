#include "schoolAnalyticsService.h"
#include "../Header files/course.h"
#include "../Header files/teacher.h"
#include <algorithm>
#include <iterator>
#include <numeric>
#include <unordered_map>

std::string_view SchoolAnalyticsService::activityTypeToString(ActivityType type) noexcept {
    switch (type) {
        case ActivityType::Lecture:
            return "Lecture";
        case ActivityType::Lab:
            return "Lab";
        case ActivityType::Practice:
            return "Practice";
    }
    return "Unknown";
}

void SchoolAnalyticsService::accumulateCourseStats(
    const Course& course, std::unordered_map<int, TeacherStats>& statsMap) {
    for (const auto* teacher : course.getTeachers()) {
        if (teacher) {
            statsMap[teacher->getId()].coursesCount += 1;
        }
    }
    for (const auto& activity : course.getActivities()) {
        if (activity && activity->getTeacher()) {
            auto& entry = statsMap[activity->getTeacher()->getId()];
            entry.contactHours += activity->calculateHours();
            entry.selfStudyHours += activity->calculateSelfStudyHours();
        }
    }
}

std::unordered_map<int, SchoolAnalyticsService::TeacherStats> SchoolAnalyticsService::buildTeacherStatsMap(
    const Faculty& faculty) {
    std::unordered_map<int, TeacherStats> statsMap;
    for (const auto& course : faculty.getCourses()) {
        if (course) {
            accumulateCourseStats(*course, statsMap);
        }
    }
    return statsMap;
}

std::vector<TeacherWorkloadInfo> SchoolAnalyticsService::buildTeacherWorkloads(const Faculty& faculty) {
    const auto statsMap = buildTeacherStatsMap(faculty);
    std::vector<TeacherWorkloadInfo> workloads;
    workloads.reserve(faculty.getTeachers().size());

    for (const auto& teacher : faculty.getTeachers()) {
        if (!teacher) {
            continue;
        }
        TeacherStats stats{};
        if (const auto it = statsMap.find(teacher->getId()); it != statsMap.end()) {
            stats = it->second;
        }
        workloads.push_back(TeacherWorkloadInfo{
            teacher->getId(),
            teacher->getFullName(),
            teacher->getDepartment(),
            stats.coursesCount,
            stats.contactHours,
            stats.selfStudyHours,
            teacher->calculateAnnualWorkload(stats.contactHours)
        });
    }
    return workloads;
}

CourseSummary SchoolAnalyticsService::summarizeCourse(const Course& course) {
    const auto& activities = course.getActivities();
    const int contactHours = std::accumulate(
        activities.begin(), activities.end(), 0,
        [](int acc, const std::unique_ptr<CourseActivity>& act) {
            return act ? acc + act->calculateHours() : acc;
        });
    const int selfStudyHours = std::accumulate(
        activities.begin(), activities.end(), 0,
        [](int acc, const std::unique_ptr<CourseActivity>& act) {
            return act ? acc + act->calculateSelfStudyHours() : acc;
        });

    return CourseSummary{
        course.getId(),
        course.getTitle(),
        course.getTeachers().size(),
        activities.size(),
        contactHours,
        selfStudyHours
    };
}

std::vector<CourseSummary> SchoolAnalyticsService::buildCourseSummaries(const Faculty& faculty) {
    std::vector<CourseSummary> summaries;
    summaries.reserve(faculty.getCourses().size());
    for (const auto& course : faculty.getCourses()) {
        if (course) {
            summaries.push_back(summarizeCourse(*course));
        }
    }
    return summaries;
}

std::vector<TeacherWorkloadInfo> SchoolAnalyticsService::sortTeachersByContactHours(
    const Faculty& faculty, bool descending) {
    auto workloads = buildTeacherWorkloads(faculty);
    std::ranges::sort(workloads, [descending](const TeacherWorkloadInfo& a, const TeacherWorkloadInfo& b) {
        if (a.contactHours != b.contactHours) {
            return descending ? (a.contactHours > b.contactHours) : (a.contactHours < b.contactHours);
        }
        return a.teacherId < b.teacherId;
    });
    return workloads;
}

std::vector<TeacherWorkloadInfo> SchoolAnalyticsService::sortTeachersByFullName(
    const Faculty& faculty, bool ascending) {
    auto workloads = buildTeacherWorkloads(faculty);
    std::ranges::sort(workloads, [ascending](const TeacherWorkloadInfo& a, const TeacherWorkloadInfo& b) {
        if (a.fullName != b.fullName) {
            return ascending ? (a.fullName < b.fullName) : (a.fullName > b.fullName);
        }
        return a.teacherId < b.teacherId;
    });
    return workloads;
}

std::vector<TeacherWorkloadInfo> SchoolAnalyticsService::sortTeachersByDepartment(
    const Faculty& faculty, bool ascending) {
    auto workloads = buildTeacherWorkloads(faculty);
    std::ranges::sort(workloads, [ascending](const TeacherWorkloadInfo& a, const TeacherWorkloadInfo& b) {
        if (a.department != b.department) {
            return ascending ? (a.department < b.department) : (a.department > b.department);
        }
        return a.teacherId < b.teacherId;
    });
    return workloads;
}

std::vector<TeacherWorkloadInfo> SchoolAnalyticsService::sortTeachersByDepartmentAndContactHours(
    const Faculty& faculty, bool deptAscending, bool hoursDescending) {
    auto workloads = buildTeacherWorkloads(faculty);
    std::ranges::sort(
        workloads,
        [deptAscending, hoursDescending](const TeacherWorkloadInfo& a, const TeacherWorkloadInfo& b) {
            if (a.department != b.department) {
                return deptAscending ? (a.department < b.department) : (a.department > b.department);
            }
            if (a.contactHours != b.contactHours) {
                return hoursDescending ? (a.contactHours > b.contactHours) : (a.contactHours < b.contactHours);
            }
            return a.fullName < b.fullName;
        });
    return workloads;
}

std::vector<CourseSummary> SchoolAnalyticsService::sortCoursesByContactHours(
    const Faculty& faculty, bool descending) {
    auto summaries = buildCourseSummaries(faculty);
    std::ranges::sort(summaries, [descending](const CourseSummary& a, const CourseSummary& b) {
        if (a.totalContactHours != b.totalContactHours) {
            return descending ? (a.totalContactHours > b.totalContactHours) : (a.totalContactHours < b.totalContactHours);
        }
        return a.courseId < b.courseId;
    });
    return summaries;
}

std::vector<CourseSummary> SchoolAnalyticsService::sortCoursesByTitle(
    const Faculty& faculty, bool ascending) {
    auto summaries = buildCourseSummaries(faculty);
    std::ranges::sort(summaries, [ascending](const CourseSummary& a, const CourseSummary& b) {
        if (a.title != b.title) {
            return ascending ? (a.title < b.title) : (a.title > b.title);
        }
        return a.courseId < b.courseId;
    });
    return summaries;
}

std::vector<CourseSummary> SchoolAnalyticsService::sortCoursesByTeachersCount(
    const Faculty& faculty, bool descending) {
    auto summaries = buildCourseSummaries(faculty);
    std::ranges::sort(summaries, [descending](const CourseSummary& a, const CourseSummary& b) {
        if (a.teachersCount != b.teachersCount) {
            return descending ? (a.teachersCount > b.teachersCount) : (a.teachersCount < b.teachersCount);
        }
        return a.courseId < b.courseId;
    });
    return summaries;
}

std::vector<CourseSummary> SchoolAnalyticsService::sortCoursesByTeachersCountAndContactHours(
    const Faculty& faculty, bool teachersDescending, bool hoursDescending) {
    auto summaries = buildCourseSummaries(faculty);
    std::ranges::sort(
        summaries,
        [teachersDescending, hoursDescending](const CourseSummary& a, const CourseSummary& b) {
            if (a.teachersCount != b.teachersCount) {
                return teachersDescending ? (a.teachersCount > b.teachersCount) : (a.teachersCount < b.teachersCount);
            }
            if (a.totalContactHours != b.totalContactHours) {
                return hoursDescending ? (a.totalContactHours > b.totalContactHours) : (a.totalContactHours < b.totalContactHours);
            }
            return a.title < b.title;
        });
    return summaries;
}

std::vector<TeacherWorkloadInfo> SchoolAnalyticsService::findTeachersByDepartment(
    const Faculty& faculty, std::string_view department) {
    const auto workloads = buildTeacherWorkloads(faculty);
    std::vector<TeacherWorkloadInfo> matches;
    std::ranges::copy_if(workloads, std::back_inserter(matches), [department](const TeacherWorkloadInfo& info) {
        return info.department == department;
    });
    return matches;
}

std::vector<TeacherWorkloadInfo> SchoolAnalyticsService::findTeachersByMinContactHours(
    const Faculty& faculty, int minContactHours) {
    const auto workloads = buildTeacherWorkloads(faculty);
    std::vector<TeacherWorkloadInfo> matches;
    std::ranges::copy_if(workloads, std::back_inserter(matches), [minContactHours](const TeacherWorkloadInfo& info) {
        return info.contactHours >= minContactHours;
    });
    return matches;
}

std::vector<TeacherWorkloadInfo> SchoolAnalyticsService::findTeachersByDepartmentAndMinContactHours(
    const Faculty& faculty, std::string_view department, int minContactHours) {
    const auto workloads = buildTeacherWorkloads(faculty);
    std::vector<TeacherWorkloadInfo> matches;
    std::ranges::copy_if(
        workloads, std::back_inserter(matches),
        [department, minContactHours](const TeacherWorkloadInfo& info) {
            return info.department == department && info.contactHours >= minContactHours;
        });
    return matches;
}

std::vector<CourseSummary> SchoolAnalyticsService::findCoursesByTitleKeyword(
    const Faculty& faculty, std::string_view keyword) {
    const auto summaries = buildCourseSummaries(faculty);
    std::vector<CourseSummary> matches;
    std::ranges::copy_if(summaries, std::back_inserter(matches), [keyword](const CourseSummary& summary) {
        return summary.title.contains(keyword);
    });
    return matches;
}

std::vector<CourseSummary> SchoolAnalyticsService::findCoursesByActivityType(
    const Faculty& faculty, ActivityType activityType) {
    std::vector<CourseSummary> matches;
    for (const auto& course : faculty.getCourses()) {
        if (!course) {
            continue;
        }
        const bool hasType = std::ranges::any_of(
            course->getActivities(),
            [activityType](const std::unique_ptr<CourseActivity>& act) {
                return act && act->getType() == activityType;
            });
        if (hasType) {
            matches.push_back(summarizeCourse(*course));
        }
    }
    return matches;
}

std::vector<CourseSummary> SchoolAnalyticsService::findCoursesByMinTotalHours(
    const Faculty& faculty, int minTotalContactHours) {
    const auto summaries = buildCourseSummaries(faculty);
    std::vector<CourseSummary> matches;
    std::ranges::copy_if(summaries, std::back_inserter(matches), [minTotalContactHours](const CourseSummary& summary) {
        return summary.totalContactHours >= minTotalContactHours;
    });
    return matches;
}

std::vector<CourseSummary> SchoolAnalyticsService::findCoursesWithActivityAndMinTotalHours(
    const Faculty& faculty, ActivityType activityType, int minTotalContactHours) {
    std::vector<CourseSummary> matches;
    for (const auto& course : faculty.getCourses()) {
        if (!course) {
            continue;
        }
        const bool hasType = std::ranges::any_of(
            course->getActivities(),
            [activityType](const std::unique_ptr<CourseActivity>& act) {
                return act && act->getType() == activityType;
            });
        if (!hasType) {
            continue;
        }
        if (const auto summary = summarizeCourse(*course); summary.totalContactHours >= minTotalContactHours) {
            matches.push_back(summary);
        }
    }
    return matches;
}

std::optional<std::pair<TeacherWorkloadInfo, TeacherWorkloadInfo>> SchoolAnalyticsService::findTeacherWithMinAndMaxContactHours(
    const Faculty& faculty) {
    const auto workloads = buildTeacherWorkloads(faculty);
    if (workloads.empty()) {
        return std::nullopt;
    }
    const auto comparator = [](const TeacherWorkloadInfo& a, const TeacherWorkloadInfo& b) {
        return a.contactHours < b.contactHours;
    };
    const auto minIt = std::ranges::min_element(workloads, comparator);
    const auto maxIt = std::ranges::max_element(workloads, comparator);
    return std::make_pair(*minIt, *maxIt);
}

std::optional<std::pair<CourseSummary, CourseSummary>> SchoolAnalyticsService::findCourseWithMinAndMaxContactHours(
    const Faculty& faculty) {
    const auto summaries = buildCourseSummaries(faculty);
    if (summaries.empty()) {
        return std::nullopt;
    }
    const auto comparator = [](const CourseSummary& a, const CourseSummary& b) {
        return a.totalContactHours < b.totalContactHours;
    };
    const auto minIt = std::ranges::min_element(summaries, comparator);
    const auto maxIt = std::ranges::max_element(summaries, comparator);
    return std::make_pair(*minIt, *maxIt);
}

std::size_t SchoolAnalyticsService::countTeachersWithMinContactHours(
    const Faculty& faculty, int minContactHours) {
    const auto workloads = buildTeacherWorkloads(faculty);
    return static_cast<std::size_t>(std::ranges::count_if(
        workloads,
        [minContactHours](const TeacherWorkloadInfo& info) {
            return info.contactHours >= minContactHours;
        }));
}

std::size_t SchoolAnalyticsService::countCoursesWithMinTeachers(
    const Faculty& faculty, std::size_t minTeachers) {
    const auto& courses = faculty.getCourses();
    return static_cast<std::size_t>(std::ranges::count_if(
        courses,
        [minTeachers](const std::unique_ptr<Course>& c) {
            return c && c->getTeachers().size() >= minTeachers;
        }));
}

std::map<std::string, std::vector<const Teacher*>> SchoolAnalyticsService::groupTeachersByDepartment(
    const Faculty& faculty) {
    std::map<std::string, std::vector<const Teacher*>> grouped;
    std::ranges::for_each(faculty.getTeachers(), [&grouped](const std::unique_ptr<Teacher>& t) {
        if (t) {
            grouped[t->getDepartment()].push_back(t.get());
        }
    });
    return grouped;
}

std::map<ActivityType, int> SchoolAnalyticsService::classifyContactHoursByActivityType(const Faculty& faculty) {
    std::map<ActivityType, int> classification{
        {ActivityType::Lecture, 0},
        {ActivityType::Lab, 0},
        {ActivityType::Practice, 0}
    };
    std::ranges::for_each(faculty.getCourses(), [&classification](const std::unique_ptr<Course>& course) {
        if (!course) {
            return;
        }
        std::ranges::for_each(course->getActivities(), [&classification](const std::unique_ptr<CourseActivity>& act) {
            if (act) {
                classification[act->getType()] += act->calculateHours();
            }
        });
    });
    return classification;
}

std::set<std::string> SchoolAnalyticsService::getUniqueDepartments(const Faculty& faculty) {
    std::set<std::string> departments;
    std::ranges::for_each(faculty.getTeachers(), [&departments](const std::unique_ptr<Teacher>& t) {
        if (t) {
            departments.insert(t->getDepartment());
        }
    });
    return departments;
}

FacultyStatistics SchoolAnalyticsService::calculateFacultyStatistics(const Faculty& faculty) {
    const auto workloads = buildTeacherWorkloads(faculty);
    const auto departments = getUniqueDepartments(faculty);

    const int totalContact = std::accumulate(
        workloads.begin(), workloads.end(), 0,
        [](int acc, const TeacherWorkloadInfo& info) {
            return acc + info.contactHours;
        });
    const int totalSelfStudy = std::accumulate(
        workloads.begin(), workloads.end(), 0,
        [](int acc, const TeacherWorkloadInfo& info) {
            return acc + info.selfStudyHours;
        });

    const double avgContact = workloads.empty()
        ? 0.0
        : static_cast<double>(totalContact) / static_cast<double>(workloads.size());

    return FacultyStatistics{
        workloads.size(),
        faculty.getCourses().size(),
        departments.size(),
        totalContact,
        totalSelfStudy,
        avgContact
    };
}
