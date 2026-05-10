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

    // Load frontend HTML
    std::string frontendHtml;
    try
    {
        frontendHtml = readFile(frontendFile);
        std::cout << "[Server] Frontend loaded: " << frontendFile << " (" << frontendHtml.size() << " bytes)\n";
    }
    catch (const std::exception &ex)
    {
        std::cerr << "[Server] Warning: " << ex.what() << "\n";
        frontendHtml = "<h1>Frontend not found. Run from project root.</h1>";
    }

    // Create repository
    StudentRepository repo(dataFile);

    // Server context
    ServerContext ctx;
    ctx.repo = &repo;
    ctx.frontendHtml = frontendHtml;

    // Start MHD daemon
    struct MHD_Daemon *daemon = MHD_start_daemon(
        MHD_USE_THREAD_PER_CONNECTION | MHD_USE_INTERNAL_POLLING_THREAD,
        port,
        nullptr, nullptr,      // accept policy callback
        &requestHandler, &ctx, // handler + arg
        MHD_OPTION_NOTIFY_COMPLETED, &requestCompleted, nullptr,
        MHD_OPTION_END);

    if (!daemon)
    {
        std::cerr << "[Server] Failed to start daemon on port " << port << "\n";
        return 1;
    }

    std::cout << "URL:  http://localhost:" << port << "\n";

    std::signal(SIGINT, signalHandler);
    std::signal(SIGTERM, signalHandler);

    while (running)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    std::cout << "[Server] Saving data before exit...\n";
    repo.save();

    MHD_stop_daemon(daemon);
    std::cout << "[Server] Stopped. Goodbye!\n";
    return 0;
}
