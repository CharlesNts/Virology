#include "../include/transport.h"
#include <windows.h>
#include <winhttp.h>
#include <stdio.h>
#include <string.h>

#pragma comment(lib, "winhttp.lib")

typedef struct {
    wchar_t* host;
    INTERNET_PORT port;
    wchar_t* user_agent;
    DWORD timeout_ms;
    bool verify_tls;
    HINTERNET h_session;
    HINTERNET h_connect;
    bool initialized;
} TransportState;

static TransportState g_net = {0};

static wchar_t* DupWide(const wchar_t* src) {
    if (!src) return NULL;
    size_t len = wcslen(src) + 1;
    wchar_t* dst = (wchar_t*)LocalAlloc(LPTR, len * sizeof(wchar_t));
    if (dst) {
        memcpy(dst, src, len * sizeof(wchar_t));
    }
    return dst;
}

bool Transport_Init(const TransportConfig* config) {
    if (!config || !config->host || config->host[0] == L'\0') {
        return false;
    }

    Transport_Cleanup();

    g_net.host = DupWide(config->host);
    g_net.user_agent = DupWide(config->user_agent ? config->user_agent : L"Mozilla/5.0");
    g_net.port = (config->port > 0) ? (INTERNET_PORT)config->port : INTERNET_DEFAULT_HTTPS_PORT;
    g_net.timeout_ms = (config->timeout_ms > 0) ? config->timeout_ms : 10000;
    g_net.verify_tls = config->verify_tls;

    if (!g_net.host || !g_net.user_agent) {
        Transport_Cleanup();
        return false;
    }

    g_net.h_session = WinHttpOpen(
        g_net.user_agent,
        WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
        WINHTTP_NO_PROXY_NAME,
        WINHTTP_NO_PROXY_BYPASS,
        0
    );
    if (!g_net.h_session) {
        Transport_Cleanup();
        return false;
    }

    WinHttpSetTimeouts(
        g_net.h_session,
        (int)g_net.timeout_ms,
        (int)g_net.timeout_ms,
        (int)g_net.timeout_ms,
        (int)g_net.timeout_ms
    );

    g_net.h_connect = WinHttpConnect(g_net.h_session, g_net.host, g_net.port, 0);
    if (!g_net.h_connect) {
        Transport_Cleanup();
        return false;
    }

    g_net.initialized = true;
    return true;
}

static bool SendHttpRequest(const wchar_t* method, const wchar_t* path, const char* body, char* out_buf, size_t out_size) {
    if (!g_net.initialized || !g_net.h_connect || !method || !path) {
        return false;
    }

    HINTERNET h_req = WinHttpOpenRequest(
        g_net.h_connect,
        method,
        path,
        NULL,
        WINHTTP_NO_REFERER,
        WINHTTP_DEFAULT_ACCEPT_TYPES,
        WINHTTP_FLAG_SECURE
    );
    if (!h_req) {
        return false;
    }

    if (!g_net.verify_tls) {
        DWORD sec_flags = SECURITY_FLAG_IGNORE_UNKNOWN_CA |
                          SECURITY_FLAG_IGNORE_CERT_DATE_INVALID |
                          SECURITY_FLAG_IGNORE_CERT_CN_INVALID;
        WinHttpSetOption(h_req, WINHTTP_OPTION_SECURITY_FLAGS, &sec_flags, sizeof(sec_flags));
    }

    DWORD body_len = body ? (DWORD)strlen(body) : 0;
    BOOL sent = WinHttpSendRequest(
        h_req,
        body_len > 0 ? L"Content-Type: text/plain; charset=utf-8\r\n" : WINHTTP_NO_ADDITIONAL_HEADERS,
        body_len > 0 ? (DWORD)-1L : 0,
        (LPVOID)body,
        body_len,
        body_len,
        0
    );

    bool ok = false;
    if (sent && WinHttpReceiveResponse(h_req, NULL)) {
        DWORD status_code = 0;
        DWORD status_size = sizeof(status_code);
        if (WinHttpQueryHeaders(
                h_req,
                WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                WINHTTP_HEADER_NAME_BY_INDEX,
                &status_code,
                &status_size,
                WINHTTP_NO_HEADER_INDEX
            ) && status_code == 200) {
            if (out_buf && out_size > 0) {
                DWORD avail = 0;
                DWORD read_bytes = 0;
                out_buf[0] = '\0';
                if (WinHttpQueryDataAvailable(h_req, &avail) && avail > 0) {
                    DWORD to_read = (avail < (DWORD)(out_size - 1)) ? avail : (DWORD)(out_size - 1);
                    if (WinHttpReadData(h_req, out_buf, to_read, &read_bytes)) {
                        out_buf[read_bytes] = '\0';
                    }
                }
            }
            ok = true;
        }
    }

    WinHttpCloseHandle(h_req);
    return ok;
}

bool Transport_PollCommand(const wchar_t* path, char* out_cmd, size_t out_cmd_size) {
    if (!path || !out_cmd || out_cmd_size == 0) return false;
    return SendHttpRequest(L"GET", path, NULL, out_cmd, out_cmd_size);
}

bool Transport_SendResult(const wchar_t* path, const char* task_id, const char* payload) {
    if (!path || !payload) return false;

    char formatted[2048];
    int written = snprintf(
        formatted,
        sizeof(formatted),
        "task=%s|data=%s",
        task_id ? task_id : "default",
        payload
    );
    if (written < 0 || (size_t)written >= sizeof(formatted)) {
        return false;
    }

    return SendHttpRequest(L"POST", path, formatted, NULL, 0);
}

void Transport_Cleanup(void) {
    if (g_net.h_connect) {
        WinHttpCloseHandle(g_net.h_connect);
        g_net.h_connect = NULL;
    }
    if (g_net.h_session) {
        WinHttpCloseHandle(g_net.h_session);
        g_net.h_session = NULL;
    }
    if (g_net.host) {
        LocalFree(g_net.host);
        g_net.host = NULL;
    }
    if (g_net.user_agent) {
        LocalFree(g_net.user_agent);
        g_net.user_agent = NULL;
    }
    g_net.initialized = false;
}
