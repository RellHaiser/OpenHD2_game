// (Port) TCP sockets that do not wait, for the threads that give and fetch mods (mod_server.cpp, mod_client.cpp): what differs
// between Winsock and the others. Include it in a .cpp only, first, after _WINSOCK_DEPRECATED_NO_WARNINGS.
#pragma once

#include "common/win_shim.h"
#include "net/sockets.h"

#if !defined(_WIN32)
#include <cerrno>
#include <fcntl.h>
#endif

namespace tcp {

constexpr int SHUTDOWN_SEND = 1;        // (SD_SEND, SHUT_WR)

#if defined(_WIN32)
inline void SetNonBlocking(SOCKET s)
{
    u_long on = 1;
    ioctlsocket(s, FIONBIO, &on);
}
inline bool WouldBlock() { return WSAGetLastError() == WSAEWOULDBLOCK; }
inline bool IsConnecting() { return WouldBlock(); }
constexpr int SEND_FLAGS = 0;
constexpr int SOCKET_ERROR_OPTION = 0x1007;             // (SO_ERROR: not among what net/sockets.h declares by hand)
inline bool FitsSelect(SOCKET) { return true; }         // (its set is a list)
#else
inline void SetNonBlocking(SOCKET s)
{
    fcntl(s, F_SETFL, fcntl(s, F_GETFL, 0) | O_NONBLOCK);
#ifdef SO_NOSIGPIPE   // (where send has no MSG_NOSIGNAL: a connection gone is an error, not a signal)
    int on = 1;
    setsockopt(s, SOL_SOCKET, SO_NOSIGPIPE, reinterpret_cast<const char *>(&on), sizeof on);
#endif
}
inline bool WouldBlock() { return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR; }
inline bool IsConnecting() { return errno == EINPROGRESS || errno == EINTR; }
#ifdef MSG_NOSIGNAL
constexpr int SEND_FLAGS = MSG_NOSIGNAL;
#else
constexpr int SEND_FLAGS = 0;
#endif
constexpr int SOCKET_ERROR_OPTION = SO_ERROR;
inline bool FitsSelect(SOCKET s) { return s < FD_SETSIZE; }
#endif

}  // namespace tcp
