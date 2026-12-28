#include "university_base.h"

#include <algorithm>
#include <cctype>
#include <utility>

namespace univ::domain
{

    namespace
    {

        using namespace univ::exceptions;

        bool isExactDigits(const std::string &value, std::size_t length)
        {
            if (value.size() != length)
            {
                return false;
            }
            return std::all_of(value.begin(), value.end(), [](unsigned char ch)
                               { return std::isdigit(ch) != 0; });
        }

        void validateNotEmpty(const std::string &value, const std::string &fieldName)
        {
            if (value.empty())
            {
                throw InvalidNameException(fieldName + " не может быть пустым");
            }
        }

        void validateAge(int age)
        {
            if (age < 16 || age > 120)
            {
                throw InvalidAgeException("Некорректный возраст: " + std::to_string(age));
            }
        }

        void validateTime(const TimeOfDay &time)
        {
            if (time.hour < 0 || time.hour > 23 || time.minute < 0 || time.minute > 59)
            {
                throw InvalidLessonTimeException("Некорректное время занятия");
            }
        }

        int toMinutes(const TimeOfDay &time) noexcept
        {
            return time.hour * 60 + time.minute;
        }

        bool sameTime(const TimeOfDay &a, const TimeOfDay &b) noexcept
        {
            return a.hour == b.hour && a.minute == b.minute;
        }

        bool timesOverlap(const TimeOfDay &startA, const TimeOfDay &endA,
                          const TimeOfDay &startB, const TimeOfDay &endB) noexcept
        {
            return toMinutes(startA) < toMinutes(endB) &&
                   toMinutes(startB) < toMinutes(endA);
        }

        void validateCourse(int course)
        {
            if (course < 1 || course > 5)
            {
                throw InvalidCourseException("Курс обучения должен быть в диапазоне 1–5");
            }
        }

        void validatePositive(int value, const std::string &fieldName)
        {
            if (value <= 0)
            {
                throw InvalidBuildingNumberException(fieldName + " должен быть положительным");
            }
        }

        void validateRoomNumber(int roomNumber)
        {
            if (roomNumber <= 0)
            {
                throw InvalidRoomNumberException("Номер аудитории должен быть положительным");
            }
        }

        void validateGrade(int grade)
        {
            if (grade < 1 || grade > 10)
            {
                throw InvalidGradeException("Оценка должна быть в диапазоне 1–10");
            }
        }

        void validateAbsenceHours(int hours)
        {
            if (hours <= 0)
            {
                throw InvalidAbsenceHoursException("Количество часов пропуска должно быть положительным");
            }
        }

    } // namespace

    // ---------------- academic::AcademicRecord ----------------

    namespace academic
    {

        AcademicRecord::AcademicRecord(const std::set<std::string> &subjects)
            : subjects_(subjects)
        {
            for (const auto &subject : subjects_)
            {
                validateNotEmpty(subject, "Название предмета");
                gradesBySubject_.emplace(subject, std::multiset<int>{});
                absencesBySubject_.emplace(subject, 0);
            }
        }

        void AcademicRecord::recalculateAverage() noexcept
        {
            double sum = 0.0;
            std::size_t count = 0;
            for (const auto &[subject, grades] : gradesBySubject_)
            {
                (void)subject;
                for (int grade : grades)
                {
                    sum += grade;
                    ++count;
                }
            }
            averageGrade_ = (count == 0) ? 0.0 : (sum / static_cast<double>(count));
        }

        void AcademicRecord::recalculateAbsences() noexcept
        {
            totalAbsences_ = 0;
            for (const auto &[subject, hours] : absencesBySubject_)
            {
                (void)subject;
                totalAbsences_ += hours;
            }
        }

        void AcademicRecord::addSubject(const std::string &subject)
        {
            validateNotEmpty(subject, "Название предмета");
            subjects_.insert(subject);
            if (gradesBySubject_.find(subject) == gradesBySubject_.end())
            {
                gradesBySubject_.emplace(subject, std::multiset<int>{});
            }
            if (absencesBySubject_.find(subject) == absencesBySubject_.end())
            {
                absencesBySubject_.emplace(subject, 0);
            }
        }

        void AcademicRecord::removeSubject(const std::string &subject)
        {
            if (subjects_.erase(subject) == 0)
            {
                throw SubjectNotFoundException("Предмет не найден: " + subject);
            }
            gradesBySubject_.erase(subject);
            absencesBySubject_.erase(subject);
            recalculateAverage();
            recalculateAbsences();
        }

        void AcademicRecord::addGrade(const std::string &subject, int grade)
        {
            validateGrade(grade);
            auto it = gradesBySubject_.find(subject);
            if (it == gradesBySubject_.end())
            {
                throw SubjectNotFoundException("Предмет не найден в аттестате: " + subject);
            }
            it->second.insert(grade);
            recalculateAverage();
        }

        void AcademicRecord::addAbsenceHours(const std::string &subject, int hours)
        {
            validateAbsenceHours(hours);
            auto it = absencesBySubject_.find(subject);
            if (it == absencesBySubject_.end())
            {
                throw SubjectNotFoundException("Предмет не найден в аттестате: " + subject);
            }
            it->second += hours;
            recalculateAbsences();
        }

        void AcademicRecord::excuseAbsenceHours(const std::string &subject, int hours)
        {
            validateAbsenceHours(hours);
            auto it = absencesBySubject_.find(subject);
            if (it == absencesBySubject_.end())
            {
                throw SubjectNotFoundException("Предмет не найден в аттестате: " + subject);
            }
            it->second = std::max(0, it->second - hours);
            recalculateAbsences();
        }

        int AcademicRecord::absenceHours(const std::string &subject) const
        {
            auto it = absencesBySubject_.find(subject);
            if (it == absencesBySubject_.end())
            {
                throw SubjectNotFoundException("Предмет не найден в аттестате: " + subject);
            }
            return it->second;
        }

        const std::multiset<int> &AcademicRecord::gradesForSubject(const std::string &subject) const
        {
            auto it = gradesBySubject_.find(subject);
            if (it == gradesBySubject_.end())
            {
                throw SubjectNotFoundException("Предмет не найден в аттестате: " + subject);
            }
            return it->second;
        }

        // ---------------- academic::Request ----------------

        Request::Request(std::string topic, std::string description, std::string date,
                         std::string studentCard)
            : topic_(std::move(topic)),
              description_(std::move(description)),
              date_(std::move(date)),
              studentCard_(std::move(studentCard))
        {
            if (topic_.empty() || date_.empty())
            {
                throw InvalidRequestException("Тема и дата заявления не могут быть пустыми");
            }
        }

        void Request::setStudentCard(std::string studentCard)
        {
            studentCard_ = std::move(studentCard);
        }

        void Request::markDeanApproved()
        {
            if (status_ == RequestStatus::Approved || status_ == RequestStatus::Rejected)
            {
                throw RequestAlreadyProcessedException("Заявление уже рассмотрено");
            }
            approvedByDean_ = true;
            status_ = RequestStatus::Approved;
        }

        void Request::markDeanRejected()
        {
            if (status_ == RequestStatus::Approved || status_ == RequestStatus::Rejected)
            {
                throw RequestAlreadyProcessedException("Заявление уже рассмотрено");
            }
            approvedByDean_ = false;
            status_ = RequestStatus::Rejected;
        }

        // ---------------- academic::GroupTransferRequest ----------------

        GroupTransferRequest::GroupTransferRequest(std::string topic, std::string description,
                                                   std::string date, std::string studentCard,
                                                   std::string targetGroupNumber)
            : Request(std::move(topic), std::move(description), std::move(date), std::move(studentCard)),
              targetGroupNumber_(std::move(targetGroupNumber))
        {
            if (targetGroupNumber_.empty())
            {
                throw InvalidRequestException("Для перевода в другую группу необходимо указать целевую группу");
            }
            setStatus(RequestStatus::PendingRector);
        }

        void GroupTransferRequest::markRectorApproved()
        {
            if (status() == RequestStatus::Approved || status() == RequestStatus::Rejected)
            {
                throw RequestAlreadyProcessedException("Заявление уже рассмотрено");
            }
            approvedByRector_ = true;
            setStatus(RequestStatus::Approved);
        }

        void GroupTransferRequest::markRectorRejected()
        {
            if (status() == RequestStatus::Approved || status() == RequestStatus::Rejected)
            {
                throw RequestAlreadyProcessedException("Заявление уже рассмотрено");
            }
            approvedByRector_ = false;
            setStatus(RequestStatus::Rejected);
        }

        // ---------------- academic::EducationFormTransferRequest ----------------

        EducationFormTransferRequest::EducationFormTransferRequest(
            std::string topic, std::string description, std::string date,
            std::string studentCard, EducationForm targetEducationForm)
            : Request(std::move(topic), std::move(description), std::move(date), std::move(studentCard)),
              targetEducationForm_(targetEducationForm)
        {
            setStatus(RequestStatus::PendingRector);
        }

        void EducationFormTransferRequest::markRectorApproved()
        {
            if (status() == RequestStatus::Approved || status() == RequestStatus::Rejected)
            {
                throw RequestAlreadyProcessedException("Заявление уже рассмотрено");
            }
            approvedByRector_ = true;
            setStatus(RequestStatus::Approved);
        }

        void EducationFormTransferRequest::markRectorRejected()
        {
            if (status() == RequestStatus::Approved || status() == RequestStatus::Rejected)
            {
                throw RequestAlreadyProcessedException("Заявление уже рассмотрено");
            }
            approvedByRector_ = false;
            setStatus(RequestStatus::Rejected);
        }

        // ---------------- academic::Publication ----------------

        Publication::Publication(std::string title, int pages)
            : title_(std::move(title)), pages_(pages)
        {
            if (title_.empty() || pages_ <= 0)
            {
                throw InvalidPublicationException("Некорректные данные научной статьи");
            }
        }

        bool Publication::operator<(const Publication &other) const noexcept
        {
            if (title_ != other.title_)
            {
                return title_ < other.title_;
            }
            return pages_ < other.pages_;
        }

        // ---------------- academic::Lesson ----------------

        Lesson::Lesson(std::string lecturerName, LessonKind kind,
                       TimeOfDay startTime, TimeOfDay endTime,
                       int campusNumber, int roomNumber)
            : lecturerName_(std::move(lecturerName)),
              kind_(kind),
              startTime_(startTime),
              endTime_(endTime),
              campusNumber_(campusNumber),
              roomNumber_(roomNumber)
        {
            validateNotEmpty(lecturerName_, "Имя преподавателя");
            validateTime(startTime_);
            validateTime(endTime_);
            if (toMinutes(endTime_) <= toMinutes(startTime_))
            {
                throw InvalidLessonTimeException("Время окончания должно быть позже времени начала");
            }
            validatePositive(campusNumber_, "Номер корпуса");
            validateRoomNumber(roomNumber_);
        }

        // ---------------- academic::Schedule ----------------

        Schedule::Schedule(std::vector<WeekDay> days)
            : days_(std::move(days)) {}

        void Schedule::addWeekDay(const WeekDay &day)
        {
            for (auto &existing : days_)
            {
                if (existing.date == day.date && existing.weekday == day.weekday)
                {
                    for (const auto &lesson : day.lessons)
                    {
                        addLesson(day.date, day.weekday, lesson);
                    }
                    return;
                }
            }
            days_.push_back(day);
        }

        void Schedule::addLesson(const std::string &date, Weekday weekday, const Lesson &lesson)
        {
            if (hasConflict(date, lesson))
            {
                throw ScheduleConflictException("Обнаружен конфликт в расписании");
            }
            for (auto &day : days_)
            {
                if (day.date == date && day.weekday == weekday)
                {
                    day.lessons.push_back(lesson);
                    return;
                }
            }
            WeekDay newDay;
            newDay.date = date;
            newDay.weekday = weekday;
            newDay.lessons.push_back(lesson);
            days_.push_back(std::move(newDay));
        }

        void Schedule::removeLesson(const std::string &date, TimeOfDay start,
                                    const std::string &lecturerName)
        {
            for (auto &day : days_)
            {
                if (day.date != date)
                {
                    continue;
                }
                auto &lessons = day.lessons;
                lessons.erase(
                    std::remove_if(lessons.begin(), lessons.end(), [&](const Lesson &item)
                                   {
                bool match = sameTime(item.startTime(), start);
                if (!lecturerName.empty()) {
                    match = match && (item.lecturerName() == lecturerName);
                }
                return match; }),
                    lessons.end());
            }
        }

        bool Schedule::hasConflict(const std::string &date, const Lesson &lesson) const
        {
            for (const auto &day : days_)
            {
                if (day.date != date)
                {
                    continue;
                }
                for (const auto &existing : day.lessons)
                {
                    if (timesOverlap(existing.startTime(), existing.endTime(),
                                     lesson.startTime(), lesson.endTime()))
                    {
                        if ((existing.campusNumber() == lesson.campusNumber() &&
                             existing.roomNumber() == lesson.roomNumber()) ||
                            existing.lecturerName() == lesson.lecturerName())
                        {
                            return true;
                        }
                    }
                }
            }
            return false;
        }

        std::vector<Lesson> Schedule::lessonsForDay(Weekday day) const
        {
            std::vector<Lesson> result;
            for (const auto &entry : days_)
            {
                if (entry.weekday == day)
                {
                    result.insert(result.end(), entry.lessons.begin(), entry.lessons.end());
                }
            }
            return result;
        }

    } // namespace academic

    // ---------------- people::Person ----------------

    namespace people
    {

        Person::Person(std::string fullName, int age)
            : fullName_(std::move(fullName)), age_(age)
        {
            validateNotEmpty(fullName_, "ФИО");
            validateAge(age_);
        }

        void Person::setPersonalData(std::string fullName, int age)
        {
            validateNotEmpty(fullName, "ФИО");
            validateAge(age);
            fullName_ = std::move(fullName);
            age_ = age;
        }

        // ---------------- people::Student ----------------

        Student::Student(std::string fullName, int age, std::string studentCard,
                         std::string specialtyName, int course, EducationForm educationForm,
                         std::string groupNumber, academic::AcademicRecord record)
            : Person(std::move(fullName), age),
              studentCard_(std::move(studentCard)),
              groupNumber_(std::move(groupNumber)),
              specialtyName_(std::move(specialtyName)),
              course_(course),
              educationForm_(educationForm),
              record_(std::move(record))
        {
            if (!isExactDigits(studentCard_, 8))
            {
                throw InvalidStudentCardException("Номер студенческого билета должен состоять из 8 цифр");
            }
            validateNotEmpty(specialtyName_, "Название специальности");
            validateCourse(course_);
        }

        void Student::submitRequest(academic::Request &request)
        {
            if (expelled_)
            {
                throw StudentExpelledException("Отчисленный студент не может подавать заявления");
            }
            if (!request.studentCard().empty() && request.studentCard() != studentCard_)
            {
                throw InvalidRequestException("Заявление принадлежит другому студенту");
            }
            request.setStudentCard(studentCard_);
            requests_.push_back(&request);
        }

        // ---------------- people::Lecturer ----------------

        Lecturer::Lecturer(std::string fullName, int age, std::string departmentName,
                           std::string position, std::string degree,
                           std::set<std::string> courses,
                           std::set<academic::Publication> publications)
            : Person(std::move(fullName), age),
              departmentName_(std::move(departmentName)),
              position_(std::move(position)),
              degree_(std::move(degree)),
              courses_(std::move(courses)),
              publications_(std::move(publications))
        {
            validateNotEmpty(departmentName_, "Название кафедры");
            if (position_.empty())
            {
                throw InvalidLecturerPositionException("Должность преподавателя не может быть пустой");
            }
        }

        void Lecturer::addCourse(const std::string &course)
        {
            validateNotEmpty(course, "Название курса");
            courses_.insert(course);
        }

        void Lecturer::removeCourse(const std::string &course)
        {
            courses_.erase(course);
        }

        void Lecturer::addPublication(const academic::Publication &publication)
        {
            publications_.insert(publication);
        }

        void Lecturer::removePublication(const academic::Publication &publication)
        {
            publications_.erase(publication);
        }

        bool Lecturer::hasPublication(const std::string &title) const noexcept
        {
            for (const auto &pub : publications_)
            {
                if (pub.title() == title)
                {
                    return true;
                }
            }
            return false;
        }

        int Lecturer::totalPublicationPages() const noexcept
        {
            int total = 0;
            for (const auto &pub : publications_)
            {
                total += pub.pages();
            }
            return total;
        }

        void Lecturer::recordGrade(Student &student, const std::string &subject, int grade)
        {
            if (student.expelled_)
            {
                throw StudentExpelledException("Нельзя выставить оценку отчисленному студенту");
            }
            student.record_.addGrade(subject, grade);
        }

        void Lecturer::recordAbsence(Student &student, const std::string &subject, int hours)
        {
            if (student.expelled_)
            {
                throw StudentExpelledException("Нельзя выставить пропуск отчисленному студенту");
            }
            student.record_.addAbsenceHours(subject, hours);
        }

        // ---------------- people::Dean ----------------

        Dean::Dean(std::string fullName, int age, std::string degree, std::string facultyName)
            : Person(std::move(fullName), age),
              degree_(std::move(degree)),
              facultyName_(std::move(facultyName)) {}

        void Dean::receiveRequest(academic::Request &request)
        {
            inboxRequests_.push_back(&request);
        }

        void Dean::approveRequest(academic::Request &request)
        {
            if (request.studentCard().empty())
            {
                throw MissingRequestException("В заявлении не указан номер студенческого билета");
            }
            request.markDeanApproved();
            if (std::find(inboxRequests_.begin(), inboxRequests_.end(), &request) == inboxRequests_.end())
            {
                inboxRequests_.push_back(&request);
            }
        }

        void Dean::rejectRequest(academic::Request &request)
        {
            request.markDeanRejected();
        }

        void Dean::excuseAbsences(Student &student, const std::string &subject,
                                  int hours, const academic::Request &supportingRequest)
        {
            if (student.expelled_)
            {
                throw StudentExpelledException("Нельзя снять пропуски отчисленному студенту");
            }
            if (supportingRequest.studentCard() != student.studentCard())
            {
                throw InvalidRequestException("Заявление относится к другому студенту");
            }
            if (!supportingRequest.isApprovedByDean())
            {
                throw DeanApprovalRequiredException("Заявление должно быть одобрено деканом");
            }
            student.record_.excuseAbsenceHours(subject, hours);
        }

        void Dean::approveWeeklySchedule(const std::string &groupNumber, academic::Schedule &schedule)
        {
            validateNotEmpty(groupNumber, "Номер группы");
            weeklySchedules_[groupNumber] = &schedule;
        }

        const academic::AcademicRecord &Dean::viewAcademicRecord(const Student &student) const
        {
            return student.record_;
        }

        void Dean::createGroup(structure::Specialty &specialty, structure::Group &group)
        {
            specialty.addGroup(group);
        }

        void Dean::requestGroupDeletion(structure::Specialty &specialty,
                                        structure::Group &group, Professor &rector)
        {
            rector.approveGroupDeletion(specialty, group);
        }

        void Dean::requestExpulsion(structure::Group &group, Student &student, Professor &rector)
        {
            if (student.record_.totalAbsences() <= 72)
            {
                throw UnauthorizedOperationException(
                    "Основание для отчисления возникает при более чем 72 часах пропуска");
            }
            if (!group.contains(student))
            {
                throw GroupNotFoundException("Студент не состоит в указанной группе");
            }
            rector.expelStudent(group, student);
        }

        // ---------------- people::Professor ----------------

        Professor::Professor(std::string fullName, int age, std::string universityName)
            : Person(std::move(fullName), age),
              universityName_(std::move(universityName)) {}

        void Professor::approveGroupTransfer(academic::GroupTransferRequest &request,
                                             Student &student,
                                             structure::Group &sourceGroup,
                                             structure::Group &targetGroup)
        {
            if (request.studentCard() != student.studentCard())
            {
                throw InvalidRequestException("Заявление принадлежит другому студенту");
            }
            request.markRectorApproved();
            pendingApprovals_.push_back(&request);
            transferStudent(student, sourceGroup, targetGroup);
        }

        void Professor::rejectGroupTransfer(academic::GroupTransferRequest &request)
        {
            request.markRectorRejected();
        }

        void Professor::approveEducationFormTransfer(academic::EducationFormTransferRequest &request,
                                                     Student &student)
        {
            if (request.studentCard() != student.studentCard())
            {
                throw InvalidRequestException("Заявление принадлежит другому студенту");
            }
            request.markRectorApproved();
            pendingApprovals_.push_back(&request);
            changeEducationForm(student, request.targetEducationForm());
        }

        void Professor::rejectEducationFormTransfer(academic::EducationFormTransferRequest &request)
        {
            request.markRectorRejected();
        }

        void Professor::addCampus(structure::University &university, structure::Campus &campus)
        {
            university.addCampus(campus);
        }

        void Professor::removeCampus(structure::University &university, int campusNumber)
        {
            university.removeCampus(campusNumber);
        }

        void Professor::addFaculty(structure::Campus &campus, structure::Faculty &faculty)
        {
            campus.addFaculty(faculty);
        }

        void Professor::removeFaculty(structure::Campus &campus, const std::string &facultyName)
        {
            campus.removeFaculty(facultyName);
        }

        void Professor::addSpecialty(structure::Faculty &faculty, structure::Specialty &specialty)
        {
            faculty.addSpecialty(specialty);
        }

        void Professor::removeSpecialty(structure::Faculty &faculty, const std::string &specialtyName)
        {
            faculty.removeSpecialty(specialtyName);
        }

        void Professor::addGroup(structure::Specialty &specialty, structure::Group &group)
        {
            specialty.addGroup(group);
        }

        void Professor::removeGroup(structure::Specialty &specialty, const std::string &groupNumber)
        {
            specialty.removeGroup(groupNumber);
        }

        void Professor::approveGroupDeletion(structure::Specialty &specialty, structure::Group &group)
        {
            for (Student *student : group.students())
            {
                if (student != nullptr && student->groupNumber_ == group.number())
                {
                    student->groupNumber_.clear();
                }
            }
            group.clearStudents();
            group.setCurator(nullptr);
            specialty.removeGroup(group.number());
        }

        void Professor::appointDean(structure::Faculty &faculty, Dean &dean)
        {
            faculty.setDean(&dean);
            dean.facultyName_ = faculty.name();
        }

        void Professor::assignCurator(structure::Group &group, const Lecturer &curator)
        {
            group.setCurator(&curator);
        }

        void Professor::enrollStudent(structure::Group &group, Student &student)
        {
            if (student.expelled_)
            {
                throw StudentExpelledException("Нельзя зачислить уже отчисленного студента");
            }
            group.addStudent(student);
        }

        void Professor::expelStudent(structure::Group &group, Student &student)
        {
            group.removeStudent(student);
            student.expelled_ = true;
        }

        void Professor::transferStudent(Student &student, structure::Group &source,
                                        structure::Group &destination)
        {
            if (student.expelled_)
            {
                throw StudentExpelledException("Нельзя перевести отчисленного студента");
            }
            if (&source == &destination)
            {
                throw GroupTransferException("Студент уже состоит в указанной группе");
            }
            source.removeStudent(student);
            destination.addStudent(student);
        }

        void Professor::changeEducationForm(Student &student, EducationForm form)
        {
            if (student.expelled_)
            {
                throw StudentExpelledException("Нельзя изменить форму обучения отчисленному студенту");
            }
            student.educationForm_ = form;
        }

        void Professor::setStudentCourse(Student &student, int course)
        {
            if (student.expelled_)
            {
                throw StudentExpelledException("Нельзя изменить курс отчисленному студенту");
            }
            validateCourse(course);
            student.course_ = course;
        }

        void Professor::hireLecturer(structure::Department &department, Lecturer &lecturer)
        {
            department.addLecturer(lecturer);
            lecturer.departmentName_ = department.name();
        }

        void Professor::dismissLecturer(structure::Department &department, const std::string &fullName)
        {
            department.removeLecturer(fullName);
        }

        void Professor::updateLecturer(Lecturer &lecturer, std::string position, std::string degree)
        {
            if (position.empty())
            {
                throw InvalidLecturerPositionException("Должность преподавателя не может быть пустой");
            }
            lecturer.position_ = std::move(position);
            lecturer.degree_ = std::move(degree);
        }

    } // namespace people

    // ---------------- structure::Group ----------------

    namespace structure
    {

        Group::Group(std::string number, const people::Lecturer *curator)
            : number_(std::move(number)), curator_(curator)
        {
            if (!isExactDigits(number_, 6))
            {
                throw InvalidGroupNumberException("Номер группы должен состоять из 6 цифр");
            }
        }

        void Group::addStudent(people::Student &student)
        {
            if (!students_.insert(&student).second)
            {
                throw StudentAlreadyExistsException("Студент уже состоит в группе " + number_);
            }
            student.groupNumber_ = number_;
        }

        void Group::removeStudent(people::Student &student)
        {
            if (students_.erase(&student) == 0)
            {
                throw StudentNotFoundException("Студент не найден в группе " + number_);
            }
            if (student.groupNumber_ == number_)
            {
                student.groupNumber_.clear();
            }
        }

        void Group::clearStudents()
        {
            students_.clear();
        }

        bool Group::contains(const people::Student &student) const noexcept
        {
            return students_.find(const_cast<people::Student *>(&student)) != students_.end();
        }

        // ---------------- structure::Department ----------------

        Department::Department(std::string name)
            : name_(std::move(name))
        {
            validateNotEmpty(name_, "Название кафедры");
        }

        void Department::addLecturer(people::Lecturer &lecturer)
        {
            if (!lecturers_.insert(&lecturer).second)
            {
                throw LecturerAlreadyExistsException("Преподаватель уже работает на кафедре " + name_);
            }
        }

        void Department::removeLecturer(const std::string &fullName)
        {
            for (auto it = lecturers_.begin(); it != lecturers_.end(); ++it)
            {
                if (*it != nullptr && (*it)->fullName() == fullName)
                {
                    lecturers_.erase(it);
                    return;
                }
            }
            throw LecturerNotFoundException("Преподаватель не найден на кафедре " + name_);
        }

        bool Department::contains(const people::Lecturer &lecturer) const noexcept
        {
            return lecturers_.find(const_cast<people::Lecturer *>(&lecturer)) != lecturers_.end();
        }

        // ---------------- structure::Specialty ----------------

        Specialty::Specialty(std::string name, std::string departmentName)
            : name_(std::move(name)), departmentName_(std::move(departmentName))
        {
            validateNotEmpty(name_, "Название специальности");
            validateNotEmpty(departmentName_, "Название кафедры");
        }

        void Specialty::addGroup(Group &group)
        {
            if (!groups_.insert(&group).second)
            {
                throw GroupAlreadyExistsException("Группа уже добавлена в специальность " + name_);
            }
        }

        void Specialty::removeGroup(const std::string &groupNumber)
        {
            for (auto it = groups_.begin(); it != groups_.end(); ++it)
            {
                if (*it != nullptr && (*it)->number() == groupNumber)
                {
                    groups_.erase(it);
                    return;
                }
            }
            throw GroupNotFoundException("Группа не найдена в специальности " + name_);
        }

        Group *Specialty::findGroup(const std::string &groupNumber) const noexcept
        {
            for (Group *group : groups_)
            {
                if (group != nullptr && group->number() == groupNumber)
                {
                    return group;
                }
            }
            return nullptr;
        }

        // ---------------- structure::Faculty ----------------

        Faculty::Faculty(std::string name, const people::Dean *dean)
            : name_(std::move(name)), dean_(dean)
        {
            validateNotEmpty(name_, "Название факультета");
        }

        void Faculty::addSpecialty(Specialty &specialty)
        {
            specialties_.insert(&specialty);
        }

        void Faculty::removeSpecialty(const std::string &specialtyName)
        {
            for (auto it = specialties_.begin(); it != specialties_.end(); ++it)
            {
                if (*it != nullptr && (*it)->name() == specialtyName)
                {
                    specialties_.erase(it);
                    return;
                }
            }
        }

        Specialty *Faculty::findSpecialty(const std::string &specialtyName) const noexcept
        {
            for (Specialty *specialty : specialties_)
            {
                if (specialty != nullptr && specialty->name() == specialtyName)
                {
                    return specialty;
                }
            }
            return nullptr;
        }

        // ---------------- structure::Campus ----------------

        Campus::Campus(int number)
            : number_(number)
        {
            validatePositive(number_, "Номер корпуса");
        }

        void Campus::addFaculty(Faculty &faculty)
        {
            faculties_.insert(&faculty);
        }

        void Campus::removeFaculty(const std::string &facultyName)
        {
            for (auto it = faculties_.begin(); it != faculties_.end(); ++it)
            {
                if (*it != nullptr && (*it)->name() == facultyName)
                {
                    faculties_.erase(it);
                    return;
                }
            }
        }

        Faculty *Campus::findFaculty(const std::string &facultyName) const noexcept
        {
            for (Faculty *faculty : faculties_)
            {
                if (faculty != nullptr && faculty->name() == facultyName)
                {
                    return faculty;
                }
            }
            return nullptr;
        }

        // ---------------- structure::University ----------------

        University::University(std::string name, const people::Professor *rector)
            : name_(std::move(name)), rector_(rector)
        {
            validateNotEmpty(name_, "Название университета");
        }

        void University::addCampus(Campus &campus)
        {
            campuses_.insert(&campus);
        }

        void University::removeCampus(int campusNumber)
        {
            for (auto it = campuses_.begin(); it != campuses_.end(); ++it)
            {
                if (*it != nullptr && (*it)->number() == campusNumber)
                {
                    campuses_.erase(it);
                    return;
                }
            }
            throw FacultyNotFoundException("Корпус не найден: " + std::to_string(campusNumber));
        }

        Campus *University::findCampus(int campusNumber) const noexcept
        {
            for (Campus *campus : campuses_)
            {
                if (campus != nullptr && campus->number() == campusNumber)
                {
                    return campus;
                }
            }
            return nullptr;
        }

    } // namespace structure

} // namespace univ::domain