#pragma once
#include "repository.h"
#include <microhttpd.h>
#include <string>
#include <sstream>
#include <map>
#include <functional>
#include <iostream>
#include <regex>

static json studentToJson(const Student &s)
{
    json j;
    j["id"] = s.id();
    j["firstName"] = s.person().firstName();
    j["lastName"] = s.person().lastName();
    j["birthDate"] = s.person().birthDate();
    j["educationLevel"] = static_cast<int>(s.educationLevel());
    j["educationLevelName"] = educationLevelToString(s.educationLevel());
    j["averageGrade"] = s.averageGrade();
    j["shortString"] = s.toStringShort();
    j["fullString"] = s.toString();
    j["exams"] = json::array();
    for (const auto &e : s.exams())
    {
        json ej;
        ej["id"] = e.id();
        ej["name"] = e.name();
        ej["grade"] = e.grade();
        ej["examDate"] = e.examDate();
        ej["string"] = e.toString();
        j["exams"].push_back(ej);
    }
    return j;
}

struct ConnState
{
    std::string body;
};

static MHD_Result sendResponse(
    struct MHD_Connection *conn,
    unsigned int statusCode,
    const std::string &body,
    const std::string &contentType = "application/json; charset=utf-8")
{
    struct MHD_Response *resp = MHD_create_response_from_buffer(
        body.size(),
        const_cast<char *>(body.c_str()),
        MHD_RESPMEM_MUST_COPY);

    MHD_add_response_header(resp, "Content-Type", contentType.c_str());
    // CORS headers
    MHD_add_response_header(resp, "Access-Control-Allow-Origin", "*");
    MHD_add_response_header(resp, "Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS");
    MHD_add_response_header(resp, "Access-Control-Allow-Headers", "Content-Type");

    MHD_Result ret = MHD_queue_response(conn, statusCode, resp);
    MHD_destroy_response(resp);
    return ret;
}

static MHD_Result sendJson(struct MHD_Connection *conn, unsigned int status, const json &j)
{
    return sendResponse(conn, status, j.dump());
}

static MHD_Result sendError(struct MHD_Connection *conn, unsigned int status, const std::string &msg)
{
    json j = {{"error", msg}};
    return sendJson(conn, status, j);
}

// URL pattern categories
enum class UrlPattern
{
    UNKNOWN,
    STUDENTS,
    STUDENT_ID,
    STUDENT_EXAMS,
    EXAM_ID
};

struct ParsedUrl
{
    UrlPattern pattern = UrlPattern::UNKNOWN;
    int studentId = -1;
    int examId = -1;
};

static ParsedUrl parseUrl(const std::string &url)
{
    ParsedUrl result;
    static const std::regex rxExamId(R"(/api/students/(\d+)/exams/(\d+))");
    static const std::regex rxExams(R"(/api/students/(\d+)/exams)");
    static const std::regex rxStudentId(R"(/api/students/(\d+))");
    static const std::regex rxStudents(R"(/api/students)");
    std::smatch m;
    if (std::regex_match(url, m, rxExamId))
    {
        result.pattern = UrlPattern::EXAM_ID;
        result.studentId = std::stoi(m[1]);
        result.examId = std::stoi(m[2]);
    }
    else if (std::regex_match(url, m, rxExams))
    {
        result.pattern = UrlPattern::STUDENT_EXAMS;
        result.studentId = std::stoi(m[1]);
    }
    else if (std::regex_match(url, m, rxStudentId))
    {
        result.pattern = UrlPattern::STUDENT_ID;
        result.studentId = std::stoi(m[1]);
    }
    else if (std::regex_match(url, m, rxStudents))
    {
        result.pattern = UrlPattern::STUDENTS;
    }
    return result;
}

struct ServerContext
{
    StudentRepository *repo;
    std::string frontendHtml;
};

static MHD_Result requestHandler(
    void *cls,
    struct MHD_Connection *conn,
    const char *url_cstr,
    const char *method_cstr,
    const char * /*version*/,
    const char *upload_data,
    size_t *upload_data_size,
    void **con_cls)
{
    auto *ctx = static_cast<ServerContext *>(cls);
    std::string url = url_cstr;
    std::string method = method_cstr;

    // ── First call: allocate state ──────────────
    if (*con_cls == nullptr)
    {
        auto *state = new ConnState();
        *con_cls = state;
        return MHD_YES;
    }

    auto *state = static_cast<ConnState *>(*con_cls);

    // ── Accumulate POST body ─────────────────────
    if (*upload_data_size > 0)
    {
        state->body.append(upload_data, *upload_data_size);
        *upload_data_size = 0;
        return MHD_YES;
    }

    // ── Handle OPTIONS (preflight) ───────────────
    if (method == "OPTIONS")
    {
        delete state;
        *con_cls = nullptr;
        return sendResponse(conn, MHD_HTTP_NO_CONTENT, "");
    }

    // ── Serve frontend ───────────────────────────
    if (url == "/" || url == "/index.html")
    {
        delete state;
        *con_cls = nullptr;
        return sendResponse(conn, MHD_HTTP_OK, ctx->frontendHtml, "text/html; charset=utf-8");
    }

    // ── Health check ─────────────────────────────
    if (url == "/health")
    {
        delete state;
        *con_cls = nullptr;
        return sendJson(conn, MHD_HTTP_OK, {{"status", "ok"}});
    }

    // ── API routes ───────────────────────────────
    MHD_Result result = MHD_NO;

    try
    {
        ParsedUrl pu = parseUrl(url);

        // GET /api/students
        if (method == "GET" && pu.pattern == UrlPattern::STUDENTS)
        {
            auto students = ctx->repo->getAll();
            json arr = json::array();
            for (const auto &s : students)
                arr.push_back(studentToJson(s));
            result = sendJson(conn, MHD_HTTP_OK, arr);
        }
        // POST /api/students
        else if (method == "POST" && pu.pattern == UrlPattern::STUDENTS)
        {
            auto body = json::parse(state->body);
            StudentDTO dto;
            dto.person.firstName = body.value("firstName", "");
            dto.person.lastName = body.value("lastName", "");
            dto.person.birthDate = body.value("birthDate", "");
            dto.educationLevel = body.value("educationLevel", 0);
            Student created = ctx->repo->create(dto);
            result = sendJson(conn, MHD_HTTP_CREATED, studentToJson(created));
        }
        // GET /api/students/{id}
        else if (method == "GET" && pu.pattern == UrlPattern::STUDENT_ID)
        {
            const Student *s = ctx->repo->findById(pu.studentId);
            if (!s)
                result = sendError(conn, MHD_HTTP_NOT_FOUND, "Student not found");
            else
                result = sendJson(conn, MHD_HTTP_OK, studentToJson(*s));
        }
        // PUT /api/students/{id}
        else if (method == "PUT" && pu.pattern == UrlPattern::STUDENT_ID)
        {
            auto body = json::parse(state->body);
            StudentDTO dto;
            dto.person.firstName = body.value("firstName", "");
            dto.person.lastName = body.value("lastName", "");
            dto.person.birthDate = body.value("birthDate", "");
            dto.educationLevel = body.value("educationLevel", 0);
            Student updated = ctx->repo->update(pu.studentId, dto);
            result = sendJson(conn, MHD_HTTP_OK, studentToJson(updated));
        }
        // DELETE /api/students/{id}
        else if (method == "DELETE" && pu.pattern == UrlPattern::STUDENT_ID)
        {
            bool ok = ctx->repo->remove(pu.studentId);
            if (!ok)
                result = sendError(conn, MHD_HTTP_NOT_FOUND, "Student not found");
            else
                result = sendJson(conn, MHD_HTTP_OK, {{"deleted", pu.studentId}});
        }
        // POST /api/students/{id}/exams
        else if (method == "POST" && pu.pattern == UrlPattern::STUDENT_EXAMS)
        {
            auto body = json::parse(state->body);
            ExamDTO dto;
            dto.name = body.value("name", "");
            dto.grade = body.value("grade", 0);
            dto.examDate = body.value("examDate", "");
            Exam exam = ctx->repo->addExam(pu.studentId, dto);
            json ej;
            ej["id"] = exam.id();
            ej["name"] = exam.name();
            ej["grade"] = exam.grade();
            ej["examDate"] = exam.examDate();
            ej["string"] = exam.toString();
            result = sendJson(conn, MHD_HTTP_CREATED, ej);
        }
        // PUT /api/students/{id}/exams/{examId}
        else if (method == "PUT" && pu.pattern == UrlPattern::EXAM_ID)
        {
            auto body = json::parse(state->body);
            ExamDTO dto;
            dto.name = body.value("name", "");
            dto.grade = body.value("grade", 0);
            dto.examDate = body.value("examDate", "");
            bool ok = ctx->repo->updateExam(pu.studentId, pu.examId, dto);
            if (!ok)
                result = sendError(conn, MHD_HTTP_NOT_FOUND, "No exam found");
            else
            {
                const Student *s = ctx->repo->findById(pu.studentId);
                result = sendJson(conn, MHD_HTTP_OK, studentToJson(*s));
            }
        }
        // DELETE /api/students/{id}/exams/{examId}
        else if (method == "DELETE" && pu.pattern == UrlPattern::EXAM_ID)
        {
            bool ok = ctx->repo->deleteExam(pu.studentId, pu.examId);
            if (!ok)
                result = sendError(conn, MHD_HTTP_NOT_FOUND, "No exam found");
            else
            {
                const Student *s = ctx->repo->findById(pu.studentId);
                if (s)
                    result = sendJson(conn, MHD_HTTP_OK, studentToJson(*s));
                else
                    result = sendJson(conn, MHD_HTTP_OK, {{"deleted", true}});
            }
        }
        else
        {
            result = sendError(conn, MHD_HTTP_NOT_FOUND, "Route not found: " + method + " " + url);
        }
    }
    catch (const std::invalid_argument &ex)
    {
        result = sendError(conn, MHD_HTTP_BAD_REQUEST, ex.what());
    }
    catch (const std::runtime_error &ex)
    {
        result = sendError(conn, MHD_HTTP_NOT_FOUND, ex.what());
    }
    catch (const json::exception &ex)
    {
        result = sendError(conn, MHD_HTTP_BAD_REQUEST, std::string("JSON error: ") + ex.what());
    }
    catch (const std::exception &ex)
    {
        result = sendError(conn, MHD_HTTP_INTERNAL_SERVER_ERROR, ex.what());
    }

    delete state;
    *con_cls = nullptr;
    return result;
}

// Cleanup callback
static void requestCompleted(void *, struct MHD_Connection *,
                             void **con_cls, enum MHD_RequestTerminationCode)
{
    if (*con_cls)
    {
        delete static_cast<ConnState *>(*con_cls);
        *con_cls = nullptr;
    }
}
