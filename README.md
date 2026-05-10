# Lab 4 Variant 1 - Students registry

## Architecture

```
project/
├── backend/
│   ├── models.h       # DTO (Person, Exam, Student, EducationLevel)
│   ├── repository.h   # Storage (in-memory + JSON-file)
│   ├── server.h       # HTTP-handlers (libmicrohttpd)
│   └── main.cpp
├── frontend/
│   └── index.html
├── data/
│   └── students.json
└── Makefile
```

## Classes

| Class               | Type       | Description                          |
| ------------------- | ---------- | ------------------------------------ |
| `EducationLevel`    | enum       | BACHELOR / SPECIALIST / MASTER       |
| `Person`            | non-GUI    | First name, Last name, Birthdate     |
| `PersonDTO`         | DTO        | Person data transfer                 |
| `Exam`              | non-GUI    | Name, Grade (1–100), Date taken      |
| `ExamDTO`           | DTO        | Exam data transfer                   |
| `Student`           | non-GUI    | Person + EducationLevel + List<Exam> |
| `StudentDTO`        | DTO        | Student data transfer                |
| `StudentRepository` | Repository | CRUD + JSON serialization            |

## Validation

### Model level
- First Name / Last Name: cannot be left blank
- Date of Birth / Exam Date: YYYY-MM-DD format, valid year/month/day
- Grade: range 1–100

### API level (returns HTTP 400 + JSON error)
- Check all fields before saving

### GUI Level (JavaScript)
- Client-side validation with field highlighting and error messages
- Confirmation when closing a form with changes

## Data Saving

When the server is shut down (Ctrl+C / SIGTERM), the data is automatically saved to `data/students.json`.  
Upon startup, the data is automatically restored from the file (JSON deserialization).

## Building and Running

```bash
# Dependencies 
# Ubuntu/Debian
sudo apt-get install -y libmicrohttpd-dev nlohmann-json3-dev

# Arch
sudo pacman -S nlohmann-json libmicrohttpd

# Launch
make run
# or: ./student_server --port 8080 --data ./data/students.json --frontend ./frontend/index.html
```

Open browser on: **http://localhost:8080**

## REST API

| Method | URL                                 | Description         |
| ------ | ----------------------------------- | ------------------- |
| GET    | `/api/students`                     | List all students   |
| POST   | `/api/students`                     | Create a student    |
| GET    | `/api/students/{id}`                | Get a student       |
| PUT    | `/api/students/{id}`                | Update a student    |
| DELETE | `/api/students/{id}`                | Remove student      |
| POST   | `/api/students/{id}/exams`          | Add exam            |
| PUT    | `/api/students/{id}/exams/{examId}` | Update exam         |
| DELETE | `/api/students/{id}/exams/{examId}` | Remove exam         |
| GET    | `/health`                           | Server check        |
| GET    | `/`                                 | Frontend (HTML SPA) |
