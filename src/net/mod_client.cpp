// The player's side of the mod downloads (see mod_client.h).
#define _WINSOCK_DEPRECATED_NO_WARNINGS
#include "net/tcp_sockets.h"

#include "net/mod_client.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <utility>

namespace {

using Clock = std::chrono::steady_clock;
using std::chrono::milliseconds;

constexpr size_t MAX_HEAD = 8192;
constexpr milliseconds CONNECT_TIME{8000}, SILENCE_TIME{30000};
constexpr long WAIT_MICROSECONDS = 100000;

// Waits a little for the socket; true when it can be read (written).
bool IsReady(SOCKET s, bool write)
{
    fd_set set, failed;
    FD_ZERO(&set);
    FD_ZERO(&failed);
    FD_SET(s, &set);
    FD_SET(s, &failed);                 // (where Winsock says that a connection failed)
    timeval wait = {0, WAIT_MICROSECONDS};
    return select(static_cast<int>(s) + 1, write ? nullptr : &set, write ? &set : nullptr, &failed, &wait) > 0;
}

// A name in a URL.
std::string Encoded(const std::string &text)
{
    std::string encoded;
    for (const char c : text) {
        if (std::isalnum(static_cast<unsigned char>(c)) || c == '.' || c == '-' || c == '_') {
            encoded += c;
        } else {
            char code[4];
            std::snprintf(code, sizeof code, "%%%02X", static_cast<unsigned>(static_cast<unsigned char>(c)));
            encoded += code;
        }
    }
    return encoded;
}

// The answer's Content-Length; -1 when it says none, or is not "200".
int64_t LengthOf(std::string head)
{
    if (head.size() < 13 || head.compare(0, 7, "HTTP/1.") != 0 || head.compare(8, 5, " 200 ") != 0)
        return -1;
    std::transform(head.begin(), head.end(), head.begin(), [](char c) { return static_cast<char>(std::tolower(static_cast<unsigned char>(c))); });
    const std::string key = "\r\ncontent-length:";
    const size_t at = head.find(key);
    if (at == std::string::npos)
        return -1;
    const size_t begin = head.find_first_not_of(' ', at + key.size());
    const size_t end = head.find_first_not_of("0123456789", begin);
    if (begin == std::string::npos || end == begin || end == std::string::npos || end - begin > 12)
        return -1;
    return std::strtoll(head.c_str() + begin, nullptr, 10);
}

std::string PartOf(const C_ModClient::S_Fetch &file)
{
    return file.path + ".part";
}

struct S_Winsock {
    S_Winsock()
    {
        WSADATA data;
        WSAStartup(0x202, &data);
    }
    ~S_Winsock() { WSACleanup(); }
};

struct S_Socket {
    SOCKET s = INVALID_SOCKET;
    ~S_Socket()
    {
        if (s != INVALID_SOCKET)
            closesocket(s);
    }
};

}  // namespace

void C_ModClient::Ask(uint32_t address, int port, std::vector<S_Own> own)
{
    Cancel();
    m_address = address;
    m_port = port;
    m_mods.clear();
    m_own = std::move(own);
    m_state = ASKING;
    m_thread = std::thread([this] { RunAsk(); });
}

void C_ModClient::Fetch(std::vector<S_Fetch> files)
{
    Cancel();
    m_files = std::move(files);
    uint64_t total = 0;
    for (const S_Fetch &file : m_files)
        total += file.mod.size;
    {
        std::lock_guard<std::mutex> lock(m_lock);
        m_total = total;
        m_done = 0;
    }
    m_state = FETCHING;
    m_thread = std::thread([this] { RunFetch(); });
}

void C_ModClient::Cancel()
{
    m_stop = true;
    if (m_thread.joinable())
        m_thread.join();
    m_stop = false;
    m_state = IDLE;
}

std::string C_ModClient::Error()
{
    std::lock_guard<std::mutex> lock(m_lock);
    return m_error;
}

void C_ModClient::Fail(const std::string &why)
{
    {
        std::lock_guard<std::mutex> lock(m_lock);
        m_error = why;
    }
    m_state = FAILED;
}

template <class Take>
bool C_ModClient::Get(const std::string &path, uint64_t size, uint64_t most, Take take, std::string &error)
{
    const S_Winsock winsock;
    S_Socket connection;
    connection.s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (connection.s == INVALID_SOCKET || !tcp::FitsSelect(connection.s)) {
        error = "no socket";
        return false;
    }
    tcp::SetNonBlocking(connection.s);
    sockaddr_in address = {};
    address.sin_family = AF_INET;
    address.sin_port = htons(static_cast<u_short>(m_port));
    address.sin_addr.s_addr = m_address;
    Clock::time_point until = Clock::now() + CONNECT_TIME;
    if (connect(connection.s, reinterpret_cast<const sockaddr *>(&address), sizeof address) != 0) {
        bool ready = tcp::IsConnecting();
        while (ready && !IsReady(connection.s, true))
            ready = !m_stop && Clock::now() < until;
        int problem = 0;
        socklen_t length = sizeof problem;
        if (!ready || getsockopt(connection.s, SOL_SOCKET, tcp::SOCKET_ERROR_OPTION, reinterpret_cast<char *>(&problem), &length) != 0 ||
            problem != 0) {
            error = "the server's download port does not answer";
            return false;
        }
    }

    const std::string request = "GET " + path + " HTTP/1.1\r\nHost: " + inet_ntoa(address.sin_addr) + ":" + std::to_string(m_port) +
                                "\r\nConnection: close\r\n\r\n";
    until = Clock::now() + SILENCE_TIME;
    for (size_t sent = 0; sent < request.size();) {
        const int went = static_cast<int>(send(connection.s, request.data() + sent, static_cast<int>(request.size() - sent), tcp::SEND_FLAGS));
        if (went > 0) {
            sent += static_cast<size_t>(went);
        } else if (m_stop || !tcp::WouldBlock() || Clock::now() >= until) {
            error = "the connection was lost";
            return false;
        } else {
            IsReady(connection.s, true);
        }
    }

    std::string head;
    bool inBody = false;
    uint64_t left = 0;
    std::vector<char> buffer(64 * 1024);
    while (!inBody || left > 0) {
        if (m_stop || Clock::now() >= until) {
            error = "the server does not answer";
            return false;
        }
        const int got = static_cast<int>(recv(connection.s, buffer.data(), static_cast<int>(buffer.size()), 0));
        if (got == 0 || (got < 0 && !tcp::WouldBlock())) {
            error = "the connection was lost";
            return false;
        }
        if (got < 0) {
            IsReady(connection.s, false);
            continue;
        }
        until = Clock::now() + SILENCE_TIME;
        const char *data = buffer.data();
        auto count = static_cast<size_t>(got);
        if (!inBody) {
            const size_t before = head.size();
            head.append(data, count);
            const size_t end = head.find("\r\n\r\n");
            if (end == std::string::npos) {
                if (head.size() <= MAX_HEAD)
                    continue;
                error = "the server's answer cannot be read";
                return false;
            }
            const size_t body = end + 4;                // (after `before`: the end was not there yet)
            data += body - before;
            count -= body - before;
            head.resize(body);
            const int64_t length = LengthOf(head);
            if (length < 0 || static_cast<uint64_t>(length) > most || (size != 0 && static_cast<uint64_t>(length) != size)) {
                error = length < 0 ? "the server does not have it" : "it has another size than the server said";
                return false;
            }
            inBody = true;
            left = static_cast<uint64_t>(length);
        }
        const auto taken = static_cast<size_t>(std::min<uint64_t>(count, left));
        if (taken > 0 && !take(data, taken)) {
            error = "it cannot be written to the disk";
            return false;
        }
        left -= taken;
    }
    return true;
}

void C_ModClient::RunAsk()
{
    std::string text, error;
    const auto take = [&text](const char *data, size_t size) {
        text.append(data, size);
        return true;
    };
    if (!Get("/mods.toml", 0, mod_share::MAX_LIST_SIZE, take, error) || !mod_share::ReadList(text, m_mods, error)) {
        Fail(error);
        return;
    }
    // The checksums of the player's own archives, of those only that can be one of the server's.
    for (S_Own &own : m_own) {
        std::FILE *const file = own.path.empty() ? nullptr : std::fopen(own.path.c_str(), "rb");
        if (!file)
            continue;
        const long size = std::fseek(file, 0, SEEK_END) == 0 ? std::ftell(file) : -1;
        std::fclose(file);
        if (size <= 0)
            continue;
        own.mod.size = static_cast<uint64_t>(size);
        const bool compared = std::any_of(m_mods.begin(), m_mods.end(),
                                          [&own](const mod_share::S_Mod &mod) { return mod.size == own.mod.size; });
        if (compared)
            mod_share::HashFile(own.path, m_stop, own.mod.size, own.mod.hash);
        if (m_stop)
            return;
    }
    m_state = LISTED;
}

void C_ModClient::RunFetch()
{
    std::string error;
    size_t made = 0;
    for (; made < m_files.size() && error.empty(); ++made) {
        const S_Fetch &file = m_files[made];
        std::FILE *const part = std::fopen(PartOf(file).c_str(), "wb");
        if (!part) {
            error = file.mod.file + ": it cannot be written to the disk";
            break;
        }
        mod_share::C_Sha256 sum;
        const auto take = [&](const char *data, size_t size) {
            sum.Add(data, size);
            {
                std::lock_guard<std::mutex> lock(m_lock);
                m_done += size;
            }
            return std::fwrite(data, 1, size, part) == size;
        };
        std::string why;
        bool whole = Get("/mods/" + Encoded(file.mod.file), file.mod.size, mod_share::MAX_MOD_SIZE, take, why);
        if (std::fclose(part) != 0 && whole) {
            whole = false;
            why = "it cannot be written to the disk";
        }
        if (whole && sum.Finish() != file.mod.hash) {
            whole = false;
            why = "what came is not what the server said";
        }
        if (!whole)
            error = file.mod.file + ": " + why;
    }
    // All of them, or none: under their names once every one is whole.
    size_t named = 0;
    for (; named < m_files.size() && error.empty() && !m_stop; ++named) {
        const S_Fetch &file = m_files[named];
        std::FILE *const there = std::fopen(file.path.c_str(), "rb");
        if (there)
            std::fclose(there);
        if (there || std::rename(PartOf(file).c_str(), file.path.c_str()) != 0) {
            error = file.mod.file + ": it cannot be put into the Mods folder";
            break;
        }
    }
    if (error.empty() && !m_stop) {
        m_state = FETCHED;
        return;
    }
    for (size_t i = 0; i < named; ++i)
        std::remove(m_files[i].path.c_str());
    for (size_t i = named; i < std::min(made + 1, m_files.size()); ++i)
        std::remove(PartOf(m_files[i]).c_str());
    Fail(error);
}
