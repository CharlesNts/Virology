#ifndef IMPLANT_SERVICE_H
#define IMPLANT_SERVICE_H

#include <windows.h>
#include <stdbool.h>

typedef void (*ServiceWorkerFn)(HANDLE stop_event, void* user_ctx);

/* Démarre le répartiteur SCM et lie le service à sa boucle de travail. */
bool Service_Run(const wchar_t* service_name, ServiceWorkerFn worker_fn, void* user_ctx);

/* Signale un arrêt propre au gestionnaire de service. */
void Service_RequestStop(void);

#endif /* IMPLANT_SERVICE_H */
