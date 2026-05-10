#pragma once
#include "models.h"
#include <mutex>
#include <fstream>
#include <iostream>
#include <stdexcept>

class StudentRepository
{
    std::vector<Student> students_;
    int nextId_ = 1;
    std::string filePath_;
    mutable std::mutex mutex_;

public:
    explicit StudentRepository(const std::string &filePath)
        : filePath_(filePath) { load(); }

    // ── CRUD ────────────────────────────────────

    std::vector<Student> getAll() const
    {
        std::lock_guard<std::mutex> lock(mutex_);
        return students_;
    }

    const Student *findById(int id) const
    {
        for (const auto &s : students_)
            if (s.id() == id)
                return &s;
        return nullptr;
    }

    Student &findByIdRef(int id)
    {
        for (auto &s : students_)
            if (s.id() == id)
                return s;
        throw std::runtime_error("Student not found: " + std::to_string(id));
    }

    Student create(const StudentDTO &dto)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        StudentDTO d = dto;
        d.id = nextId_++;
        Student s = Student::fromDTO(d);
        s.validate();
        students_.push_back(s);
        saveUnlocked();
        return students_.back();
    }

    Student update(int id, const StudentDTO &dto)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        Student &s = findByIdRef(id);
        StudentDTO d = dto;
        d.id = id;
        // Preserve exams — update only person & educationLevel
        d.exams.clear();
        for (const auto &e : s.exams())
            d.exams.push_back(e.toDTO());
        Student updated = Student::fromDTO(d);
        updated.validate();
        s = updated;
        saveUnlocked();
        return s;
    }

    bool remove(int id)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = std::remove_if(students_.begin(), students_.end(),
                                 [id](const Student &s)
                                 { return s.id() == id; });
        if (it == students_.end())
            return false;
        students_.erase(it, students_.end());
        saveUnlocked();
        return true;
    }

    // ── Exam operations ──────────────────────────

    Exam addExam(int studentId, const ExamDTO &dto)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        Student &s = findByIdRef(studentId);
        Exam &e = s.addExam(dto);
        saveUnlocked();
        return e;
    }

    bool updateExam(int studentId, int examId, const ExamDTO &dto)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        Student &s = findByIdRef(studentId);
        bool ok = s.updateExam(examId, dto);
        if (ok)
            saveUnlocked();
        return ok;
    }

    bool deleteExam(int studentId, int examId)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        Student &s = findByIdRef(studentId);
        bool ok = s.deleteExam(examId);
        if (ok)
            saveUnlocked();
        return ok;
    }

    // ── Persistence ──────────────────────────────

    void save()
    {
        std::lock_guard<std::mutex> lock(mutex_);
        saveUnlocked();
    }

private:
    void saveUnlocked()
    {
        try
        {
            json j;
            j["nextId"] = nextId_;
            j["students"] = json::array();
            for (const auto &s : students_)
            {
                json sj = s; // uses NLOHMANN_DEFINE_TYPE_INTRUSIVE
                j["students"].push_back(sj);
            }
            std::ofstream f(filePath_);
            if (!f)
                throw std::runtime_error("Cannot open file: " + filePath_);
            f << j.dump(2);
            std::cout << "[Repo] Saved " << students_.size() << " students to " << filePath_ << "\n";
        }
        catch (const std::exception &ex)
        {
            std::cerr << "[Repo] Save error: " << ex.what() << "\n";
        }
    }

    void load()
    {
        std::ifstream f(filePath_);
        if (!f)
        {
            std::cout << "[Repo] No data file found, starting fresh.\n";
            return;
        }
        try
        {
            json j;
            f >> j;
            nextId_ = j.value("nextId", 1);
            students_.clear();
            for (const auto &sj : j.value("students", json::array()))
            {
                Student s = sj.get<Student>();
                students_.push_back(s);
            }
            std::cout << "[Repo] Loaded " << students_.size() << " students from " << filePath_ << "\n";
        }
        catch (const std::exception &ex)
        {
            std::cerr << "[Repo] Load error: " << ex.what() << "\n";
        }
    }
};
