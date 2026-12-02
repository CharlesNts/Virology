#include "../include/telemetry.h"
#include <windows.h>
#include <stdio.h>
#include <string.h>

static CollectorState g_collector_state = COLLECTOR_STATE_STOPPED;
static char g_audit_buffer[512] = {0};

bool Telemetry_CollectorStart(void) {
    g_collector_state = COLLECTOR_STATE_RUNNING;
    snprintf(g_audit_buffer, sizeof(g_audit_buffer), "collector_event=started;");
    return true;
}

bool Telemetry_CollectorStop(void) {
    g_collector_state = COLLECTOR_STATE_STOPPED;
    size_t len = strlen(g_audit_buffer);
    if (len < sizeof(g_audit_buffer) - 1) {
        snprintf(g_audit_buffer + len, sizeof(g_audit_buffer) - len, "collector_event=stopped;");
    }
    return true;
}

bool Telemetry_CollectorDump(char* out_buf, size_t out_size, bool clear_after_dump) {
    if (!out_buf || out_size == 0) return false;

    int written = snprintf(
        out_buf,
        out_size,
        "state=%s;log=%s",
        (g_collector_state == COLLECTOR_STATE_RUNNING) ? "running" : "stopped",
        g_audit_buffer[0] ? g_audit_buffer : "empty"
    );

    if (clear_after_dump) {
        g_audit_buffer[0] = '\0';
    }

    return (written >= 0 && (size_t)written < out_size);
}

CollectorState Telemetry_CollectorGetState(void) {
    return g_collector_state;
}

bool Telemetry_CollectSource(const char* source_id, char* out_buf, size_t out_size) {
    if (!source_id || !out_buf || out_size == 0) return false;

    if (strcmp(source_id, "os_version") == 0) {
        DWORD build = GetCurrentBuildNumber ? 0 : 0;
        (void)build;
        snprintf(out_buf, out_size, "source=os_version;tick_ms=%lu", GetTickCount());
        return true;
    }

    if (strcmp(source_id, "process_id") == 0) {
        snprintf(out_buf, out_size, "source=process_id;pid=%lu", GetCurrentProcessId());
        return true;
    }

    snprintf(out_buf, out_size, "error=unknown_source:%s", source_id);
    return false;
}
