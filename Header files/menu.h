#ifndef MENU_H
#define MENU_H

class Faculty;
class Course;

void runMainMenu(Faculty& faculty);

void showTeachersSubmenu(Faculty& faculty);
void showCoursesSubmenu(Faculty& faculty);
void showCourseDetailsSubmenu(const Faculty& faculty, Course* course);
void showAnalyticsSubmenu(const Faculty& faculty);

void handleAddTeacher(Faculty& faculty);
void handleRemoveTeacher(Faculty& faculty);
void handleFindTeacherByDepartment(const Faculty& faculty);
void handleCreateCourse(Faculty& faculty);
void handleRemoveCourse(Faculty& faculty);
void handleFindCourseByTitle(const Faculty& faculty);
void handleAssignTeacherToCourse(const Faculty& faculty, Course* course);
void handleRemoveTeacherFromCourse(const Faculty& faculty, Course* course);
void handleAddActivityToCourse(const Faculty& faculty, Course* course);
void handleRemoveActivitiesByType(const Faculty& faculty, Course* course);

void handleManualSave(const Faculty& faculty);
void handleManualLoad(Faculty& faculty);
void handleExportReport(const Faculty& faculty);
void handleViewLog();

#endif
