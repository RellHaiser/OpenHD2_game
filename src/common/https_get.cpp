#include "common/https_get.h"

#if LS3D_PORTABLE && !defined(HD2_DEDICATED)

#include <chrono>
#include <cstdio>
#include <cstring>

// (What the server is told of the program: its name, no version and nothing of the player.)
#define USER_AGENT "OpenHD2"

#if !LS3D_POSIX

#include <winhttp.h>

namespace {

// A WinHTTP handle, closed at the end.
struct S_Handle {
    HINTERNET handle = nullptr;
    explicit S_Handle(HINTERNET h) : handle(h) {}
    ~S_Handle()
    {
        if (handle)
            WinHttpCloseHandle(handle);
    }
    S_Handle(const S_Handle &) = delete;
    S_Handle &operator=(const S_Handle &) = delete;
};

bool Fail(const char *what, std::string *error)
{
    char text[64];
    std::snprintf(text, sizeof text, "%s: WinHTTP error %lu", what, GetLastError());
    *error = text;
    return false;
}

std::wstring Wide(const char *ascii) { return std::wstring(ascii, ascii + std::strlen(ascii)); }

} // namespace

bool HttpsGet(const char *host, const char *path, size_t maxBytes, int timeoutMs, const std::atomic<bool> &cancel,
              std::string *body, std::string *error)
{
    const auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeoutMs);
    body->clear();
    // (The player's proxy settings; before Windows 8.1 the system's.)
    HINTERNET open = WinHttpOpen(L"" USER_AGENT, WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME,
                                 WINHTTP_NO_PROXY_BYPASS, 0);
    if (!open)
        open = WinHttpOpen(L"" USER_AGENT, WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    S_Handle session(open);
    if (!session.handle)
        return Fail("start", error);
    WinHttpSetTimeouts(session.handle, timeoutMs, timeoutMs, timeoutMs, timeoutMs);
    S_Handle connection(WinHttpConnect(session.handle, Wide(host).c_str(), INTERNET_DEFAULT_HTTPS_PORT, 0));
    if (!connection.handle)
        return Fail("connect", error);
    // (WINHTTP_FLAG_SECURE: HTTPS with the certificate checked. A redirect to plain HTTP is not followed: the default.)
    S_Handle request(WinHttpOpenRequest(connection.handle, L"GET", Wide(path).c_str(), nullptr, WINHTTP_NO_REFERER,
                                        WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE));
    if (!request.handle)
        return Fail("request", error);
    if (!WinHttpSendRequest(request.handle, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) ||
        !WinHttpReceiveResponse(request.handle, nullptr))
        return Fail("send", error);
    DWORD status = 0, size = sizeof status;
    if (!WinHttpQueryHeaders(request.handle, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX,
                             &status, &size, WINHTTP_NO_HEADER_INDEX))
        return Fail("answer", error);
    if (status != 200) {
        *error = "HTTP status " + std::to_string(status);
        return false;
    }
    for (;;) {
        char buffer[4096];
        DWORD read = 0;
        if (!WinHttpReadData(request.handle, buffer, sizeof buffer, &read))
            return Fail("read", error);
        if (!read)
            return true;
        if (body->size() + read > maxBytes) {
            *error = "the answer is too long";
            return false;
        }
        body->append(buffer, read);
        if (cancel || std::chrono::steady_clock::now() > end) {
            *error = "no whole answer in time";
            return false;
        }
    }
}

#elif defined(_WIN32)   // (a LS3D_FORCE_POSIX check build on Windows)

bool HttpsGet(const char *, const char *, size_t, int, const std::atomic<bool> &, std::string *, std::string *error)
{
    *error = "not in this build";
    return false;
}

#else

#include <dlfcn.h>

namespace {

// What is used of libcurl's interface (curl/curl.h), whose numbers and meanings never change.
constexpr int CURL_GLOBAL_DEFAULT_ = 3, CURLINFO_RESPONSE_CODE_ = 0x200002, CURLPROTO_HTTPS_ = 2;
enum {
    OPT_NOPROGRESS = 43,
    OPT_FOLLOWLOCATION = 52,
    OPT_MAXREDIRS = 68,
    OPT_NOSIGNAL = 99,
    OPT_TIMEOUT_MS = 155,
    OPT_CONNECTTIMEOUT_MS = 156,
    OPT_PROTOCOLS = 181,
    OPT_REDIR_PROTOCOLS = 182,
    OPT_WRITEDATA = 10001,
    OPT_URL = 10002,
    OPT_USERAGENT = 10018,
    OPT_XFERINFODATA = 10057,
    OPT_WRITEFUNCTION = 20011,
    OPT_XFERINFOFUNCTION = 20219,
};

struct S_Curl {
    // (Declared as they are, with "...": on Apple silicon such arguments are passed in another way.)
    int (*globalInit)(long) = nullptr;
    void *(*easyInit)() = nullptr;
    int (*setOption)(void *, int, ...) = nullptr;
    int (*perform)(void *) = nullptr;
    int (*getInfo)(void *, int, ...) = nullptr;
    void (*cleanup)(void *) = nullptr;
    const char *(*errorText)(int) = nullptr;

    bool Load()
    {
        void *library = nullptr;
        for (const char *name : {
#if defined(__APPLE__)
                 "/usr/lib/libcurl.4.dylib"
#else
                 "libcurl.so.4", "libcurl-gnutls.so.4", "libcurl.so"
#endif
             })
            if ((library = dlopen(name, RTLD_NOW | RTLD_LOCAL)) != nullptr)
                break;
        // (Never closed: what it started stays with it.)
        return library && Find(library, "curl_global_init", globalInit) && Find(library, "curl_easy_init", easyInit) &&
               Find(library, "curl_easy_setopt", setOption) && Find(library, "curl_easy_perform", perform) &&
               Find(library, "curl_easy_getinfo", getInfo) && Find(library, "curl_easy_cleanup", cleanup) &&
               Find(library, "curl_easy_strerror", errorText);
    }

private:
    template <typename T>
    static bool Find(void *library, const char *name, T &function)
    {
        function = reinterpret_cast<T>(dlsym(library, name));
        return function != nullptr;
    }
};

struct S_Answer {
    std::string *body;
    size_t maxBytes;
};

// The answer's next bytes; another count than theirs ends the transfer.
size_t OnData(char *data, size_t size, size_t count, void *user)
{
    auto *answer = static_cast<S_Answer *>(user);
    const size_t bytes = size * count;
    if (answer->body->size() + bytes > answer->maxBytes)
        return bytes + 1;
    answer->body->append(data, bytes);
    return bytes;
}

// Called about once a second and more; not 0 ends the transfer.
int OnProgress(void *user, int64_t, int64_t, int64_t, int64_t)
{
    return *static_cast<const std::atomic<bool> *>(user) ? 1 : 0;
}

} // namespace

bool HttpsGet(const char *host, const char *path, size_t maxBytes, int timeoutMs, const std::atomic<bool> &cancel,
              std::string *body, std::string *error)
{
    body->clear();
    S_Curl curl;
    if (!curl.Load()) {
        *error = "no libcurl on this system";
        return false;
    }
    void *easy = curl.globalInit(CURL_GLOBAL_DEFAULT_) == 0 ? curl.easyInit() : nullptr;
    if (!easy) {
        *error = "libcurl does not start";
        return false;
    }
    const std::string url = std::string("https://") + host + path;
    S_Answer answer = {body, maxBytes};
    curl.setOption(easy, OPT_URL, url.c_str());
    curl.setOption(easy, OPT_USERAGENT, USER_AGENT);
    curl.setOption(easy, OPT_PROTOCOLS, static_cast<long>(CURLPROTO_HTTPS_));
    curl.setOption(easy, OPT_REDIR_PROTOCOLS, static_cast<long>(CURLPROTO_HTTPS_));
    curl.setOption(easy, OPT_FOLLOWLOCATION, 1L);
    curl.setOption(easy, OPT_MAXREDIRS, 5L);
    curl.setOption(easy, OPT_NOSIGNAL, 1L);
    curl.setOption(easy, OPT_CONNECTTIMEOUT_MS, static_cast<long>(timeoutMs));
    curl.setOption(easy, OPT_TIMEOUT_MS, static_cast<long>(timeoutMs));
    curl.setOption(easy, OPT_WRITEFUNCTION, &OnData);
    curl.setOption(easy, OPT_WRITEDATA, static_cast<void *>(&answer));
    curl.setOption(easy, OPT_NOPROGRESS, 0L);
    curl.setOption(easy, OPT_XFERINFOFUNCTION, &OnProgress);
    curl.setOption(easy, OPT_XFERINFODATA, static_cast<const void *>(&cancel));
    const int result = curl.perform(easy);
    long status = 0;
    if (result == 0)
        curl.getInfo(easy, CURLINFO_RESPONSE_CODE_, &status);
    curl.cleanup(easy);
    if (result != 0)
        *error = std::string("libcurl: ") + curl.errorText(result);
    else if (status != 200)
        *error = "HTTP status " + std::to_string(status);
    return result == 0 && status == 200;
}

#endif

#endif
