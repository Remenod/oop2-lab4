CXX      = g++
CXXFLAGS = -std=c++17 -O2 -Wall -I/usr/include/nlohmann
LIBS     = -lmicrohttpd -lpthread
TARGET   = student_server
SRC      = backend/main.cpp

.PHONY: all clean run install-deps

all: $(TARGET)

$(TARGET): $(SRC) backend/models.h backend/repository.h backend/server.h
	$(CXX) $(CXXFLAGS) $(SRC) $(LIBS) -o $(TARGET)

run: $(TARGET)
	mkdir -p data
	./$(TARGET) --port 8080 --data ./data/students.json --frontend ./frontend/index.html

clean:
	rm -f $(TARGET)
