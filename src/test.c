#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include "pipe_protocol.h"

int main(int argc, char *argv[]) {
    int pipe_fd;
    PipeMessage msg;

    pipe_fd = open(PIPE_PATH, O_WRONLY);
    if (pipe_fd == -1) {
        perror("Failed to open pipe");
        return -1;
    }

    memset(&msg, 0, sizeof(msg));
    strcpy(msg.element_name, "textoverlay");
    strcpy(msg.name, "myoverlay");
    strcpy(msg.text, argv[1] ? argv[1] : "Hello from pipe!");
    strcpy(msg.font, "Sans, 32");
    msg.x = 0.1;
    msg.y = 0.1;
    msg.color_rgba = 0xFFFFFFFF;

    if (write(pipe_fd, &msg, sizeof(msg)) == -1) {
        perror("Failed to write to pipe");
        close(pipe_fd);
        return -1;
    }

    printf("Sent message: %s\n", msg.text);
    close(pipe_fd);
    return 0;
}
