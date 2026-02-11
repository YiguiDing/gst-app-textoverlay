#include <gst/gst.h>
#include <gio/gio.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <string.h>
#include <stdio.h>
#include "pipe_protocol.h"

typedef struct {
    GstElement *pipeline;
    GMainLoop *loop;
} AppData;

static gboolean handle_pipe_message(GIOChannel *channel, GIOCondition condition, gpointer user_data) {
    AppData *data = (AppData *)user_data;
    PipeMessage msg;
    GError *error = NULL;
    gsize bytes_read;

    if (condition & G_IO_IN) {
        GIOStatus status = g_io_channel_read_chars(channel, (gchar *)&msg, sizeof(msg), &bytes_read, &error);

        g_print("DEBUG: status=%d, bytes_read=%zu, expected=%zu\n", status, bytes_read, sizeof(msg));

        if (status == G_IO_STATUS_ERROR) {
            g_warning("Failed to read from pipe: %s", error->message);
            g_error_free(error);
            return TRUE;
        }

        if (status == G_IO_STATUS_AGAIN || bytes_read == 0) {
            g_print("DEBUG: AGAIN or zero bytes\n");
            return TRUE;
        }

        if (bytes_read == sizeof(msg)) {
            g_print("Received message:\n");
            g_print("  element_name: %s\n", msg.element_name);
            g_print("  name: %s\n", msg.name);
            g_print("  text: %s\n", msg.text);
            g_print("  font: %s\n", msg.font);
            g_print("  x: %f\n", msg.x);
            g_print("  y: %f\n", msg.y);
            g_print("  color_rgba: 0x%08X\n", msg.color_rgba);

            GstElement *element = gst_bin_get_by_name(GST_BIN(data->pipeline), msg.name);
            if (element) {
                if (strcmp(msg.element_name, "textoverlay") == 0) {
                    if (msg.text[0]) {
                        g_object_set(element, "text", msg.text, NULL);
                    }
                    if (msg.font[0]) {
                        g_object_set(element, "font-desc", msg.font, NULL);
                    }
                    g_object_set(element, "xpos", msg.x, NULL);
                    g_object_set(element, "ypos", msg.y, NULL);
                    g_object_set(element, "color", (guint)msg.color_rgba, NULL);
                    g_print("Updated textoverlay properties\n");
                }
                gst_object_unref(element);
            } else {
                g_warning("Element '%s' not found\n", msg.name);
            }
        }
    }

    return TRUE;
}

static gboolean bus_call(GstBus *bus, GstMessage *msg, gpointer data) {
    GMainLoop *loop = (GMainLoop *)data;

    switch (GST_MESSAGE_TYPE(msg)) {
        case GST_MESSAGE_EOS:
            g_print("End of stream\n");
            g_main_loop_quit(loop);
            break;
        case GST_MESSAGE_ERROR: {
            gchar *debug;
            GError *error;
            gst_message_parse_error(msg, &error, &debug);
            g_printerr("Error: %s\n", error->message);
            g_printerr("Debug info: %s\n", debug ? debug : "none");
            g_free(debug);
            g_error_free(error);
            g_main_loop_quit(loop);
            break;
        }
        default:
            break;
    }
    return TRUE;
}

int main(int argc, char *argv[]) {
    GstElement *pipeline;
    GstBus *bus;
    GIOChannel *channel;
    int pipe_fd;
    AppData data;

    gst_init(&argc, &argv);

    pipeline = gst_parse_launch("videotestsrc ! videoconvert ! textoverlay name=myoverlay text=\"Hello\" font-desc=\"Sans,24\" ! autovideosink", NULL);
    if (!pipeline) {
        g_printerr("Failed to create pipeline\n");
        return -1;
    }

    bus = gst_element_get_bus(pipeline);
    GMainLoop *loop = g_main_loop_new(NULL, FALSE);
    data.pipeline = pipeline;
    data.loop = loop;
    gst_bus_add_watch(bus, (GstBusFunc)bus_call, loop);
    gst_object_unref(bus);

    unlink(PIPE_PATH);
    if (mkfifo(PIPE_PATH, 0666) == -1) {
        g_printerr("Failed to create fifo: %s\n", strerror(errno));
        return -1;
    }

    pipe_fd = open(PIPE_PATH, O_RDWR | O_NONBLOCK);
    if (pipe_fd == -1) {
        g_printerr("Failed to open fifo: %s\n", strerror(errno));
        return -1;
    }

    channel = g_io_channel_unix_new(pipe_fd);
    g_io_channel_set_encoding(channel, NULL, NULL);
    g_io_add_watch(channel, G_IO_IN, (GIOFunc)handle_pipe_message, &data);

    gst_element_set_state(pipeline, GST_STATE_PLAYING);
    g_print("Pipeline running...\n");

    g_main_loop_run(loop);

    gst_element_set_state(pipeline, GST_STATE_NULL);
    gst_object_unref(pipeline);
    g_main_loop_unref(loop);
    g_io_channel_unref(channel);
    close(pipe_fd);
    unlink(PIPE_PATH);

    return 0;
}
