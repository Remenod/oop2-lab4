#include "server.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <csignal>
#include <thread>
#include <chrono>
#include <cstring>

static volatile bool running = true;

void signalHandler(int sig)
{
    std::cout << "\n[Server] Signal " << sig << " received, shutting down...\n";
    running = false;
}

std::string readFile(const std::string &path)
{
    std::ifstream f(path, std::ios::binary);
    if (!f)
        throw std::runtime_error("Cannot open: " + path);
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

int main(int argc, char *argv[])
{
    int port = 8080;
    std::string dataFile = "./data/students.json";
    std::string frontendFile = "./frontend/index.html";

    for (int i = 1; i < argc; ++i)
    {
        if (strcmp(argv[i], "--port") == 0 && i + 1 < argc)
            port = std::stoi(argv[++i]);
        if (strcmp(argv[i], "--data") == 0 && i + 1 < argc)
            dataFile = argv[++i];
        if (strcmp(argv[i], "--frontend") == 0 && i + 1 < argc)
            frontendFile = argv[++i];
    }
    return 0;
}
