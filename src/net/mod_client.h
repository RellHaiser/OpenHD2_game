// (Port) The player's side of mod_share.h: asks a server for the list of its mods, and fetches those that the player agreed
// to, on a thread, one thing at a time. The game asks how far it is.
#pragma once

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "net/mod_share.h"

class C_ModClient {
public:
    enum E_State {
        IDLE,
        ASKING,             // the list is on its way
        LISTED,             // it is there: Mods, Own
        FETCHING,           // Done of Total bytes are there
        FETCHED,            // all files are, under their names
        FAILED,             // Error says why; no file is left behind
    };

    // One of the player's own mods. (The size and the checksum are found out here, when they are needed to compare it.)
    struct S_Own {
        mod_share::S_Mod mod;
        std::string path;               // the archive on the disk; empty: a folder
    };
    struct S_Fetch {
        mod_share::S_Mod mod;
        std::string path;               // where it goes; nothing may be there yet
    };

    C_ModClient() = default;
    ~C_ModClient() { Cancel(); }
    C_ModClient(const C_ModClient &) = delete;
    C_ModClient &operator=(const C_ModClient &) = delete;

    // The list of the server at `address` (an IPv4 address in the network's order).
    void Ask(uint32_t address, int port, std::vector<S_Own> own);
    // Mods of that server.
    void Fetch(std::vector<S_Fetch> files);
    // Ends what it does; what is not finished is taken away.
    void Cancel();

    E_State State() const { return m_state; }
    uint64_t Done() const { std::lock_guard<std::mutex> lock(m_lock); return m_done; }
    uint64_t Total() const { std::lock_guard<std::mutex> lock(m_lock); return m_total; }
    // Once it is LISTED, until it is asked again: the server's mods and the player's.
    const std::vector<mod_share::S_Mod> &Mods() const { return m_mods; }
    const std::vector<S_Own> &Own() const { return m_own; }
    std::string Error();

private:
    void RunAsk();
    void RunFetch();
    void Fail(const std::string &why);
    // Sends the request for `path` and hands what comes to `take` (false: no more of it). At least `size` bytes have to come
    // when it is not 0, and never more than `most`.
    template <class Take> bool Get(const std::string &path, uint64_t size, uint64_t most, Take take, std::string &error);

    std::thread m_thread;
    std::atomic<bool> m_stop{false};
    std::atomic<E_State> m_state{IDLE};
    uint32_t m_address = 0;
    int m_port = 0;
    std::vector<mod_share::S_Mod> m_mods;
    std::vector<S_Own> m_own;
    std::vector<S_Fetch> m_files;
    // Of what follows. (The counters are not atomic: Clang's 32-bit build has no atomics of 8 bytes, with /arch:IA32.)
    mutable std::mutex m_lock;
    uint64_t m_done = 0, m_total = 0;
    std::string m_error;
};
