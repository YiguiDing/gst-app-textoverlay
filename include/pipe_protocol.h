#ifndef PIPE_PROTOCOL_H
#define PIPE_PROTOCOL_H

#define PIPE_PATH "/tmp/gst_control_pipe"

typedef struct {
    char element_name[32];
    char name[32];
    char text[256];
    char font[64];
    double x;
    double y;
    unsigned int color_rgba;
} PipeMessage;

#endif
