#ifndef IMPLANT_DISPATCHER_H
#define IMPLANT_DISPATCHER_H

#include <stddef.h>

typedef enum {
    CMD_STATUS_OK = 0,
    CMD_STATUS_INVALID_INPUT,
    CMD_STATUS_UNSUPPORTED,
    CMD_STATUS_EXEC_ERROR
} CommandStatus;

/* Valide, achemine une commande native et écrit la réponse dans out_buf. */
CommandStatus Dispatcher_Execute(const char* raw_cmd, char* out_buf, size_t out_size);

#endif /* IMPLANT_DISPATCHER_H */
