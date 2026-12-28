#ifndef UNIVERSITY_UI_H
#define UNIVERSITY_UI_H

#include "university_base.h"

#include <cstddef>
#include <functional>
#include <iosfwd>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace univ::app
{

    enum class AppMode
    {
        None,
        Student,
        Lecturer,
        Dean,
        Rector
    };

    std::string appModeTitle(AppMode mode);

    namespace ui
    {

        extern bool interactive;

        std::size_t width(const std::string &text);
        std::string repeat(const std::string &unit, std::size_t count);
        std::string padRight(const std::string &text, std::size_t columns);
        std::string padLeft(const std::string &text, std::size_t columns);
        void init();

    } // namespace ui

    struct InputClosed
    {
    };

    class Line
    {
    public:
        enum class Kind
        {
            Info,
            Ok,
            Warn,
            Fail
        };

        Line(std::ostream &out, Kind kind, std::string message = {});
        Line(const Line &) = delete;
        Line &operator=(const Line &) = delete;
        Line(Line &&) = default;
        Line &operator=(Line &&) = delete;
        ~Line();

    private:
        std::ostream &out_;
        Kind kind_;
        std::string message_;
    };

    class ConsoleApp
    {
    public:
        ConsoleApp(std::istream &in, std::ostream &out);
        int run();

    private:
        using Action = std::function<void()>;
        using Item = std::pair<std::string, Action>;

        // ---- ввод и вывод ----
        std::string ask(const std::string &prompt);
        int askInt(const std::string &prompt, int lo, int hi);
        bool askYesNo(const std::string &prompt);
        domain::TimeOfDay askTime(const std::string &prompt);
        int menu(const std::string &title, const std::vector<std::string> &items,
                 const std::string &zero = "выход", int columns = 1);
        void submenu(const std::string &title, const std::vector<Item> &items);
        void guard(const Action &action);

        template <class T>
        T *pick(const std::string &what, const std::vector<T *> &items);

        void say(const std::string &text);
        void okay(const std::string &text);
        void warn(const std::string &text);
        void fail(const std::string &text);
        void banner(const std::string &title);
        void printList(const std::vector<std::string> &items, int columns);
        void card(const std::string &info);

        // ---- состояние и контроль режима ----
        void seed();
        void requireMode(AppMode expected, const std::string &action) const;

        // ---- разделы меню ----
        void menuCatalog();
        void menuStudentMode();
        void menuLecturerMode();
        void menuDeanMode();
        void menuRectorMode();

        // ---- действия режима студента ----
        void studentProfile();
        void studentGradesAndAbsences();
        void studentSchedule();
        void studentSubmitExcuseRequest();
        void studentSubmitTransferRequest();

        // ---- действия режима преподавателя ----
        void lecturerCoursesAndPublications();
        void lecturerRecordGrade();
        void lecturerRecordAbsence();
        void lecturerViewRecord();

        // ---- действия режима декана ----
        void deanFacultyInfo();
        void deanCreateGroup();
        void deanDeleteGroup();
        void deanRequests();
        void deanExcuseAbsences();
        void deanSchedules();
        void deanCheckExpulsionThreshold();

        // ---- действия режима ректора ----
        void rectorUniversityInfo();
        void rectorCreateSpecialty();
        void rectorRequests();
        void rectorEnrollStudent();
        void rectorExpelStudent();
        void rectorTransferOrChangeForm();
        void rectorManageLecturers();

        std::istream &in_;
        std::ostream &out_;
        AppMode mode_ = AppMode::None;
        std::string currentDate_ = "2026-12-24";

        // структура вуза
        std::unique_ptr<domain::structure::University> university_;
        std::vector<std::unique_ptr<domain::structure::Campus>> campuses_;
        std::vector<std::unique_ptr<domain::structure::Faculty>> faculties_;
        std::vector<std::unique_ptr<domain::structure::Specialty>> specialties_;
        std::vector<std::unique_ptr<domain::structure::Department>> departments_;
        std::vector<std::unique_ptr<domain::structure::Group>> groups_;

        // люди
        std::vector<std::unique_ptr<domain::people::Student>> students_;
        std::vector<std::unique_ptr<domain::people::Lecturer>> lecturers_;
        std::vector<std::unique_ptr<domain::people::Dean>> deans_;
        std::unique_ptr<domain::people::Professor> rector_;

        // расписания и заявления
        std::map<const domain::structure::Group *,
                 std::unique_ptr<domain::academic::Schedule>>
            weeklySchedules_;
        std::vector<std::unique_ptr<domain::academic::Request>> requests_;
    };

} // namespace univ::app

#endif // UNIVERSITY_UI_H