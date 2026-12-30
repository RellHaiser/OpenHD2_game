// (Port) The server's side of mod_share.h: a thread that tells players which mods the server uses, and gives them out, on a
// TCP port of its own. It works on its own files and sockets only; the game goes on whatever happens here.
#pragma once

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "net/mod_share.h"

class C_ModServer {
public:
    static constexpr size_t MAX_CONNECTIONS = 32, MAX_FROM_ADDRESS = 4;

    struct S_Shared {
        mod_share::S_Mod mod;           // (the size and the checksum are found out here)
        std::string path;               // the archive on the disk; empty: only named
    };

    C_ModServer() = default;
    ~C_ModServer() { Stop(); }
    C_ModServer(const C_ModServer &) = delete;
    C_ModServer &operator=(const C_ModServer &) = delete;

    // Listens on `port` (0: any free one). `speed`: the most KB a second for all players together, 0: no limit. False, and
    // why, when it cannot listen.
    bool Start(int port, std::vector<S_Shared> mods, int speed, std::string *error);
    void Stop();
    // The port listened on, 0: none.
    int Port() const { return m_port; }
    // What was given to whom since the last call, a line each.
    std::vector<std::string> TakeNotes();

private:
    struct S_Connection;

    void Run();
    void Accept(std::vector<S_Connection> &connections);
    void Answer(S_Connection &connection);
    void Note(const std::string &text);

    std::thread m_thread;
    std::atomic<bool> m_stop{false};
    uintptr_t m_listener = 0;
    int m_port = 0;
    int m_speed = 0;
    std::vector<S_Shared> m_mods;       // the thread's, while it runs
    std::string m_list;
    std::mutex m_lock;                  // of the notes
    std::vector<std::string> m_notes;
};
