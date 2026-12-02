#include "../include/service.h"
#include <string.h>

static SERVICE_STATUS g_status = {0};
static SERVICE_STATUS_HANDLE g_status_handle = NULL;
static HANDLE g_stop_event = NULL;
static ServiceWorkerFn g_worker_fn = NULL;
static void* g_worker_ctx = NULL;
static wchar_t g_svc_name[256] = {0};

static bool ReportServiceState(DWORD state, DWORD exit_code, DWORD wait_hint_ms) {
    if (!g_status_handle) return false;

    g_status.dwCurrentState = state;
    g_status.dwWin32ExitCode = exit_code;
    g_status.dwWaitHint = wait_hint_ms;

    if (state == SERVICE_RUNNING) {
        g_status.dwControlsAccepted = SERVICE_ACCEPT_STOP | SERVICE_ACCEPT_SHUTDOWN;
    } else if (state == SERVICE_START_PENDING) {
        g_status.dwControlsAccepted = 0;
    }

    return SetServiceStatus(g_status_handle, &g_status) != FALSE;
}

static VOID WINAPI ServiceCtrlHandler(DWORD ctrl_code) {
    switch (ctrl_code) {
        case SERVICE_CONTROL_STOP:
        case SERVICE_CONTROL_SHUTDOWN:
            ReportServiceState(SERVICE_STOP_PENDING, NO_ERROR, 3000);
            if (g_stop_event) {
                SetEvent(g_stop_event);
            }
            break;
        default:
            break;
    }
}

static VOID WINAPI ServiceMainProc(DWORD argc, LPWSTR* argv) {
    (void)argc;
    (void)argv;

    g_status_handle = RegisterServiceCtrlHandlerW(g_svc_name, ServiceCtrlHandler);
    if (!g_status_handle) return;

    ZeroMemory(&g_status, sizeof(g_status));
    g_status.dwServiceType = SERVICE_WIN32_OWN_PROCESS;

    ReportServiceState(SERVICE_START_PENDING, NO_ERROR, 2000);

    g_stop_event = CreateEventW(NULL, TRUE, FALSE, NULL);
    if (!g_stop_event) {
        ReportServiceState(SERVICE_STOPPED, GetLastError(), 0);
        return;
    }

    ReportServiceState(SERVICE_RUNNING, NO_ERROR, 0);

    if (g_worker_fn) {
        g_worker_fn(g_stop_event, g_worker_ctx);
    }

    CloseHandle(g_stop_event);
    g_stop_event = NULL;

    ReportServiceState(SERVICE_STOPPED, NO_ERROR, 0);
}

bool Service_Run(const wchar_t* service_name, ServiceWorkerFn worker_fn, void* user_ctx) {
    if (!service_name || service_name[0] == L'\0' || !worker_fn) {
        return false;
    }

    wcsncpy_s(g_svc_name, _countof(g_svc_name), service_name, _TRUNCATE);
    g_worker_fn = worker_fn;
    g_worker_ctx = user_ctx;

    SERVICE_TABLE_ENTRYW dispatch_table[] = {
        { g_svc_name, ServiceMainProc },
        { NULL, NULL }
    };

    return StartServiceCtrlDispatcherW(dispatch_table) != FALSE;
}

void Service_RequestStop(void) {
    if (g_stop_event) {
        SetEvent(g_stop_event);
    }
}
