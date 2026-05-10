#pragma once
#include <string>
#include <vector>
#include <stdexcept>
#include <sstream>
#include <iomanip>
#include <regex>
#include <algorithm>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

enum class EducationLevel
{
    BACHELOR = 0,
    SPECIALIST = 1,
    MASTER = 2
};

inline std::string educationLevelToString(EducationLevel el)
{
    switch (el)
    {
    case EducationLevel::BACHELOR:
        return "Bachelor";
    case EducationLevel::SPECIALIST:
        return "Specialist";
    case EducationLevel::MASTER:
        return "Master";
    }
    return "Unknown";
}

inline EducationLevel educationLevelFromInt(int v)
{
    if (v == 0)
        return EducationLevel::BACHELOR;
    if (v == 1)
        return EducationLevel::SPECIALIST;
    if (v == 2)
        return EducationLevel::MASTER;
    throw std::invalid_argument("Invalid education level value: " + std::to_string(v));
}

struct PersonDTO
{
    std::string firstName;
    std::string lastName;
    std::string birthDate; // ISO-8601: YYYY-MM-DD
};

struct ExamDTO
{
    int id = 0;
    std::string name;
    int grade = 0;
    std::string examDate;
};

struct StudentDTO
{
    int id = 0;
    PersonDTO person;
    int educationLevel = 0;
    std::vector<ExamDTO> exams;
};

inline void validateDate(const std::string &date, const std::string &field)
{
    static const std::regex dateRx(R"(\d{4}-\d{2}-\d{2})");
    if (!std::regex_match(date, dateRx))
        throw std::invalid_argument(field + ": Invalid date format (expected format: YYYY-MM-DD)");
    // basic range checks
    int y = std::stoi(date.substr(0, 4));
    int m = std::stoi(date.substr(5, 2));
    int d = std::stoi(date.substr(8, 2));
    if (m < 1 || m > 12)
        throw std::invalid_argument(field + ": The Wrong Month");
    if (d < 1 || d > 31)
        throw std::invalid_argument(field + ": The Wrong Day");
    if (y < 1900 || y > 2100)
        throw std::invalid_argument(field + ": The Wrong Year");
}

inline void validateNonEmpty(const std::string &val, const std::string &field)
{
    if (val.empty() || val.find_first_not_of(" \t\r\n") == std::string::npos)
        throw std::invalid_argument(field + " cannot be empty");
}

class Person
{
    std::string firstName_;
    std::string lastName_;
    std::string birthDate_;

public:
    Person() = default;
    Person(const std::string &fn, const std::string &ln, const std::string &bd)
        : firstName_(fn), lastName_(ln), birthDate_(bd)
    {
        validate();
    }

    // Setters with validation
    void setFirstName(const std::string &v)
    {
        validateNonEmpty(v, "Name");
        firstName_ = v;
    }
    void setLastName(const std::string &v)
    {
        validateNonEmpty(v, "Last name");
        lastName_ = v;
    }
    void setBirthDate(const std::string &v)
    {
        validateDate(v, "Birthdate");
        birthDate_ = v;
    }

    const std::string &firstName() const { return firstName_; }
    const std::string &lastName() const { return lastName_; }
    const std::string &birthDate() const { return birthDate_; }

    void validate() const
    {
        validateNonEmpty(firstName_, "Name");
        validateNonEmpty(lastName_, "Lastname");
        validateDate(birthDate_, "Birthdate");
    }

    std::string toString() const
    {
        return lastName_ + " " + firstName_ + " (bth. " + birthDate_ + ")";
    }

    // DTO conversion
    PersonDTO toDTO() const
    {
        return {firstName_, lastName_, birthDate_};
    }
    static Person fromDTO(const PersonDTO &dto)
    {
        return Person(dto.firstName, dto.lastName, dto.birthDate);
    }

    NLOHMANN_DEFINE_TYPE_INTRUSIVE_WITH_DEFAULT(Person, firstName_, lastName_, birthDate_)
};

class Exam
{
    int id_ = 0;
    std::string name_;
    int grade_ = 0; // range: 1–100
    std::string examDate_;

public:
    Exam() = default;
    Exam(int id, const std::string &name, int grade, const std::string &date)
        : id_(id), name_(name), grade_(grade), examDate_(date)
    {
        validate();
    }

    void setName(const std::string &v)
    {
        validateNonEmpty(v, "Exam Title");
        name_ = v;
    }
    void setGrade(int v)
    {
        if (v < 1 || v > 100)
            throw std::invalid_argument("The rating must be between 1 and 100");
        grade_ = v;
    }
    void setExamDate(const std::string &v)
    {
        validateDate(v, "Exam date");
        examDate_ = v;
    }
    void setId(int id) { id_ = id; }

    int id() const { return id_; }
    const std::string &name() const { return name_; }
    int grade() const { return grade_; }
    const std::string &examDate() const { return examDate_; }

    void validate() const
    {
        validateNonEmpty(name_, "Exam Title");
        if (grade_ < 1 || grade_ > 100)
            throw std::invalid_argument("The rating must be between 1 and 100");
        validateDate(examDate_, "Exam date");
    }

    std::string toString() const
    {
        return name_ + " | Grade: " + std::to_string(grade_) + " | " + examDate_;
    }

    ExamDTO toDTO() const { return {id_, name_, grade_, examDate_}; }
    static Exam fromDTO(const ExamDTO &dto)
    {
        return Exam(dto.id, dto.name, dto.grade, dto.examDate);
    }

    NLOHMANN_DEFINE_TYPE_INTRUSIVE_WITH_DEFAULT(Exam, id_, name_, grade_, examDate_)
};

class Student
{
    int id_ = 0;
    Person person_;
    EducationLevel educationLevel_ = EducationLevel::BACHELOR;
    std::vector<Exam> exams_;
    int nextExamId_ = 1;

public:
    Student() = default;
    Student(int id, const Person &person, EducationLevel el)
        : id_(id), person_(person), educationLevel_(el) {}

    void setId(int id) { id_ = id; }
    void setPerson(const Person &p)
    {
        p.validate();
        person_ = p;
    }
    void setEducationLevel(EducationLevel el) { educationLevel_ = el; }

    int id() const { return id_; }
    const Person &person() const { return person_; }
    EducationLevel educationLevel() const { return educationLevel_; }
    const std::vector<Exam> &exams() const { return exams_; }

    // Add exam to list
    Exam &addExam(ExamDTO dto)
    {
        dto.id = nextExamId_++;
        Exam exam = Exam::fromDTO(dto);
        exam.validate();
        exams_.push_back(exam);
        return exams_.back();
    }

    // Update exam by id
    bool updateExam(int examId, const ExamDTO &dto)
    {
        for (auto &e : exams_)
        {
            if (e.id() == examId)
            {
                Exam updated = Exam::fromDTO(dto);
                updated.setId(examId);
                updated.validate();
                e = updated;
                return true;
            }
        }
        return false;
    }

    // Delete exam by id
    bool deleteExam(int examId)
    {
        auto it = std::remove_if(exams_.begin(), exams_.end(),
                                 [examId](const Exam &e)
                                 { return e.id() == examId; });
        if (it == exams_.end())
            return false;
        exams_.erase(it, exams_.end());
        return true;
    }

    double averageGrade() const
    {
        if (exams_.empty())
            return 0.0;
        double sum = 0;
        for (const auto &e : exams_)
            sum += e.grade();
        return sum / static_cast<double>(exams_.size());
    }

    // Full string representation
    std::string toString() const
    {
        std::ostringstream oss;
        oss << "Student: " << person_.toString()
            << " | Level of education: " << educationLevelToString(educationLevel_)
            << " | Exams: " << exams_.size()
            << " | Average score: " << std::fixed << std::setprecision(2) << averageGrade();
        return oss.str();
    }

    std::string toStringShort() const
    {
        std::ostringstream oss;
        oss << person_.lastName() << " — "
            << std::fixed << std::setprecision(2) << averageGrade();
        return oss.str();
    }

    void validate() const { person_.validate(); }

    StudentDTO toDTO() const
    {
        StudentDTO dto;
        dto.id = id_;
        dto.person = person_.toDTO();
        dto.educationLevel = static_cast<int>(educationLevel_);
        for (const auto &e : exams_)
            dto.exams.push_back(e.toDTO());
        return dto;
    }

    static Student fromDTO(const StudentDTO &dto)
    {
        Person p = Person::fromDTO(dto.person);
        Student s(dto.id, p, educationLevelFromInt(dto.educationLevel));
        s.nextExamId_ = 1;
        for (const auto &ed : dto.exams)
        {
            Exam ex = Exam::fromDTO(ed);
            s.exams_.push_back(ex);
            if (ed.id >= s.nextExamId_)
                s.nextExamId_ = ed.id + 1;
        }
        return s;
    }

    // JSON serialization (for file persistence)
    NLOHMANN_DEFINE_TYPE_INTRUSIVE_WITH_DEFAULT(
        Student, id_, person_, educationLevel_, exams_, nextExamId_)
};

// JSON converters for enum
NLOHMANN_JSON_SERIALIZE_ENUM(
    EducationLevel,
    {
        {EducationLevel::BACHELOR, 0},
        {EducationLevel::SPECIALIST, 1},
        {EducationLevel::MASTER, 2},
    })
