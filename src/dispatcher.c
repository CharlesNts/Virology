#include "../include/dispatcher.h"
#include "../include/telemetry.h"
#include "../include/service.h"
#include <windows.h>
#include <lmcons.h>
#include <stdio.h>
#include <string.h>

CommandStatus Dispatcher_Execute(const char* raw_cmd, char* out_buf, size_t out_size) {
    if (!raw_cmd || raw_cmd[0] == '\0' || !out_buf || out_size == 0) {
        return CMD_STATUS_INVALID_INPUT;
    }

    out_buf[0] = '\0';

    if (strcmp(raw_cmd, "whoami") == 0) {
        wchar_t user[UNLEN + 1];
        DWORD len = UNLEN + 1;
        if (GetUserNameW(user, &len)) {
            snprintf(out_buf, out_size, "user=%ls", user);
            return CMD_STATUS_OK;
        }
        snprintf(out_buf, out_size, "error=GetUserNameW:%lu", GetLastError());
        return CMD_STATUS_EXEC_ERROR;
    }

    if (strcmp(raw_cmd, "status") == 0) {
        snprintf(
            out_buf,
            out_size,
            "service=running;collector=%s",
            (Telemetry_CollectorGetState() == COLLECTOR_STATE_RUNNING) ? "running" : "stopped"
        );
        return CMD_STATUS_OK;
    }

    if (strcmp(raw_cmd, "collector:start") == 0) {
        Telemetry_CollectorStart();
        snprintf(out_buf, out_size, "collector=started");
        return CMD_STATUS_OK;
    }

    if (strcmp(raw_cmd, "collector:stop") == 0) {
        Telemetry_CollectorStop();
        snprintf(out_buf, out_size, "collector=stopped");
        return CMD_STATUS_OK;
    }

    if (strcmp(raw_cmd, "collector:dump") == 0) {
        if (Telemetry_CollectorDump(out_buf, out_size, true)) {
            return CMD_STATUS_OK;
        }
        return CMD_STATUS_EXEC_ERROR;
    }

    if (strncmp(raw_cmd, "diag:", 5) == 0) {
        const char* src = raw_cmd + 5;
        if (Telemetry_CollectSource(src, out_buf, out_size)) {
            return CMD_STATUS_OK;
        }
        return CMD_STATUS_EXEC_ERROR;
    }

    if (strcmp(raw_cmd, "stop") == 0) {
        Service_RequestStop();
        snprintf(out_buf, out_size, "service=stopping");
        return CMD_STATUS_OK;
    }

    snprintf(out_buf, out_size, "error=unsupported_command:%s", raw_cmd);
    return CMD_STATUS_UNSUPPORTED;
}
