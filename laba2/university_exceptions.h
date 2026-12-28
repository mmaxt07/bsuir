#ifndef UNIVERSITY_EXCEPTIONS_H
#define UNIVERSITY_EXCEPTIONS_H

#include <stdexcept>
#include <string>

namespace univ::exceptions {

// Базовое исключение предметной области университета
class UniversityException : public std::runtime_error {
public:
    explicit UniversityException(const std::string& message)
        : std::runtime_error(message) {}
};

// Ошибки валидации персональных и структурных данных
class InvalidNameException : public UniversityException {
    using UniversityException::UniversityException;
};

class InvalidAgeException : public UniversityException {
    using UniversityException::UniversityException;
};

class InvalidStudentCardException : public UniversityException {
    using UniversityException::UniversityException;
};

class InvalidGroupNumberException : public UniversityException {
    using UniversityException::UniversityException;
};

class InvalidCourseException : public UniversityException {
    using UniversityException::UniversityException;
};

class InvalidBuildingNumberException : public UniversityException {
    using UniversityException::UniversityException;
};

class InvalidRoomNumberException : public UniversityException {
    using UniversityException::UniversityException;
};

class InvalidLecturerPositionException : public UniversityException {
    using UniversityException::UniversityException;
};

class InvalidPublicationException : public UniversityException {
    using UniversityException::UniversityException;
};

class InvalidGradeException : public UniversityException {
    using UniversityException::UniversityException;
};

class InvalidAbsenceHoursException : public UniversityException {
    using UniversityException::UniversityException;
};

class InvalidLessonTimeException : public UniversityException {
    using UniversityException::UniversityException;
};

// Ошибки поиска и отсутствия сущностей
class StudentNotFoundException : public UniversityException {
    using UniversityException::UniversityException;
};

class LecturerNotFoundException : public UniversityException {
    using UniversityException::UniversityException;
};

class GroupNotFoundException : public UniversityException {
    using UniversityException::UniversityException;
};

class DepartmentNotFoundException : public UniversityException {
    using UniversityException::UniversityException;
};

class SpecialtyNotFoundException : public UniversityException {
    using UniversityException::UniversityException;
};

class FacultyNotFoundException : public UniversityException {
    using UniversityException::UniversityException;
};

class CampusNotFoundException : public UniversityException {
    using UniversityException::UniversityException;
};

class SubjectNotFoundException : public UniversityException {
    using UniversityException::UniversityException;
};

// Ошибки дублирования и состояния
class StudentAlreadyExistsException : public UniversityException {
    using UniversityException::UniversityException;
};

class LecturerAlreadyExistsException : public UniversityException {
    using UniversityException::UniversityException;
};

class GroupAlreadyExistsException : public UniversityException {
    using UniversityException::UniversityException;
};

class StudentExpelledException : public UniversityException {
    using UniversityException::UniversityException;
};

class GroupTransferException : public UniversityException {
    using UniversityException::UniversityException;
};

class ScheduleConflictException : public UniversityException {
    using UniversityException::UniversityException;
};

// Ошибки заявлений и прав доступа
class InvalidRequestException : public UniversityException {
    using UniversityException::UniversityException;
};

class MissingRequestException : public UniversityException {
    using UniversityException::UniversityException;
};

class RequestAlreadyProcessedException : public UniversityException {
    using UniversityException::UniversityException;
};

class DeanApprovalRequiredException : public UniversityException {
    using UniversityException::UniversityException;
};

class UnauthorizedOperationException : public UniversityException {
    using UniversityException::UniversityException;
};

} // namespace univ::exceptions

#endif // UNIVERSITY_EXCEPTIONS_H