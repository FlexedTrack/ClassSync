#include "database.h"
#include "routes.h"

#include <cstdint>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

// Reads a setting from an environment variable, e.g. $env:PORT = "9000" in PowerShell.
std::string setting(const char* name, const std::string& fallback) {
    const char* const value = std::getenv(name);
    return value && *value ? value : fallback;
}

std::uint16_t read_port() {
    const std::string text = setting("PORT", "8080");
    const bool digits_only = text.find_first_not_of("0123456789") == std::string::npos;
    const int port = digits_only && text.size() <= 5 ? std::stoi(text) : 0;
    if (port < 1 || port > 65535) throw std::runtime_error("PORT must be between 1 and 65535");
    return static_cast<std::uint16_t>(port);
}

// On Windows, Crow can start on a port that another server is already using, and requests
// then go to whichever started first. Claiming the port briefly turns that into a clear error.
void require_free_port(const std::string& host, std::uint16_t port) {
    asio::io_context context;
    asio::ip::tcp::acceptor acceptor(context);
    asio::error_code error;
    const asio::ip::tcp::endpoint endpoint(asio::ip::make_address(host), port);
    acceptor.open(endpoint.protocol());
    acceptor.bind(endpoint, error);
    if (error) {
        throw std::runtime_error("Port " + std::to_string(port) +
                                 " is not available. Is the server already running? (" +
                                 error.message() + ")");
    }
}

}  // namespace

int main() {
    try {
        // 127.0.0.1 accepts connections from this computer only. Use 0.0.0.0 to allow others.
        const std::string host = setting("HOST", "127.0.0.1");
        const std::uint16_t port = read_port();
        require_free_port(host, port);

        Database database(setting("DB_PATH", "timetable.db"));
        App app;

        app.get_middleware<crow::CORSHandler>()
            .global()
            .origin(setting("ALLOWED_ORIGIN", "*"))
            .headers("Content-Type", "Authorization")
            .methods(crow::HTTPMethod::Get, crow::HTTPMethod::Post, crow::HTTPMethod::Put,
                     crow::HTTPMethod::Delete);

        register_routes(app, database);

        std::cout << "Timetable backend: http://" << host << ":" << port
                  << "  (press Ctrl+C to stop)" << std::endl;
        app.loglevel(crow::LogLevel::Warning).bindaddr(host).port(port).multithreaded().run();
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Could not start: " << error.what() << std::endl;
        return 1;
    }
}
