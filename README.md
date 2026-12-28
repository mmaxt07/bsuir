# Информационная система университета

Проект на C++ (`univ::domain`, `univ::exceptions`, `univ::app`), моделирующий структуру университета, учебный процесс, документооборот (заявления) и консольный интерфейс ролей.

## Таблица классов домена и UI

Формат строки: `Класс | число полей | число методов | связанные классы`.

| Класс | Поля | Методы | Ассоциации (связанные классы) |
| :--- | :---: | :---: | :--- |
| `AcademicRecord` | 5 | 13 | — |
| `Request` | 6 | 9 | `Dean` |
| `GroupTransferRequest` | 2 | 5 | `Professor`, `Request` |
| `EducationFormTransferRequest` | 2 | 5 | `Professor`, `Request` |
| `Publication` | 2 | 4 | — |
| `Lesson` | 6 | 7 | — |
| `Schedule` | 1 | 7 | `Lesson` |
| `Person` | 2 | 4 | — |
| `Student` | 9 | 10 | `Person`, `AcademicRecord`, `Request`, `Group`, `Dean`, `Professor`, `Lecturer` |
| `Lecturer` | 5 | 13 | `Person`, `Publication`, `Student`, `Professor` |
| `Dean` | 4 | 11 | `Person`, `Schedule`, `Request`, `Student`, `Specialty`, `Group`, `Professor` |
| `Professor` | 3 | 27 | `Person`, `Request`, `GroupTransferRequest`, `EducationFormTransferRequest`, `Student`, `University`, `Campus`, `Faculty`, `Specialty`, `Group`, `Dean`, `Lecturer`, `Department` |
| `Group` | 3 | 9 | `Lecturer`, `Student` |
| `Department` | 2 | 6 | `Lecturer` |
| `Specialty` | 3 | 6 | `Group` |
| `Faculty` | 3 | 7 | `Dean`, `Specialty` |
| `Campus` | 2 | 6 | `Faculty` |
| `University` | 3 | 7 | `Professor`, `Campus` |
| `Line` | 3 | 1 | — |
| `ConsoleApp` | 14 | 39 | `TimeOfDay`, `University`, `Campus`, `Faculty`, `Specialty`, `Department`, `Group`, `Student`, `Lecturer`, `Dean`, `Professor`, `Schedule`, `Request` |

## Исключения (32)

* `UniversityException`
* `InvalidNameException`
* `InvalidAgeException`
* `InvalidStudentCardException`
* `InvalidGroupNumberException`
* `InvalidCourseException`
* `InvalidBuildingNumberException`
* `InvalidRoomNumberException`
* `InvalidLecturerPositionException`
* `InvalidPublicationException`
* `InvalidGradeException`
* `InvalidAbsenceHoursException`
* `InvalidLessonTimeException`
* `StudentNotFoundException`
* `LecturerNotFoundException`
* `GroupNotFoundException`
* `DepartmentNotFoundException`
* `SpecialtyNotFoundException`
* `FacultyNotFoundException`
* `CampusNotFoundException`
* `SubjectNotFoundException`
* `StudentAlreadyExistsException`
* `LecturerAlreadyExistsException`
* `GroupAlreadyExistsException`
* `StudentExpelledException`
* `GroupTransferException`
* `ScheduleConflictException`
* `InvalidRequestException`
* `MissingRequestException`
* `RequestAlreadyProcessedException`
* `DeanApprovalRequiredException`
* `UnauthorizedOperationException`

## Итоговая статистика

| Показатель | Значение |
| :--- | :---: |
| Поля | 79 |
| Поведения (методы) | 208 |
| Ассоциации (упомянутые связи) | 45 |
| Исключения | 32 |
