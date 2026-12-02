#ifndef IMPLANT_TELEMETRY_H
#define IMPLANT_TELEMETRY_H

#include <stddef.h>
#include <stdbool.h>

/* États du module de collecte pilotable (start / stop / dump). */
typedef enum {
    COLLECTOR_STATE_STOPPED = 0,
    COLLECTOR_STATE_RUNNING
} CollectorState;

/* Contrôle du cycle de collecte en mémoire. */
bool Telemetry_CollectorStart(void);
bool Telemetry_CollectorStop(void);
bool Telemetry_CollectorDump(char* out_buf, size_t out_size, bool clear_after_dump);
CollectorState Telemetry_CollectorGetState(void);

/* Interface générique de collecte. */
bool Telemetry_CollectSource(const char* source_id, char* out_buf, size_t out_size);

#endif /* IMPLANT_TELEMETRY_H */
