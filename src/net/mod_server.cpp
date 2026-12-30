// The server's side of the mod downloads (see mod_server.h).
#define _WINSOCK_DEPRECATED_NO_WARNINGS   // (inet_ntoa, as the game's other sockets)
#include "net/tcp_sockets.h"

#include "net/mod_server.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <utility>

namespace {

using Clock = std::chrono::steady_clock;
using std::chrono::milliseconds;

constexpr size_t MAX_REQUEST = 4096;
constexpr size_t PIECE = 64 * 1024;
// A request has to be there after this, and what is sent has to be taken.
constexpr milliseconds REQUEST_TIME{10000}, SEND_TIME{30000}, LINGER_TIME{2000};
constexpr long WAIT_MICROSECONDS = 50000;
constexpr size_t MAX_NOTES = 100;

int HexDigit(char c)
{
    return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
}

std::string Decoded(const std::string &text)
{
    std::string decoded;
    for (size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '%' && i + 2 < text.size() && HexDigit(text[i + 1]) >= 0 && HexDigit(text[i + 2]) >= 0) {
            decoded += static_cast<char>(HexDigit(text[i + 1]) * 16 + HexDigit(text[i + 2]));
            i += 2;
        } else {
            decoded += text[i];
        }
    }
    return decoded;
}

std::string Head(const char *status, const char *type, uint64_t size)
{
    return std::string("HTTP/1.1 ") + status + "\r\nContent-Type: " + type + "\r\nContent-Length: " + std::to_string(size) +
           "\r\nConnection: close\r\n\r\n";
}

}  // namespace

struct C_ModServer::S_Connection {
    SOCKET socket = INVALID_SOCKET;
    unsigned long address = 0;
    std::string peer;
    std::string in;                     // the request, as far as it came
    std::string out;                    // to send, from `sent` on; then the file
    size_t sent = 0;
    std::FILE *file = nullptr;
    uint64_t left = 0;                  // of the file, not yet in `out`
    std::string name;                   // the file's
    bool answered = false, lingering = false, dead = false;
    Clock::time_point until;            // ended then

    bool HasMore() const { return sent < out.size() || left > 0; }
};

bool C_ModServer::Start(int port, std::vector<S_Shared> mods, int speed, std::string *error)
{
    Stop();
    if (port < 0 || port > 0xFFFF) {
        *error = "there is no such port";
        return false;
    }
    WSADATA data;
    WSAStartup(0x202, &data);
    const SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    sockaddr_in address = {};
    address.sin_family = AF_INET;
    address.sin_port = htons(static_cast<u_short>(port));
    address.sin_addr.s_addr = htonl(INADDR_ANY);
#if !defined(_WIN32)
    // (A server started again binds while its old connections linger. Not on Windows, where the option lets a
    // second process take a port that is in use.)
    int on = 1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char *>(&on), sizeof on);
#endif
    socklen_t size = sizeof address;
    if (s == INVALID_SOCKET || bind(s, reinterpret_cast<const sockaddr *>(&address), sizeof address) != 0 || listen(s, 8) != 0 ||
        getsockname(s, reinterpret_cast<sockaddr *>(&address), &size) != 0) {
        *error = "the port cannot be opened (in use, or not allowed)";
        if (s != INVALID_SOCKET)
            closesocket(s);
        WSACleanup();
        return false;
    }
    tcp::SetNonBlocking(s);
    m_listener = static_cast<uintptr_t>(s);
    m_port = ntohs(address.sin_port);
    m_mods = std::move(mods);
    m_speed = speed;
    m_stop = false;
    m_thread = std::thread([this] { Run(); });
    return true;
}

void C_ModServer::Stop()
{
    if (!m_thread.joinable())
        return;
    m_stop = true;
    m_thread.join();
    closesocket(static_cast<SOCKET>(m_listener));
    WSACleanup();
    m_port = 0;
}

std::vector<std::string> C_ModServer::TakeNotes()
{
    std::vector<std::string> notes;
    std::lock_guard<std::mutex> lock(m_lock);
    notes.swap(m_notes);
    return notes;
}

void C_ModServer::Note(const std::string &text)
{
    std::lock_guard<std::mutex> lock(m_lock);
    if (m_notes.size() < MAX_NOTES)
        m_notes.push_back(text);
}

void C_ModServer::Accept(std::vector<S_Connection> &connections)
{
    for (;;) {
        sockaddr_in from = {};
        socklen_t size = sizeof from;
        const SOCKET s = accept(static_cast<SOCKET>(m_listener), reinterpret_cast<sockaddr *>(&from), &size);
        if (s == INVALID_SOCKET)
            return;
        const unsigned long address = from.sin_addr.s_addr;
        const auto same = std::count_if(connections.begin(), connections.end(),
                                        [address](const S_Connection &c) { return c.address == address; });
        if (connections.size() >= MAX_CONNECTIONS || static_cast<size_t>(same) >= MAX_FROM_ADDRESS || !tcp::FitsSelect(s)) {
            closesocket(s);
            continue;
        }
        tcp::SetNonBlocking(s);
        S_Connection connection;
        connection.socket = s;
        connection.address = address;
        connection.peer = inet_ntoa(from.sin_addr);
        connection.until = Clock::now() + REQUEST_TIME;
        connections.push_back(std::move(connection));
    }
}

void C_ModServer::Answer(S_Connection &connection)
{
    connection.answered = true;
    connection.until = Clock::now() + SEND_TIME;
    const std::string line = connection.in.substr(0, connection.in.find('\r'));
    const size_t begin = line.find(' '), end = line.find(' ', begin + 1);
    if (begin == std::string::npos || end == std::string::npos || line.compare(0, begin, "GET") != 0) {
        connection.out = Head("400 Bad Request", "text/plain", 0);
        return;
    }
    const std::string path = Decoded(line.substr(begin + 1, end - begin - 1));
    if (path == "/mods.toml") {
        connection.out = Head("200 OK", "text/plain; charset=utf-8", m_list.size()) + m_list;
        return;
    }
    // (Only the names in the list: a path never comes from the request.)
    const std::string folder = "/mods/";
    for (const S_Shared &shared : m_mods) {
        if (!shared.mod.CanBeFetched() || path != folder + shared.mod.file)
            continue;
        connection.file = std::fopen(shared.path.c_str(), "rb");
        if (!connection.file)
            break;
        connection.left = shared.mod.size;
        connection.name = shared.mod.file;
        connection.out = Head("200 OK", "application/octet-stream", shared.mod.size);
        Note(shared.mod.file + " is being sent to " + connection.peer);
        return;
    }
    connection.out = Head("404 Not Found", "text/plain", 0);
}

void C_ModServer::Run()
{
    // What the players compare with. (Who asks meanwhile waits: the port is open.)
    for (S_Shared &shared : m_mods) {
        if (shared.path.empty())
            continue;
        uint64_t size = 0;
        std::string hash;
        if (mod_share::HashFile(shared.path, m_stop, size, hash)) {
            shared.mod.size = size;
            shared.mod.hash = hash;
        } else if (!m_stop) {
            Note(shared.mod.file + " cannot be read, so it is not given out");
        }
    }
    std::vector<mod_share::S_Mod> mods;
    for (const S_Shared &shared : m_mods)
        mods.push_back(shared.mod);
    m_list = mod_share::WriteList(mods);

    std::vector<S_Connection> connections;
    const double speed = m_speed * 1024.0;              // bytes a second, 0: no limit
    double allowed = 0.0;                               // bytes that may go out now
    size_t first = 0;                                   // who may send first
    Clock::time_point last = Clock::now();
    while (!m_stop) {
        const Clock::time_point before = Clock::now();
        if (speed > 0.0)
            allowed = std::min(allowed + speed * std::chrono::duration<double>(before - last).count(), speed / 4.0);
        last = before;
        const bool maySend = speed <= 0.0 || allowed >= 1.0;
        fd_set readable, writable;
        FD_ZERO(&readable);
        FD_ZERO(&writable);
        FD_SET(static_cast<SOCKET>(m_listener), &readable);
        SOCKET highest = static_cast<SOCKET>(m_listener);
        for (const S_Connection &connection : connections) {
            highest = std::max(highest, connection.socket);
            if (!connection.answered || connection.lingering)
                FD_SET(connection.socket, &readable);
            else if (maySend)
                FD_SET(connection.socket, &writable);
        }
        timeval wait = {0, maySend ? WAIT_MICROSECONDS : WAIT_MICROSECONDS / 5};
        if (select(static_cast<int>(highest) + 1, &readable, &writable, nullptr, &wait) < 0)
            std::this_thread::sleep_for(milliseconds(10));

        const Clock::time_point now = Clock::now();
        for (size_t i = 0; i < connections.size(); ++i) {
            S_Connection &connection = connections[(first + i) % connections.size()];
            if (!connection.answered || connection.lingering) {
                char buffer[1024];
                const int got = static_cast<int>(recv(connection.socket, buffer, static_cast<int>(sizeof buffer), 0));
                if (got == 0 || (got < 0 && !tcp::WouldBlock()))
                    connection.dead = true;
                if (got > 0 && !connection.lingering) {
                    connection.in.append(buffer, static_cast<size_t>(got));
                    if (connection.in.find("\r\n\r\n") != std::string::npos)
                        Answer(connection);
                    else if (connection.in.size() > MAX_REQUEST)
                        connection.dead = true;
                }
            }
            if (connection.answered && !connection.lingering && !connection.dead && connection.HasMore() &&
                (speed <= 0.0 || allowed >= 1.0)) {
                if (connection.sent == connection.out.size()) {
                    connection.out.resize(static_cast<size_t>(std::min<uint64_t>(connection.left, PIECE)));
                    connection.sent = 0;
                    // (Shorter than it was: the file was changed. The player's game sees that it is not all.)
                    if (std::fread(&connection.out[0], 1, connection.out.size(), connection.file) != connection.out.size()) {
                        connection.dead = true;
                        continue;
                    }
                    connection.left -= connection.out.size();
                }
                size_t piece = connection.out.size() - connection.sent;
                if (speed > 0.0)
                    piece = std::min(piece, static_cast<size_t>(std::max(1.0, allowed / static_cast<double>(connections.size()))));
                const int went = static_cast<int>(send(connection.socket, connection.out.data() + connection.sent,
                                                       static_cast<int>(piece), tcp::SEND_FLAGS));
                if (went > 0) {
                    connection.sent += static_cast<size_t>(went);
                    connection.until = now + SEND_TIME;
                    allowed -= speed > 0.0 ? went : 0.0;
                } else if (went < 0 && !tcp::WouldBlock()) {
                    connection.dead = true;
                }
            }
            if (connection.answered && !connection.lingering && !connection.dead && !connection.HasMore()) {
                // (Closing at once, with something of the player's unread, could cost it the end of the answer.)
                shutdown(connection.socket, tcp::SHUTDOWN_SEND);
                connection.lingering = true;
                connection.until = now + LINGER_TIME;
                if (!connection.name.empty())
                    Note(connection.name + " was sent to " + connection.peer);
            }
            if (now >= connection.until)
                connection.dead = true;
        }
        if (!connections.empty())
            first = (first + 1) % connections.size();
        for (size_t i = connections.size(); i-- > 0;) {
            if (!connections[i].dead)
                continue;
            closesocket(connections[i].socket);
            if (connections[i].file)
                std::fclose(connections[i].file);
            connections.erase(connections.begin() + static_cast<std::ptrdiff_t>(i));
        }
        if (FD_ISSET(static_cast<SOCKET>(m_listener), &readable))
            Accept(connections);
    }
    for (S_Connection &connection : connections) {
        closesocket(connection.socket);
        if (connection.file)
            std::fclose(connection.file);
    }
}
