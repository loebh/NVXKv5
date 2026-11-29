#include "http_server.hpp"
#include <csignal>
#include <cstdlib>
#include <iostream>
#include <string>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shellapi.h>
#endif

namespace {

nvxk_wb::WorkbenchHttpServer* g_server = nullptr;

// Strictly async-signal-safe: only sets a lock-free atomic flag.
void signal_handler(int) {
    if (g_server) g_server->request_stop();
}

void open_web_browser(uint16_t port) {
    const std::string url = "http://127.0.0.1:" + std::to_string(port) + "/";
#if defined(_WIN32)
    ShellExecuteA(nullptr, "open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
#elif defined(__linux__)
    if (std::getenv("DISPLAY") != nullptr) {
        std::string cmd = "xdg-open \"" + url + "\" >/dev/null 2>&1 &";
        int rc = std::system(cmd.c_str());
        (void)rc;
    }
#else
    (void)url;
#endif
}

}  // namespace

int main(int argc, char** argv) {
    uint16_t port = 8765;
    std::string ui_dir = "ui/web";
    std::string results_dir = "results";
    bool no_browser = false;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--port" && i + 1 < argc) {
            const char* pstr = argv[++i];
            char* endp = nullptr;
            const long pval = std::strtol(pstr, &endp, 10);
            if (endp == pstr || *endp != '\0' || pval < 1 || pval > 65535) {
                std::cerr << "[ERROR] Invalid --port value '" << pstr << "' (must be 1..65535).\n";
                return 1;
            }
            port = static_cast<uint16_t>(pval);
        } else if (arg == "--ui-dir" && i + 1 < argc) {
            ui_dir = argv[++i];
        } else if (arg == "--results-dir" && i + 1 < argc) {
            results_dir = argv[++i];
        } else if (arg == "--no-browser") {
            no_browser = true;
        } else if (arg == "--help") {
            std::cout << "NVXK Web Performance Engineering Workbench (v5.0.0 — Web-Only)\n"
                      << "Usage: nvxk_workbench [--port N] [--ui-dir DIR] [--results-dir DIR] [--no-browser]\n";
            return 0;
        }
    }

#if !defined(_WIN32)
    // Prevent process termination if a browser client closes socket mid-transfer
    std::signal(SIGPIPE, SIG_IGN);
#endif

    nvxk_wb::WorkbenchEngine engine;
    nvxk_wb::WorkbenchHttpServer server(engine, ui_dir, results_dir);
    g_server = &server;
    std::signal(SIGINT, signal_handler);
    std::signal(SIGTERM, signal_handler);

    std::cout << "=================================================================\n";
    std::cout << " NVXK Web Performance Engineering Workbench (v5.0.0 — Web-Only)\n";
    std::cout << " Listening on http://127.0.0.1:" << port << "/\n";
    std::cout << " Press Ctrl+C to stop.\n";
    std::cout << "=================================================================\n";

    std::string err;
    auto on_ready = [no_browser](uint16_t bound_port) {
        if (!no_browser) {
            open_web_browser(bound_port);
        }
    };
    if (!server.start(port, err, on_ready)) {
        std::cerr << "[ERROR] Failed to start Workbench server: " << err << "\n";
        return 1;
    }
    return 0;
}