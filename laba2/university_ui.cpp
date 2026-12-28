#include "university_ui.h"

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>

namespace univ::app
{

    using domain::EducationForm;
    using domain::LessonKind;
    using domain::RequestStatus;
    using domain::TimeOfDay;
    using domain::Weekday;
    using domain::academic::AcademicRecord;
    using domain::academic::EducationFormTransferRequest;
    using domain::academic::GroupTransferRequest;
    using domain::academic::Lesson;
    using domain::academic::Publication;
    using domain::academic::Request;
    using domain::academic::Schedule;
    using domain::people::Dean;
    using domain::people::Lecturer;
    using domain::people::Professor;
    using domain::people::Student;
    using domain::structure::Campus;
    using domain::structure::Department;
    using domain::structure::Faculty;
    using domain::structure::Group;
    using domain::structure::Specialty;
    using domain::structure::University;
    using exceptions::UniversityException;

    namespace
    {

        std::string weekdayName(Weekday day)
        {
            switch (day)
            {
            case Weekday::Monday:
                return "Понедельник";
            case Weekday::Tuesday:
                return "Вторник";
            case Weekday::Wednesday:
                return "Среда";
            case Weekday::Thursday:
                return "Четверг";
            case Weekday::Friday:
                return "Пятница";
            case Weekday::Saturday:
                return "Суббота";
            }
            return "Неизвестно";
        }

        std::string educationFormName(EducationForm form)
        {
            return (form == EducationForm::Budget) ? "Бюджет" : "Платно";
        }

        std::string requestStatusName(RequestStatus status)
        {
            switch (status)
            {
            case RequestStatus::PendingDean:
                return "Ожидает декана";
            case RequestStatus::PendingRector:
                return "Ожидает ректора";
            case RequestStatus::Approved:
                return "Одобрено";
            case RequestStatus::Rejected:
                return "Отклонено";
            }
            return "—";
        }

        std::string formatItem(const Student *s)
        {
            return s->fullName() + ", билет: " + s->studentCard() +
                   ", спец.: " + s->specialtyName() +
                   ", курс: " + std::to_string(s->course()) +
                   ", " + educationFormName(s->educationForm()) +
                   (s->isExpelled() ? ", отчислен" : "");
        }

        std::string formatItem(const Lecturer *l)
        {
            return l->fullName() + " — " + l->position() +
                   " (" + l->departmentName() + ")" +
                   (l->degree().empty() ? "" : ", " + l->degree());
        }

        std::string formatItem(const Group *g)
        {
            return "Группа " + g->number();
        }

        std::string formatItem(const Department *d)
        {
            return "Кафедра: " + d->name();
        }

        std::string formatItem(const Faculty *f)
        {
            return f->name();
        }

        std::string formatItem(const Request *r)
        {
            std::string who = r->studentCard().empty() ? "—" : r->studentCard();
            return r->topic() + " | билет: " + who + " | " + requestStatusName(r->status());
        }

    } // namespace

    std::string appModeTitle(AppMode mode)
    {
        switch (mode)
        {
        case AppMode::None:
            return "";
        case AppMode::Student:
            return "Студент";
        case AppMode::Lecturer:
            return "Преподаватель";
        case AppMode::Dean:
            return "Декан";
        case AppMode::Rector:
            return "Ректор";
        }
        return "Неизвестно";
    }

    namespace ui
    {

        bool interactive = true;

        std::size_t width(const std::string &text)
        {
            std::size_t count = 0;
            for (unsigned char ch : text)
            {
                if ((ch & 0xC0) != 0x80)
                {
                    ++count;
                }
            }
            return count;
        }

        std::string repeat(const std::string &unit, std::size_t count)
        {
            std::string result;
            result.reserve(unit.size() * count);
            for (std::size_t i = 0; i < count; ++i)
            {
                result += unit;
            }
            return result;
        }

        std::string padRight(const std::string &text, std::size_t columns)
        {
            std::size_t w = width(text);
            return (w >= columns) ? text : text + std::string(columns - w, ' ');
        }

        std::string padLeft(const std::string &text, std::size_t columns)
        {
            std::size_t w = width(text);
            return (w >= columns) ? text : std::string(columns - w, ' ') + text;
        }

        void init()
        {
            interactive = true;
        }

    } // namespace ui

    Line::Line(std::ostream &out, Kind kind, std::string message)
        : out_(out), kind_(kind), message_(std::move(message)) {}

    Line::~Line()
    {
        switch (kind_)
        {
        case Kind::Info:
            out_ << "  ";
            break;
        case Kind::Ok:
            out_ << "[OK] ";
            break;
        case Kind::Warn:
            out_ << "[!] ";
            break;
        case Kind::Fail:
            out_ << "[X] ";
            break;
        }
        out_ << message_ << '\n';
    }

    ConsoleApp::ConsoleApp(std::istream &in, std::ostream &out)
        : in_(in), out_(out)
    {
        seed();
    }

    int ConsoleApp::run()
    {
        ui::init();
        banner("Информационная система университета");
        try
        {
            while (true)
            {
                int choice = menu(
                    "Главное меню",
                    {"Справочник университета",
                     "Режим студента",
                     "Режим преподавателя",
                     "Режим декана",
                     "Режим ректора"},
                    "выход");
                if (choice == 0)
                {
                    okay("Работа завершена.");
                    return 0;
                }
                switch (choice)
                {
                case 1:
                    guard([this]
                          { menuCatalog(); });
                    break;
                case 2:
                    guard([this]
                          { mode_ = AppMode::Student; menuStudentMode(); });
                    break;
                case 3:
                    guard([this]
                          { mode_ = AppMode::Lecturer; menuLecturerMode(); });
                    break;
                case 4:
                    guard([this]
                          { mode_ = AppMode::Dean; menuDeanMode(); });
                    break;
                case 5:
                    guard([this]
                          { mode_ = AppMode::Rector; menuRectorMode(); });
                    break;
                }
                mode_ = AppMode::None;
            }
        }
        catch (const InputClosed &)
        {
            warn("Поток ввода закрыт. Завершение работы.");
            return 0;
        }
    }

    std::string ConsoleApp::ask(const std::string &prompt)
    {
        out_ << prompt << ": ";
        out_.flush();
        std::string line;
        if (!std::getline(in_, line))
        {
            throw InputClosed{};
        }
        return line;
    }

    int ConsoleApp::askInt(const std::string &prompt, int lo, int hi)
    {
        while (true)
        {
            std::string raw = ask(prompt + " [" + std::to_string(lo) + ".." + std::to_string(hi) + "]");
            try
            {
                std::size_t pos = 0;
                int value = std::stoi(raw, &pos);
                if (pos == raw.size() && value >= lo && value <= hi)
                {
                    return value;
                }
            }
            catch (const std::exception &)
            {
            }
            warn("Введите целое число в указанном диапазоне.");
        }
    }

    bool ConsoleApp::askYesNo(const std::string &prompt)
    {
        while (true)
        {
            std::string raw = ask(prompt);
            if (raw == "y" || raw == "Y" || raw == "д" || raw == "Д" || raw == "да" || raw == "Да")
                return true;
            if (raw == "n" || raw == "N" || raw == "н" || raw == "Н" || raw == "нет" || raw == "Нет")
                return false;
            warn("Введите да или нет.");
        }
    }

    TimeOfDay ConsoleApp::askTime(const std::string &prompt)
    {
        int hour = askInt(prompt + ", час", 0, 23);
        int minute = askInt(prompt + ", минута", 0, 59);
        return TimeOfDay{hour, minute};
    }

    void ConsoleApp::banner(const std::string &title)
    {
        out_ << "\n=== " << title << " ===\n";
    }

    void ConsoleApp::printList(const std::vector<std::string> &items, int columns)
    {
        if (columns <= 1)
        {
            for (const auto &item : items)
            {
                out_ << "  " << item << '\n';
            }
            return;
        }
        std::size_t colWidth = 0;
        for (const auto &item : items)
        {
            colWidth = std::max(colWidth, ui::width(item));
        }
        colWidth += 3;
        for (std::size_t i = 0; i < items.size(); ++i)
        {
            out_ << "  " << ui::padRight(items[i], colWidth);
            if (static_cast<int>((i + 1) % static_cast<std::size_t>(columns)) == 0 ||
                i + 1 == items.size())
            {
                out_ << '\n';
            }
        }
    }

    void ConsoleApp::card(const std::string &info)
    {
        out_ << "------------------------------\n";
        std::istringstream iss(info);
        std::string line;
        while (std::getline(iss, line))
        {
            out_ << line << '\n';
        }
        out_ << "------------------------------\n";
    }

    int ConsoleApp::menu(const std::string &title, const std::vector<std::string> &items,
                         const std::string &zero, int columns)
    {
        banner(title);
        std::vector<std::string> numbered;
        numbered.reserve(items.size());
        for (std::size_t i = 0; i < items.size(); ++i)
        {
            numbered.push_back("[" + std::to_string(i + 1) + "] " + items[i]);
        }
        printList(numbered, columns);
        out_ << "0 — " << zero << '\n';

        const int n = static_cast<int>(items.size());
        while (true)
        {
            std::string raw = ask("Ваш выбор (1 – " + std::to_string(n) + ")");
            try
            {
                std::size_t pos = 0;
                int value = std::stoi(raw, &pos);
                if (pos == raw.size() && value >= 0 && value <= n)
                {
                    return value;
                }
            }
            catch (const std::exception &)
            {
            }
            warn("Введите число от 0 до " + std::to_string(n) + ".");
        }
    }

    void ConsoleApp::submenu(const std::string &title, const std::vector<Item> &items)
    {
        std::vector<std::string> labels;
        labels.reserve(items.size());
        for (const auto &item : items)
        {
            labels.push_back(item.first);
        }
        while (true)
        {
            int choice = menu(title, labels, "Назад");
            if (choice == 0)
            {
                return;
            }
            guard(items[static_cast<std::size_t>(choice - 1)].second);
        }
    }

    void ConsoleApp::guard(const Action &action)
    {
        try
        {
            action();
        }
        catch (const InputClosed &)
        {
            throw;
        }
        catch (const UniversityException &e)
        {
            fail(std::string("Ошибка предметной области: ") + e.what());
        }
        catch (const std::exception &e)
        {
            fail(std::string("Ошибка: ") + e.what());
        }
    }

    template <class T>
    T *ConsoleApp::pick(const std::string &what, const std::vector<T *> &items)
    {
        if (items.empty())
        {
            warn("Список пуст: " + what);
            return nullptr;
        }
        std::vector<std::string> labels;
        labels.reserve(items.size());
        for (const T *item : items)
        {
            labels.push_back(formatItem(item));
        }
        int choice = menu("Выберите: " + what, labels, "Отмена");
        if (choice == 0)
        {
            return nullptr;
        }
        return items[static_cast<std::size_t>(choice - 1)];
    }

    void ConsoleApp::say(const std::string &text) { Line(out_, Line::Kind::Info, text); }
    void ConsoleApp::okay(const std::string &text) { Line(out_, Line::Kind::Ok, text); }
    void ConsoleApp::warn(const std::string &text) { Line(out_, Line::Kind::Warn, text); }
    void ConsoleApp::fail(const std::string &text) { Line(out_, Line::Kind::Fail, text); }

    void ConsoleApp::seed()
    {
        rector_ = std::make_unique<Professor>("В. А. Богуш", 58, "БГУИР");
        university_ = std::make_unique<University>("БГУИР", rector_.get());

        campuses_.push_back(std::make_unique<Campus>(5));
        rector_->addCampus(*university_, *campuses_.back());

        deans_.push_back(std::make_unique<Dean>("А. А. Навроцкий", 49, "доцент", "ФИТУ"));
        faculties_.push_back(std::make_unique<Faculty>("ФИТУ", deans_.back().get()));
        rector_->addFaculty(*campuses_.back(), *faculties_.back());
        rector_->appointDean(*faculties_.back(), *deans_.back());
    }

    void ConsoleApp::requireMode(AppMode expected, const std::string &action) const
    {
        if (mode_ != expected)
        {
            throw exceptions::UnauthorizedOperationException(
                "Действие \"" + action + "\" доступно только в режиме: " + appModeTitle(expected));
        }
    }

    void ConsoleApp::menuCatalog()
    {
        std::ostringstream oss;
        oss << "Университет: " << university_->name() << "\n"
            << "Ректор: " << (university_->rector() ? university_->rector()->fullName() : "—") << "\n"
            << "Корпусов: " << campuses_.size() << "\n"
            << "Факультетов: " << faculties_.size() << "\n"
            << "Специальностей: " << specialties_.size() << "\n"
            << "Кафедр: " << departments_.size() << "\n"
            << "Групп: " << groups_.size() << "\n"
            << "Студентов: " << students_.size() << "\n"
            << "Преподавателей: " << lecturers_.size();
        card(oss.str());
    }

    void ConsoleApp::menuStudentMode()
    {
        submenu("Режим студента", {{"Профиль студента", [this]
                                    { studentProfile(); }},
                                   {"Оценки и пропуски", [this]
                                    { studentGradesAndAbsences(); }},
                                   {"Расписание группы", [this]
                                    { studentSchedule(); }},
                                   {"Подать справку / отпроситься", [this]
                                    { studentSubmitExcuseRequest(); }},
                                   {"Подать заявление на перевод / форму обучения", [this]
                                    { studentSubmitTransferRequest(); }}});
    }

    void ConsoleApp::menuLecturerMode()
    {
        submenu("Режим преподавателя", {{"Читаемые курсы и публикации", [this]
                                         { lecturerCoursesAndPublications(); }},
                                        {"Выставить оценку студенту", [this]
                                         { lecturerRecordGrade(); }},
                                        {"Выставить часы пропуска студенту", [this]
                                         { lecturerRecordAbsence(); }},
                                        {"Просмотреть аттестат студента", [this]
                                         { lecturerViewRecord(); }}});
    }

    void ConsoleApp::menuDeanMode()
    {
        submenu("Режим декана", {{"Информация о факультете", [this]
                                  { deanFacultyInfo(); }},
                                 {"Создать группу", [this]
                                  { deanCreateGroup(); }},
                                 {"Удалить группу (с согласием ректора)", [this]
                                  { deanDeleteGroup(); }},
                                 {"Рассмотреть заявления студентов", [this]
                                  { deanRequests(); }},
                                 {"Снять часы пропуска по заявлению", [this]
                                  { deanExcuseAbsences(); }},
                                 {"Утвердить расписание", [this]
                                  { deanSchedules(); }},
                                 {"Проверить порог пропусков > 72 ч", [this]
                                  { deanCheckExpulsionThreshold(); }}});
    }

    void ConsoleApp::menuRectorMode()
    {
        submenu("Режим ректора", {{"Сведения об университете", [this]
                                   { rectorUniversityInfo(); }},
                                  {"Создать специальность и кафедру", [this]
                                   { rectorCreateSpecialty(); }},
                                  {"Рассмотреть заявления на перевод", [this]
                                   { rectorRequests(); }},
                                  {"Зачислить студента", [this]
                                   { rectorEnrollStudent(); }},
                                  {"Отчислить студента", [this]
                                   { rectorExpelStudent(); }},
                                  {"Перевести / сменить форму обучения", [this]
                                   { rectorTransferOrChangeForm(); }},
                                  {"Управление преподавателями", [this]
                                   { rectorManageLecturers(); }}});
    }

    void ConsoleApp::studentProfile()
    {
        requireMode(AppMode::Student, "Просмотр профиля студента");
        std::vector<Student *> list;
        for (auto &s : students_)
            list.push_back(s.get());
        Student *s = pick("студент", list);
        if (!s)
            return;

        std::ostringstream oss;
        oss << "ФИО: " << s->fullName() << "\n"
            << "Возраст: " << s->age() << "\n"
            << "Студенческий билет: " << s->studentCard() << "\n"
            << "Специальность: " << s->specialtyName() << "\n"
            << "Курс: " << s->course() << "\n"
            << "Форма обучения: " << educationFormName(s->educationForm()) << "\n"
            << "Группа: " << (s->groupNumber().empty() ? "—" : s->groupNumber()) << "\n"
            << "Статус: " << (s->isExpelled() ? "Отчислен" : "Обучается");
        card(oss.str());
    }

    void ConsoleApp::studentGradesAndAbsences()
    {
        requireMode(AppMode::Student, "Просмотр оценок и пропусков");
        std::vector<Student *> list;
        for (auto &s : students_)
            list.push_back(s.get());
        Student *s = pick("студент", list);
        if (!s)
            return;

        const AcademicRecord &rec = deans_[0]->viewAcademicRecord(*s);
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(2);
        oss << "Средний балл: " << rec.averageGrade() << "\n"
            << "Всего пропущено часов: " << rec.totalAbsences() << "\n";
        for (const auto &subj : rec.subjects())
        {
            oss << "  * " << subj << " | пропуски: " << rec.absenceHours(subj) << " ч | оценки:";
            for (int g : rec.gradesForSubject(subj))
            {
                oss << " " << g;
            }
            oss << "\n";
        }
        card(oss.str());
    }

    void ConsoleApp::studentSchedule()
    {
        requireMode(AppMode::Student, "Просмотр расписания");
        std::vector<Group *> list;
        for (auto &g : groups_)
            list.push_back(g.get());
        Group *g = pick("группа", list);
        if (!g)
            return;

        auto it = weeklySchedules_.find(g);
        if (it == weeklySchedules_.end())
        {
            warn("Для этой группы расписание ещё не утверждено.");
            return;
        }
        std::ostringstream oss;
        oss << "Расписание на неделю для группы " << g->number() << ":\n";
        for (int d = 0; d < 6; ++d)
        {
            Weekday day = static_cast<Weekday>(d);
            auto lessons = it->second->lessonsForDay(day);
            if (lessons.empty())
                continue;
            oss << "  " << weekdayName(day) << ": " << lessons.size() << "\n";
            for (const auto &lesson : lessons)
            {
                oss << "    - " << lesson.lecturerName()
                    << ", корпус " << lesson.campusNumber()
                    << ", ауд. " << lesson.roomNumber() << "\n";
            }
        }
        card(oss.str());
    }

    void ConsoleApp::studentSubmitExcuseRequest()
    {
        requireMode(AppMode::Student, "Подача оправдательного заявления");
        std::vector<Student *> list;
        for (auto &s : students_)
            list.push_back(s.get());
        Student *s = pick("студент", list);
        if (!s)
            return;

        std::string topic = ask("Тема");
        std::string desc = ask("Описание");
        auto req = std::make_unique<Request>(topic, desc, currentDate_);
        s->submitRequest(*req);
        requests_.push_back(std::move(req));
        okay("Заявление подано и ожидает рассмотрения деканом.");
    }

    void ConsoleApp::studentSubmitTransferRequest()
    {
        requireMode(AppMode::Student, "Подача заявления на перевод");
        std::vector<Student *> sList;
        for (auto &s : students_)
            sList.push_back(s.get());
        Student *s = pick("студент", sList);
        if (!s)
            return;

        int kindChoice = menu("Тип заявления", {"Перевод в другую группу", "Смена формы обучения"}, "Отмена");
        if (kindChoice == 0)
            return;

        if (kindChoice == 1)
        {
            std::vector<Group *> gList;
            for (auto &g : groups_)
                gList.push_back(g.get());
            Group *target = pick("целевая группа", gList);
            if (!target)
                return;
            std::string desc = ask("Причина перевода");
            auto req = std::make_unique<GroupTransferRequest>(
                "Перевод в группу " + target->number(), desc, currentDate_,
                s->studentCard(), target->number());
            s->submitRequest(*req);
            requests_.push_back(std::move(req));
            okay("Заявление на перевод в группу подано.");
        }
        else
        {
            int formChoice = menu("Новая форма обучения", {"Бюджет", "Платно"}, "Отмена");
            if (formChoice == 0)
                return;
            EducationForm form = (formChoice == 1) ? EducationForm::Budget : EducationForm::Paid;
            std::string desc = ask("Причина смены формы обучения");
            auto req = std::make_unique<EducationFormTransferRequest>(
                "Смена формы обучения", desc, currentDate_, s->studentCard(), form);
            s->submitRequest(*req);
            requests_.push_back(std::move(req));
            okay("Заявление на смену формы обучения подано.");
        }
    }

    void ConsoleApp::lecturerCoursesAndPublications()
    {
        requireMode(AppMode::Lecturer, "Просмотр курсов и публикаций");
        std::vector<Lecturer *> list;
        for (auto &l : lecturers_)
            list.push_back(l.get());
        Lecturer *l = pick("преподаватель", list);
        if (!l)
            return;

        std::ostringstream oss;
        oss << formatItem(l) << "\nКурсы:\n";
        for (const auto &c : l->courses())
            oss << "  - " << c << "\n";
        oss << "Публикации (всего стр.: " << l->totalPublicationPages() << "):\n";
        for (const auto &p : l->publications())
        {
            oss << "  - " << p.title() << ", " << p.pages() << " стр.\n";
        }
        card(oss.str());
    }

    void ConsoleApp::lecturerRecordGrade()
    {
        requireMode(AppMode::Lecturer, "Выставление оценки");
        std::vector<Lecturer *> lList;
        for (auto &l : lecturers_)
            lList.push_back(l.get());
        Lecturer *l = pick("преподаватель", lList);
        if (!l)
            return;

        std::vector<Student *> sList;
        for (auto &s : students_)
            sList.push_back(s.get());
        Student *s = pick("студент", sList);
        if (!s)
            return;

        std::string subj = ask("Название предмета");
        int grade = askInt("Оценка", 1, 10);
        l->recordGrade(*s, subj, grade);
        okay("Оценка выставлена. Средний балл пересчитан.");
    }

    void ConsoleApp::lecturerRecordAbsence()
    {
        requireMode(AppMode::Lecturer, "Выставление пропусков");
        std::vector<Lecturer *> lList;
        for (auto &l : lecturers_)
            lList.push_back(l.get());
        Lecturer *l = pick("преподаватель", lList);
        if (!l)
            return;

        std::vector<Student *> sList;
        for (auto &s : students_)
            sList.push_back(s.get());
        Student *s = pick("студент", sList);
        if (!s)
            return;

        std::string subj = ask("Название предмета");
        int hours = askInt("Часы пропуска", 1, 100);
        l->recordAbsence(*s, subj, hours);
        okay("Пропуски записаны. Суммарное количество часов пересчитано.");
    }

    void ConsoleApp::lecturerViewRecord()
    {
        requireMode(AppMode::Lecturer, "Просмотр аттестата");
        std::vector<Student *> sList;
        for (auto &s : students_)
            sList.push_back(s.get());
        Student *s = pick("студент", sList);
        if (!s)
            return;

        const AcademicRecord &rec = deans_[0]->viewAcademicRecord(*s);
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(2)
            << "Студент: " << s->fullName() << "\n"
            << "Средний балл: " << rec.averageGrade() << "\n"
            << "Суммарные пропуски: " << rec.totalAbsences() << " ч";
        card(oss.str());
    }

    void ConsoleApp::deanFacultyInfo()
    {
        requireMode(AppMode::Dean, "Информация о факультете");
        std::vector<Faculty *> list;
        for (auto &f : faculties_)
            list.push_back(f.get());
        Faculty *f = pick("факультет", list);
        if (!f)
            return;

        std::ostringstream oss;
        oss << "Факультет: " << f->name() << "\n"
            << "Декан: " << (f->dean() ? f->dean()->fullName() : "—");
        card(oss.str());
    }

    void ConsoleApp::deanCreateGroup()
    {
        requireMode(AppMode::Dean, "Создание группы");
        std::string number = ask("Номер группы (6 цифр)");

        for (const auto &g : groups_)
        {
            if (g->number() == number)
            {
                throw exceptions::GroupAlreadyExistsException("Группа с номером " + number + " уже существует");
            }
        }

        Lecturer *curator = nullptr;
        if (!lecturers_.empty() && askYesNo("Назначить куратора?"))
        {
            std::vector<Lecturer *> lList;
            for (auto &l : lecturers_)
                lList.push_back(l.get());
            curator = pick("куратор", lList);
        }

        auto grp = std::make_unique<Group>(number, curator);
        if (!specialties_.empty())
        {
            std::vector<std::string> specLabels;
            specLabels.reserve(specialties_.size());
            for (const auto &sp : specialties_)
            {
                specLabels.push_back(sp->name());
            }
            int spChoice = menu("Выберите специальность для группы", specLabels, "Отмена");
            if (spChoice == 0)
                return;
            deans_[0]->createGroup(*specialties_[static_cast<std::size_t>(spChoice - 1)], *grp);
        }
        groups_.push_back(std::move(grp));
        okay("Группа " + number + " создана.");
    }

    void ConsoleApp::deanDeleteGroup()
    {
        requireMode(AppMode::Dean, "Удаление группы");
        std::vector<Group *> gList;
        for (auto &g : groups_)
            gList.push_back(g.get());
        Group *target = pick("группа для удаления", gList);
        if (!target)
            return;

        if (!askYesNo("Запросить согласие ректора (" + rector_->fullName() + ") на удаление группы " + target->number() + "?"))
        {
            warn("Удаление группы отменено.");
            return;
        }

        if (!askYesNo("Согласие ректора получено. Подтвердить удаление группы " + target->number() + "?"))
        {
            warn("Ректор не согласовал удаление группы.");
            return;
        }

        const std::string number = target->number();
        Specialty *ownerSpec = nullptr;
        for (auto &sp : specialties_)
        {
            if (sp->findGroup(number) == target)
            {
                ownerSpec = sp.get();
                break;
            }
        }
        if (ownerSpec != nullptr)
        {
            deans_[0]->requestGroupDeletion(*ownerSpec, *target, *rector_);
        }
        else
        {
            target->clearStudents();
            target->setCurator(nullptr);
        }

        weeklySchedules_.erase(target);

        auto it = std::find_if(groups_.begin(), groups_.end(),
                               [target](const std::unique_ptr<Group> &g)
                               { return g.get() == target; });
        if (it != groups_.end())
        {
            groups_.erase(it);
        }
        okay("Группа " + number + " удалена по согласованию с ректором.");
    }

    void ConsoleApp::deanRequests()
    {
        requireMode(AppMode::Dean, "Рассмотрение заявлений деканом");
        std::vector<Request *> pending;
        for (auto &r : requests_)
        {
            if (r->status() == RequestStatus::PendingDean)
                pending.push_back(r.get());
        }
        Request *r = pick("заявление", pending);
        if (!r)
            return;

        if (askYesNo("Одобрить заявление?"))
        {
            deans_[0]->approveRequest(*r);
            okay("Заявление одобрено деканом.");
        }
        else
        {
            deans_[0]->rejectRequest(*r);
            warn("Заявление отклонено деканом.");
        }
    }

    void ConsoleApp::deanExcuseAbsences()
    {
        requireMode(AppMode::Dean, "Снятие пропусков по справке");
        std::vector<Student *> sList;
        for (auto &s : students_)
            sList.push_back(s.get());
        Student *s = pick("студент", sList);
        if (!s)
            return;

        std::vector<Request *> approved;
        for (auto &r : requests_)
        {
            if (r->studentCard() == s->studentCard() && r->isApprovedByDean())
            {
                approved.push_back(r.get());
            }
        }
        Request *r = pick("подтверждающее заявление", approved);
        if (!r)
            return;

        std::string subj = ask("Предмет");
        int hours = askInt("Сколько часов снять", 1, 100);
        deans_[0]->excuseAbsences(*s, subj, hours, *r);
        okay("Часы пропуска сняты.");
    }

    void ConsoleApp::deanSchedules()
    {
        requireMode(AppMode::Dean, "Утверждение расписания");
        std::vector<Group *> gList;
        for (auto &g : groups_)
            gList.push_back(g.get());
        Group *g = pick("группа", gList);
        if (!g)
            return;

        std::vector<Lecturer *> lList;
        for (auto &l : lecturers_)
            lList.push_back(l.get());
        Lecturer *l = pick("преподаватель", lList);
        if (!l)
            return;

        std::string date = ask("Дата занятия");
        int dayIdx = askInt("День недели", 0, 5);
        int kindIdx = askInt("Тип занятия", 0, 2);
        TimeOfDay start = askTime("Время начала");
        TimeOfDay end = askTime("Время окончания");
        int campus = askInt("Номер корпуса", 1, 999);
        int room = askInt("Номер аудитории", 1, 9999);

        auto &schPtr = weeklySchedules_[g];
        if (!schPtr)
        {
            schPtr = std::make_unique<Schedule>();
        }
        schPtr->addLesson(
            date, static_cast<Weekday>(dayIdx),
            Lesson(l->fullName(), static_cast<LessonKind>(kindIdx), start, end, campus, room));
        deans_[0]->approveWeeklySchedule(g->number(), *schPtr);
        okay("Занятие добавлено и расписание утверждено деканом.");
    }

    void ConsoleApp::deanCheckExpulsionThreshold()
    {
        requireMode(AppMode::Dean, "Проверка порога пропусков");
        std::vector<Student *> sList;
        for (auto &s : students_)
            sList.push_back(s.get());
        Student *s = pick("студент", sList);
        if (!s)
            return;

        int total = deans_[0]->viewAcademicRecord(*s).totalAbsences();
        say("У студента " + s->fullName() + " пропущено часов: " + std::to_string(total));
        if (total > 72 && askYesNo("Превышен порог 72 ч. Направить на отчисление ректору?"))
        {
            Group *ownerGroup = nullptr;
            for (auto &g : groups_)
            {
                if (g->contains(*s))
                {
                    ownerGroup = g.get();
                    break;
                }
            }
            if (!ownerGroup)
            {
                warn("Студент не состоит ни в одной группе.");
                return;
            }
            deans_[0]->requestExpulsion(*ownerGroup, *s, *rector_);
            okay("Студент отчислен по согласованию с ректором.");
        }
    }

    void ConsoleApp::rectorUniversityInfo()
    {
        requireMode(AppMode::Rector, "Сведения об университете");
        menuCatalog();
    }

    void ConsoleApp::rectorCreateSpecialty()
    {
        requireMode(AppMode::Rector, "Создание специальности и кафедры");

        std::string specialtyName = ask("Название специальности");
        if (specialtyName.empty())
        {
            warn("Название специальности не может быть пустым.");
            return;
        }

        std::string departmentName = ask("Название кафедры");
        if (departmentName.empty())
        {
            warn("Название кафедры не может быть пустым.");
            return;
        }

        Department *dept = nullptr;
        for (auto &d : departments_)
        {
            if (d->name() == departmentName)
            {
                dept = d.get();
                break;
            }
        }
        if (!dept)
        {
            departments_.push_back(std::make_unique<Department>(departmentName));
            dept = departments_.back().get();
        }

        Faculty *targetFaculty = nullptr;
        if (!faculties_.empty())
        {
            std::vector<Faculty *> fList;
            fList.reserve(faculties_.size());
            for (auto &f : faculties_)
                fList.push_back(f.get());
            targetFaculty = pick("факультет для специальности", fList);
            if (!targetFaculty)
                return;
        }

        auto spec = std::make_unique<Specialty>(specialtyName, dept->name());
        if (targetFaculty)
        {
            rector_->addSpecialty(*targetFaculty, *spec);
        }
        specialties_.push_back(std::move(spec));

        if (targetFaculty)
        {
            okay("Специальность \"" + specialtyName + "\" создана (факультет: " +
                 targetFaculty->name() + ", кафедра: " + dept->name() + ").");
        }
        else
        {
            okay("Специальность \"" + specialtyName + "\" создана, кафедра: " + dept->name() + ".");
        }
    }

    void ConsoleApp::rectorRequests()
    {
        requireMode(AppMode::Rector, "Согласование заявлений ректором");
        std::vector<Request *> pending;
        for (auto &r : requests_)
        {
            if (r->status() == RequestStatus::PendingRector)
                pending.push_back(r.get());
        }
        Request *r = pick("заявление", pending);
        if (!r)
            return;

        Student *student = nullptr;
        for (auto &s : students_)
        {
            if (s->studentCard() == r->studentCard())
            {
                student = s.get();
                break;
            }
        }
        if (!student)
        {
            warn("Студент по заявлению не найден.");
            return;
        }

        if (auto *gt = dynamic_cast<GroupTransferRequest *>(r))
        {
            if (!askYesNo("Одобрить перевод в группу " + gt->targetGroupNumber() + "?"))
            {
                rector_->rejectGroupTransfer(*gt);
                warn("Заявление отклонено ректором.");
                return;
            }
            Group *src = nullptr;
            Group *dst = nullptr;
            for (auto &g : groups_)
            {
                if (g->contains(*student))
                    src = g.get();
                if (g->number() == gt->targetGroupNumber())
                    dst = g.get();
            }
            if (!src || !dst)
            {
                warn("Не найдена исходная или целевая группа.");
                return;
            }
            rector_->approveGroupTransfer(*gt, *student, *src, *dst);
            okay("Перевод в группу одобрен и выполнен.");
            return;
        }

        if (auto *et = dynamic_cast<EducationFormTransferRequest *>(r))
        {
            if (!askYesNo("Одобрить смену формы обучения на " +
                          educationFormName(et->targetEducationForm()) + "?"))
            {
                rector_->rejectEducationFormTransfer(*et);
                warn("Заявление отклонено ректором.");
                return;
            }
            rector_->approveEducationFormTransfer(*et, *student);
            okay("Смена формы обучения одобрена и выполнена.");
        }
    }

    void ConsoleApp::rectorEnrollStudent()
    {
        requireMode(AppMode::Rector, "Зачисление студента");
        std::vector<Group *> gList;
        for (auto &g : groups_)
            gList.push_back(g.get());
        Group *g = pick("группа", gList);
        if (!g)
            return;

        std::string specialtyName;
        for (auto &sp : specialties_)
        {
            if (sp->findGroup(g->number()) == g)
            {
                specialtyName = sp->name();
                break;
            }
        }
        if (specialtyName.empty())
        {
            specialtyName = ask("Название специальности");
        }

        std::string name = ask("ФИО студента");
        int age = askInt("Возраст", 16, 30);
        std::string cardNo = ask("Номер студенческого (8 цифр)");
        int course = askInt("Курс", 1, 5);
        int formIdx = askInt("Форма обучения (0 — бюджет, 1 — платно)", 0, 1);

        std::set<std::string> subjects;
        while (true)
        {
            std::string subj = ask("Предмет для аттестата");
            if (!subj.empty())
            {
                subjects.insert(subj);
            }
            if (subjects.empty())
            {
                warn("Нужно указать хотя бы один предмет.");
                continue;
            }
            if (!askYesNo("Добавить ещё предмет?"))
            {
                break;
            }
        }

        AcademicRecord rec(subjects);
        auto student = std::make_unique<Student>(
            name, age, cardNo, specialtyName, course,
            (formIdx == 0) ? EducationForm::Budget : EducationForm::Paid,
            "", rec);
        rector_->enrollStudent(*g, *student);
        students_.push_back(std::move(student));
        okay("Студент зачислен.");
    }

    void ConsoleApp::rectorExpelStudent()
    {
        requireMode(AppMode::Rector, "Отчисление студента");
        std::vector<Student *> sList;
        for (auto &s : students_)
        {
            if (!s->isExpelled() && !s->groupNumber().empty())
                sList.push_back(s.get());
        }
        Student *s = pick("студент", sList);
        if (!s)
            return;

        Group *ownerGroup = nullptr;
        for (auto &g : groups_)
        {
            if (g->contains(*s))
            {
                ownerGroup = g.get();
                break;
            }
        }
        if (!ownerGroup)
        {
            warn("Группа студента не найдена.");
            return;
        }
        rector_->expelStudent(*ownerGroup, *s);
        okay("Студент отчислен.");
    }

    void ConsoleApp::rectorTransferOrChangeForm()
    {
        requireMode(AppMode::Rector, "Перевод / смена формы обучения");
        std::vector<Student *> sList;
        for (auto &s : students_)
            sList.push_back(s.get());
        Student *s = pick("студент", sList);
        if (!s)
            return;

        int choice = menu("Действие", {"Перевести в другую группу", "Сменить форму обучения"}, "Отмена");
        if (choice == 1)
        {
            std::vector<Group *> gList;
            for (auto &g : groups_)
                gList.push_back(g.get());
            Group *dst = pick("целевая группа", gList);
            if (!dst)
                return;
            Group *src = nullptr;
            for (auto &g : groups_)
            {
                if (g->contains(*s))
                {
                    src = g.get();
                    break;
                }
            }
            if (!src)
            {
                warn("Исходная группа студента не найдена.");
                return;
            }
            rector_->transferStudent(*s, *src, *dst);
            okay("Студент переведён.");
        }
        else if (choice == 2)
        {
            int formIdx = askInt("Новая форма обучения", 0, 1);
            rector_->changeEducationForm(
                *s, (formIdx == 0) ? EducationForm::Budget : EducationForm::Paid);
            okay("Форма обучения изменена.");
        }
    }

    void ConsoleApp::rectorManageLecturers()
    {
        requireMode(AppMode::Rector, "Управление преподавателями");
        int choice = menu("Операция", {"Нанять преподавателя", "Обновить должность/степень", "Уволить преподавателя"}, "Отмена");
        if (choice == 0)
            return;

        if (choice == 1)
        {
            Department *d = nullptr;
            std::string specialtyLabel;

            if (!specialties_.empty())
            {
                std::vector<std::string> specLabels;
                specLabels.reserve(specialties_.size());
                for (const auto &sp : specialties_)
                {
                    specLabels.push_back(
                        sp->name() + " (кафедра: " + sp->departmentName() + ")");
                }
                int spChoice = menu("Выберите специальность для найма", specLabels, "Отмена");
                if (spChoice == 0)
                    return;

                Specialty *chosenSpec = specialties_[static_cast<std::size_t>(spChoice - 1)].get();
                specialtyLabel = chosenSpec->name();
                for (auto &dep : departments_)
                {
                    if (dep->name() == chosenSpec->departmentName())
                    {
                        d = dep.get();
                        break;
                    }
                }
                if (!d)
                {
                    warn("Кафедра выбранной специальности не найдена.");
                    return;
                }
            }
            else
            {
                std::vector<Department *> dList;
                for (auto &dep : departments_)
                    dList.push_back(dep.get());
                d = pick("кафедра", dList);
                if (!d)
                    return;
            }

            std::string name = ask("ФИО преподавателя");
            int age = askInt("Возраст", 20, 80);
            std::string pos = ask("Должность");
            std::string deg = ask("Научная степень");

            std::set<std::string> courses;
            if (askYesNo("Добавить читаемые курсы?"))
            {
                while (true)
                {
                    std::string course = ask("Название курса");
                    if (!course.empty())
                    {
                        courses.insert(course);
                    }
                    if (!askYesNo("Добавить ещё курс?"))
                    {
                        break;
                    }
                }
            }

            std::set<Publication> publications;
            if (askYesNo("Добавить научные работы / публикации?"))
            {
                while (true)
                {
                    std::string title = ask("Название научной работы");
                    int pages = askInt("Количество страниц", 1, 5000);
                    publications.insert(Publication(title, pages));
                    if (!askYesNo("Добавить ещё работу?"))
                    {
                        break;
                    }
                }
            }

            auto l = std::make_unique<Lecturer>(name, age, d->name(), pos, deg, courses, publications);
            rector_->hireLecturer(*d, *l);
            lecturers_.push_back(std::move(l));
            if (specialtyLabel.empty())
            {
                okay("Преподаватель принят на кафедру: " + d->name() + ".");
            }
            else
            {
                okay("Преподаватель принят на кафедру: " + d->name() +
                     " (специальность: " + specialtyLabel + ").");
            }
        }
        else if (choice == 2)
        {
            std::vector<Department *> dList;
            for (auto &dep : departments_)
                dList.push_back(dep.get());
            Department *d = pick("кафедра", dList);
            if (!d)
                return;

            std::vector<Lecturer *> lList;
            for (auto &l : lecturers_)
                lList.push_back(l.get());
            Lecturer *l = pick("преподаватель", lList);
            if (!l)
                return;
            std::string pos = ask("Новая должность");
            std::string deg = ask("Новая степень");
            rector_->updateLecturer(*l, pos, deg);
            okay("Данные преподавателя обновлены.");
        }
        else if (choice == 3)
        {
            std::vector<Department *> dList;
            for (auto &dep : departments_)
                dList.push_back(dep.get());
            Department *d = pick("кафедра", dList);
            if (!d)
                return;

            std::vector<Lecturer *> lList;
            for (auto &l : lecturers_)
                lList.push_back(l.get());
            Lecturer *l = pick("преподаватель", lList);
            if (!l)
                return;
            rector_->dismissLecturer(*d, l->fullName());
            okay("Преподаватель уволен с кафедры.");
        }
    }

} // namespace univ::app