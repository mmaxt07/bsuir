#ifndef UNIVERSITY_BASE_H
#define UNIVERSITY_BASE_H

#include "university_exceptions.h"

#include <map>
#include <set>
#include <string>
#include <vector>

namespace univ::domain {

enum class Weekday { Monday, Tuesday, Wednesday, Thursday, Friday, Saturday };
enum class LessonKind { LK, PZ, LR };
enum class EducationForm { Budget, Paid };
enum class RequestStatus { PendingDean, PendingRector, Approved, Rejected };

struct TimeOfDay {
    int hour = 0;
    int minute = 0;
};

namespace people {
class Person;
class Student;
class Lecturer;
class Dean;
class Professor;
} // namespace people

namespace academic {
class Publication;
class Lesson;
class Schedule;
class AcademicRecord;
class Request;
class GroupTransferRequest;
class EducationFormTransferRequest;
} // namespace academic

namespace structure {
class Group;
class Department;
class Specialty;
class Faculty;
class Campus;
class University;
} // namespace structure

// ---------------- academic ----------------

namespace academic {

class AcademicRecord {
private:
    std::set<std::string> subjects_;
    std::map<std::string, std::multiset<int>> gradesBySubject_;
    std::map<std::string, int> absencesBySubject_;
    double averageGrade_ = 0.0;
    int totalAbsences_ = 0;

    void recalculateAverage() noexcept;
    void recalculateAbsences() noexcept;

public:
    AcademicRecord() = default;
    explicit AcademicRecord(const std::set<std::string>& subjects);

    void addSubject(const std::string& subject);
    void removeSubject(const std::string& subject);
    void addGrade(const std::string& subject, int grade);
    void addAbsenceHours(const std::string& subject, int hours);
    void excuseAbsenceHours(const std::string& subject, int hours);

    double averageGrade() const noexcept { return averageGrade_; }
    int totalAbsences() const noexcept { return totalAbsences_; }
    int absenceHours(const std::string& subject) const;
    const std::set<std::string>& subjects() const noexcept { return subjects_; }
    const std::multiset<int>& gradesForSubject(const std::string& subject) const;
};

class Request {
private:
    std::string topic_;
    std::string description_;
    std::string date_;
    std::string studentCard_;
    RequestStatus status_ = RequestStatus::PendingDean;
    bool approvedByDean_ = false;

    void markDeanApproved();
    void markDeanRejected();

    friend class people::Dean;

public:
    Request(std::string topic, std::string description, std::string date,
            std::string studentCard = "");
    virtual ~Request() = default;

    const std::string& topic() const noexcept { return topic_; }
    const std::string& description() const noexcept { return description_; }
    const std::string& date() const noexcept { return date_; }
    const std::string& studentCard() const noexcept { return studentCard_; }
    RequestStatus status() const noexcept { return status_; }
    bool isApprovedByDean() const noexcept { return approvedByDean_; }

    void setStudentCard(std::string studentCard);

protected:
    void setStatus(RequestStatus status) noexcept { status_ = status; }
};

class GroupTransferRequest : public Request {
private:
    std::string targetGroupNumber_;
    bool approvedByRector_ = false;

    void markRectorApproved();
    void markRectorRejected();

    friend class people::Professor;

public:
    GroupTransferRequest(std::string topic, std::string description, std::string date,
                         std::string studentCard, std::string targetGroupNumber);

    const std::string& targetGroupNumber() const noexcept { return targetGroupNumber_; }
    bool isApprovedByRector() const noexcept { return approvedByRector_; }
};

class EducationFormTransferRequest : public Request {
private:
    EducationForm targetEducationForm_ = EducationForm::Budget;
    bool approvedByRector_ = false;

    void markRectorApproved();
    void markRectorRejected();

    friend class people::Professor;

public:
    EducationFormTransferRequest(std::string topic, std::string description, std::string date,
                                 std::string studentCard, EducationForm targetEducationForm);

    EducationForm targetEducationForm() const noexcept { return targetEducationForm_; }
    bool isApprovedByRector() const noexcept { return approvedByRector_; }
};

class Publication {
private:
    std::string title_;
    int pages_ = 0;

public:
    Publication(std::string title, int pages);

    const std::string& title() const noexcept { return title_; }
    int pages() const noexcept { return pages_; }
    bool operator<(const Publication& other) const noexcept;
};

class Lesson {
private:
    std::string lecturerName_;
    LessonKind kind_ = LessonKind::LK;
    TimeOfDay startTime_;
    TimeOfDay endTime_;
    int campusNumber_ = 0;
    int roomNumber_ = 0;

public:
    Lesson(std::string lecturerName, LessonKind kind,
           TimeOfDay startTime, TimeOfDay endTime,
           int campusNumber, int roomNumber);

    const std::string& lecturerName() const noexcept { return lecturerName_; }
    LessonKind kind() const noexcept { return kind_; }
    TimeOfDay startTime() const noexcept { return startTime_; }
    TimeOfDay endTime() const noexcept { return endTime_; }
    int campusNumber() const noexcept { return campusNumber_; }
    int roomNumber() const noexcept { return roomNumber_; }
};

class Schedule {
public:
    struct WeekDay {
        std::string date;
        Weekday weekday = Weekday::Monday;
        std::vector<Lesson> lessons;
    };

private:
    std::vector<WeekDay> days_;

public:
    Schedule() = default;
    explicit Schedule(std::vector<WeekDay> days);

    const std::vector<WeekDay>& days() const noexcept { return days_; }

    void addWeekDay(const WeekDay& day);
    void addLesson(const std::string& date, Weekday weekday, const Lesson& lesson);
    void removeLesson(const std::string& date, TimeOfDay start,
                      const std::string& lecturerName = "");
    bool hasConflict(const std::string& date, const Lesson& lesson) const;
    std::vector<Lesson> lessonsForDay(Weekday day) const;
};

} // namespace academic

// ---------------- people ----------------

namespace people {

class Person {
private:
    std::string fullName_;
    int age_ = 0;

public:
    Person(std::string fullName, int age);
    virtual ~Person() = default;

    const std::string& fullName() const noexcept { return fullName_; }
    int age() const noexcept { return age_; }
    void setPersonalData(std::string fullName, int age);
};

class Student : public Person {
private:
    std::string studentCard_;
    std::string groupNumber_;
    std::string specialtyName_;
    int course_ = 1;
    EducationForm educationForm_ = EducationForm::Budget;
    bool expelled_ = false;
    academic::AcademicRecord record_;
    std::vector<academic::Request*> requests_;

    friend class structure::Group;
    friend class Dean;
    friend class Professor;
    friend class Lecturer;

public:
    Student(std::string fullName, int age, std::string studentCard,
            std::string specialtyName, int course, EducationForm educationForm,
            std::string groupNumber = "",
            academic::AcademicRecord record = {});

    const std::string& studentCard() const noexcept { return studentCard_; }
    const std::string& groupNumber() const noexcept { return groupNumber_; }
    const std::string& specialtyName() const noexcept { return specialtyName_; }
    int course() const noexcept { return course_; }
    EducationForm educationForm() const noexcept { return educationForm_; }
    bool isExpelled() const noexcept { return expelled_; }
    const academic::AcademicRecord& record() const noexcept { return record_; }
    const std::vector<academic::Request*>& requests() const noexcept { return requests_; }

    void submitRequest(academic::Request& request);
};

class Lecturer : public Person {
private:
    std::string departmentName_;
    std::string position_;
    std::string degree_;
    std::set<std::string> courses_;
    std::set<academic::Publication> publications_;

    friend class Professor;

public:
    Lecturer(std::string fullName, int age, std::string departmentName,
             std::string position, std::string degree = "",
             std::set<std::string> courses = {},
             std::set<academic::Publication> publications = {});

    const std::string& departmentName() const noexcept { return departmentName_; }
    const std::string& position() const noexcept { return position_; }
    const std::string& degree() const noexcept { return degree_; }
    const std::set<std::string>& courses() const noexcept { return courses_; }
    const std::set<academic::Publication>& publications() const noexcept { return publications_; }

    void addCourse(const std::string& course);
    void removeCourse(const std::string& course);

    void addPublication(const academic::Publication& publication);
    void removePublication(const academic::Publication& publication);
    bool hasPublication(const std::string& title) const noexcept;
    int totalPublicationPages() const noexcept;

    void recordGrade(Student& student, const std::string& subject, int grade);
    void recordAbsence(Student& student, const std::string& subject, int hours);
};

class Dean : public Person {
private:
    std::string degree_;
    std::string facultyName_;
    std::map<std::string, academic::Schedule*> weeklySchedules_;
    std::vector<academic::Request*> inboxRequests_;

    friend class Professor;

public:
    Dean(std::string fullName, int age, std::string degree = "",
         std::string facultyName = "");

    const std::string& degree() const noexcept { return degree_; }
    const std::string& facultyName() const noexcept { return facultyName_; }

    // Заявления
    void receiveRequest(academic::Request& request);
    void approveRequest(academic::Request& request);
    void rejectRequest(academic::Request& request);
    void excuseAbsences(Student& student, const std::string& subject,
                        int hours, const academic::Request& supportingRequest);

    // Недельное расписание (ключ — номер группы)
    void approveWeeklySchedule(const std::string& groupNumber, academic::Schedule& schedule);

    // Контроль успеваемости и инициативы декана
    const academic::AcademicRecord& viewAcademicRecord(const Student& student) const;
    void createGroup(structure::Specialty& specialty, structure::Group& group);
    void requestGroupDeletion(structure::Specialty& specialty,
                              structure::Group& group, Professor& rector);
    void requestExpulsion(structure::Group& group, Student& student, Professor& rector);
};

class Professor : public Person {
private:
    std::string universityName_;
    std::string title_ = "профессор";
    std::vector<academic::Request*> pendingApprovals_;

public:
    Professor(std::string fullName, int age, std::string universityName = "");

    const std::string& universityName() const noexcept { return universityName_; }
    const std::string& title() const noexcept { return title_; }
    const std::vector<academic::Request*>& pendingApprovals() const noexcept { return pendingApprovals_; }

    // Заявления наследников (согласование ректора)
    void approveGroupTransfer(academic::GroupTransferRequest& request,
                              Student& student,
                              structure::Group& sourceGroup,
                              structure::Group& targetGroup);
    void rejectGroupTransfer(academic::GroupTransferRequest& request);

    void approveEducationFormTransfer(academic::EducationFormTransferRequest& request,
                                      Student& student);
    void rejectEducationFormTransfer(academic::EducationFormTransferRequest& request);

    // Структура университета (создавать и удалять)
    void addCampus(structure::University& university, structure::Campus& campus);
    void removeCampus(structure::University& university, int campusNumber);
    void addFaculty(structure::Campus& campus, structure::Faculty& faculty);
    void removeFaculty(structure::Campus& campus, const std::string& facultyName);
    void addSpecialty(structure::Faculty& faculty, structure::Specialty& specialty);
    void removeSpecialty(structure::Faculty& faculty, const std::string& specialtyName);
    void addGroup(structure::Specialty& specialty, structure::Group& group);
    void removeGroup(structure::Specialty& specialty, const std::string& groupNumber);
    void approveGroupDeletion(structure::Specialty& specialty, structure::Group& group);

    // Назначение руководства и кураторов
    void appointDean(structure::Faculty& faculty, Dean& dean);
    void assignCurator(structure::Group& group, const Lecturer& curator);

    // Студенты (зачислять, отчислять, переводить)
    void enrollStudent(structure::Group& group, Student& student);
    void expelStudent(structure::Group& group, Student& student);
    void transferStudent(Student& student, structure::Group& source,
                         structure::Group& destination);
    void changeEducationForm(Student& student, EducationForm form);
    void setStudentCourse(Student& student, int course);

    // Преподаватели (нанимать, увольнять, обновлять)
    void hireLecturer(structure::Department& department, Lecturer& lecturer);
    void dismissLecturer(structure::Department& department, const std::string& fullName);
    void updateLecturer(Lecturer& lecturer, std::string position, std::string degree);
};

} // namespace people

// ---------------- structure ----------------

namespace structure {

class Group {
private:
    std::string number_;
    const people::Lecturer* curator_ = nullptr;
    std::set<people::Student*> students_;

public:
    explicit Group(std::string number, const people::Lecturer* curator = nullptr);

    const std::string& number() const noexcept { return number_; }
    const people::Lecturer* curator() const noexcept { return curator_; }
    const std::set<people::Student*>& students() const noexcept { return students_; }

    void setCurator(const people::Lecturer* curator) noexcept { curator_ = curator; }
    void addStudent(people::Student& student);
    void removeStudent(people::Student& student);
    void clearStudents();
    bool contains(const people::Student& student) const noexcept;
};

class Department {
private:
    std::string name_;
    std::set<people::Lecturer*> lecturers_;

public:
    explicit Department(std::string name);

    const std::string& name() const noexcept { return name_; }
    const std::set<people::Lecturer*>& lecturers() const noexcept { return lecturers_; }

    void addLecturer(people::Lecturer& lecturer);
    void removeLecturer(const std::string& fullName);
    bool contains(const people::Lecturer& lecturer) const noexcept;
};

class Specialty {
private:
    std::string name_;
    std::string departmentName_;
    std::set<Group*> groups_;

public:
    Specialty(std::string name, std::string departmentName);

    const std::string& name() const noexcept { return name_; }
    const std::string& departmentName() const noexcept { return departmentName_; }
    const std::set<Group*>& groups() const noexcept { return groups_; }

    void addGroup(Group& group);
    void removeGroup(const std::string& groupNumber);
    Group* findGroup(const std::string& groupNumber) const noexcept;
};

class Faculty {
private:
    std::string name_;
    const people::Dean* dean_ = nullptr;
    std::set<Specialty*> specialties_;

public:
    explicit Faculty(std::string name, const people::Dean* dean = nullptr);

    const std::string& name() const noexcept { return name_; }
    const people::Dean* dean() const noexcept { return dean_; }
    const std::set<Specialty*>& specialties() const noexcept { return specialties_; }

    void setDean(const people::Dean* dean) noexcept { dean_ = dean; }
    void addSpecialty(Specialty& specialty);
    void removeSpecialty(const std::string& specialtyName);
    Specialty* findSpecialty(const std::string& specialtyName) const noexcept;
};

class Campus {
private:
    int number_ = 0;
    std::set<Faculty*> faculties_;

public:
    explicit Campus(int number);

    int number() const noexcept { return number_; }
    const std::set<Faculty*>& faculties() const noexcept { return faculties_; }

    void addFaculty(Faculty& faculty);
    void removeFaculty(const std::string& facultyName);
    Faculty* findFaculty(const std::string& facultyName) const noexcept;
};

class University {
private:
    std::string name_;
    const people::Professor* rector_ = nullptr;
    std::set<Campus*> campuses_;

public:
    University(std::string name, const people::Professor* rector = nullptr);

    const std::string& name() const noexcept { return name_; }
    const people::Professor* rector() const noexcept { return rector_; }
    const std::set<Campus*>& campuses() const noexcept { return campuses_; }

    void addCampus(Campus& campus);
    void removeCampus(int campusNumber);
    Campus* findCampus(int campusNumber) const noexcept;
};

} // namespace structure

} // namespace univ::domain

#endif // UNIVERSITY_BASE_H