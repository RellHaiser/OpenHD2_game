// (Port) One small file over HTTPS, with the system's own client and certificates: WinHTTP on Windows; elsewhere the
// system's libcurl, loaded when it is asked for (without it: an error, as offline). Portable builds only.
#pragma once

#include <atomic>
#include <cstddef>
#include <string>

#include "ls3d/win_types.h"

#if LS3D_PORTABLE && !defined(HD2_DEDICATED)

// https://`host``path` (host and path plain ASCII, the path from its slash) into `body`. False, with `error` for the log: no
// connection, no answer in time, an answer other than 200, or one longer than `maxBytes`. It waits: call it on a thread of
// its own. `cancel` set ends it early (libcurl's; WinHTTP's goes on to its time limit).
bool HttpsGet(const char *host, const char *path, size_t maxBytes, int timeoutMs, const std::atomic<bool> &cancel,
              std::string *body, std::string *error);

#endif
