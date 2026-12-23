#ifndef NVXK_HTTP_SERVER_HPP
#define NVXK_HTTP_SERVER_HPP

#include "../../benchmark/runner/workbench_engine.hpp"
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <functional>
#include <mutex>
#include <queue>
#include <string>
#include <thread>
#include <vector>

namespace nvxk_wb {

// Strict loopback allow-list used to reject DNS-rebinding / cross-origin
// requests. Host names are matched exactly (never by prefix); the Origin
// port must match the port the workbench is actually listening on.
bool is_allowed_local_host(const std::string& host);
bool is_allowed_local_origin(const std::string& origin, uint16_t port);

class WorkbenchHttpServer {
public:
    WorkbenchHttpServer(WorkbenchEngine& engine,
                        std::string ui_root_dir,
                        std::string results_dir);
    ~WorkbenchHttpServer();

    bool start(uint16_t port, std::string& out_error,
               const std::function<void(uint16_t)>& on_ready = nullptr);
    void stop();
    // Async-signal-safe stop trigger (lock-free atomic store only)
    void request_stop() noexcept { running_.store(false, std::memory_order_relaxed); }
    uint16_t bound_port() const { return port_; }
    bool is_running() const { return running_.load(); }

    // Exposed for unit testing REST handlers directly without socket overhead
    std::string handle_api_request(const std::string& method,
                                   const std::string& path,
                                   const std::string& body,
                                   int& out_status_code,
                                   std::string& out_content_type);

private:
    void serve_client(intptr_t client_sock);
    void client_worker_loop();
    void stop_workers();

    WorkbenchEngine& engine_;
    std::string ui_root_dir_;
    std::string results_dir_;
    intptr_t listen_sock_ = -1;
    uint16_t port_ = 0;
    std::atomic<bool> running_{false};

    // Bounded worker thread pool (replaces unsafe .detach() threads)
    std::mutex queue_mutex_;
    std::condition_variable queue_cv_;
    std::queue<intptr_t> client_queue_;
    bool workers_stopping_ = false;
    std::vector<std::thread> workers_;
};

}  // namespace nvxk_wb

#endif