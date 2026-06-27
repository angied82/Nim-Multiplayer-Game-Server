#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stddef.h>  

// NGP Protocol constants
#define NGP_VERSION_CHAR '0'   // protocol version: always '0'
#define NGP_TYPE_LEN     4     // 4-character type code: OPEN, WAIT, NAME, etc.
#define NGP_MAX_BODY     99    // max body length (bytes after version/length)
#define NGP_MAX_MESSAGE  104   // 5 bytes overhead + body (from spec)
#define NGP_MAX_FIELDS   3     // max number of fields after the type (OVER)

typedef struct {
    char type[NGP_TYPE_LEN + 1];     // e.g. "OPEN", "WAIT", "NAME", ...
    int  field_count;                // number of fields actually parsed
    char *fields[NGP_MAX_FIELDS];    // pointers into the buffer used by proto_read
} NPGMessage;


int proto_send(int fd, const char *type, int field_count, const char *fields[]);

int proto_read(int fd, char *buf, size_t bufsize, NPGMessage *msg);

#endif
