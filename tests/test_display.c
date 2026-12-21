/* SPDX-License-Identifier: MIT */
#include "guest_machine.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    BUTTON_Y = 411,
    YES_X = 264,
    NO_X = 376,
    RESOURCE_EDIT_X = 128,
    RESOURCE_EDIT_Y = 125,
    RESOURCE_CONTINUE_X = 248,
    RESOURCE_CONTINUE_Y = 163,
    INDIRECT_OK_X = 176,
    INDIRECT_OK_Y = 125,
    KEY_ENTER = 0x28,
    KEY_TAB = 0x2b
};

static void expect(int condition, const char *description)
{
    if (!condition) {
        fprintf(stderr, "%s\n", description);
        exit(1);
    }
}

static void run_until(guest_machine *guest, guest_result expected)
{
    guest_result status = guest_run(guest, 10000, NULL);
    if (status != expected) {
        fprintf(stderr, "Expected guest status %d, received %d. %s\n", (int)expected, (int)status,
                guest_error(guest));
        exit(1);
    }
}

static guest_machine *open_fixture(const char *path)
{
    guest_options options = {.path = path, .format = "ne", .enable_display = 1};
    char error[512];
    guest_machine *guest = guest_open(&options, NULL, NULL, error, sizeof(error));
    if (!guest) {
        fprintf(stderr, "Cannot open the Win16 fixture. %s\n", error);
        exit(1);
    }
    const uint32_t needed = XXEMUL_DEVICE_VIDEO | XXEMUL_DEVICE_KEYBOARD | XXEMUL_DEVICE_MOUSE_ABSOLUTE;
    expect((guest_device_caps(guest) & needed) == needed, "Win16 input or video capability missing");
    run_until(guest, GUEST_WAITING);
    return guest;
}

static int row_contains(const xxemul_video_frame *frame, unsigned row, const char *text)
{
    const uint8_t *cells = (const uint8_t *)frame->pixels + row * frame->stride;
    size_t length = strlen(text);
    for (size_t column = 0; column + length <= frame->width; ++column) {
        size_t i = 0;
        while (i < length && cells[(column + i) * 2] == (uint8_t)text[i]) ++i;
        if (i == length) return 1;
    }
    return 0;
}

static void check_frame(guest_machine *guest, xxemul_devices *devices, int yes_focused, int cursor_visible)
{
    xxemul_video_frame frame;
    unsigned width, height;
    expect(guest_publish_video(guest, devices) == XXEMUL_STATUS_OK, "Cannot publish Win16 video");
    expect(xxemul_devices_get_frame(devices, &frame), "Missing Win16 video");
    expect(frame.format == XXEMUL_VIDEO_TEXT_VGA && frame.width == 80 && frame.height == 25 &&
               frame.stride >= frame.width * 2u && frame.pixels,
           "Invalid Win16 VGA text frame");
    expect(xxemul_video_frame_output_size(&frame, &width, &height) == XXEMUL_STATUS_OK &&
               width == 640 && height == 480,
           "Win16 VGA raster is not 640x480");
    expect(row_contains(&frame, 2, "CXWindows16Emulator choice"), "Guest dialog title is missing");
    expect(row_contains(&frame, 5, "Choose Yes to continue or No to exit."), "Guest dialog text is missing");
    expect(row_contains(&frame, 21, "Yes") && row_contains(&frame, 21, "No"), "Guest choice buttons are missing");
    const uint8_t *buttons = (const uint8_t *)frame.pixels + 21u * frame.stride;
    expect(buttons[(YES_X / 8) * 2 + 1] == (yes_focused ? 0x1f : 0x70) &&
               buttons[(NO_X / 8) * 2 + 1] == (yes_focused ? 0x70 : 0x1f),
           "Wrong Win16 choice focus");
    expect(!!frame.cursor.visible == cursor_visible, "Wrong Win16 cursor visibility");
    if (cursor_visible)
        expect(frame.cursor.x == YES_X && frame.cursor.y == BUTTON_Y, "Wrong Win16 cursor position");
}

static void send(guest_machine *guest, xxemul_input_event event)
{
    expect(guest_device_input(guest, &event) == XXEMUL_STATUS_OK, "Cannot send input to the Win16 guest");
}

static void close_choice(guest_machine *guest, int exit_code)
{
    run_until(guest, GUEST_EXITED);
    expect(guest_exit_code(guest) == exit_code, "Win16 guest received the wrong dialog response");
    guest_close(guest);
}

static void check_resource_fixture(const char *path, xxemul_devices *devices)
{
    guest_machine *guest = open_fixture(path);
    xxemul_video_frame frame;
    expect(guest_publish_video(guest, devices) == XXEMUL_STATUS_OK && xxemul_devices_get_frame(devices, &frame),
           "Cannot display the Win16 resource dialog");
    expect(row_contains(&frame, 2, "Win16 destination fixture") && row_contains(&frame, 4, "Select the guest destination.") &&
               row_contains(&frame, 8, "Continue"), "The resource dialog did not render its visible controls");

    send(guest, (xxemul_input_event){.type = XXEMUL_INPUT_POINTER_ABSOLUTE, .x = RESOURCE_EDIT_X, .y = RESOURCE_EDIT_Y});
    send(guest, (xxemul_input_event){.type = XXEMUL_INPUT_POINTER_BUTTON, .button = 1, .pressed = 1});
    send(guest, (xxemul_input_event){.type = XXEMUL_INPUT_POINTER_BUTTON, .button = 1});
    send(guest, (xxemul_input_event){.type = XXEMUL_INPUT_TEXT, .codepoint = 'X'});
    send(guest, (xxemul_input_event){.type = XXEMUL_INPUT_KEY, .key = 0x04, .modifiers = XXEMUL_MOD_CTRL, .pressed = 1});
    const char *destination = "C:\\GUEST";
    for (const char *p = destination; *p; ++p)
        send(guest, (xxemul_input_event){.type = XXEMUL_INPUT_TEXT, .codepoint = (uint8_t)*p});
    send(guest, (xxemul_input_event){.type = XXEMUL_INPUT_TEXT, .codepoint = 'X'});
    send(guest, (xxemul_input_event){.type = XXEMUL_INPUT_KEY, .key = 0x2a, .pressed = 1});
    run_until(guest, GUEST_WAITING);
    expect(guest_publish_video(guest, devices) == XXEMUL_STATUS_OK && xxemul_devices_get_frame(devices, &frame) &&
               row_contains(&frame, 6, destination), "The guest edit did not render the typed destination");

    send(guest, (xxemul_input_event){.type = XXEMUL_INPUT_POINTER_ABSOLUTE, .x = RESOURCE_CONTINUE_X, .y = RESOURCE_CONTINUE_Y});
    send(guest, (xxemul_input_event){.type = XXEMUL_INPUT_POINTER_BUTTON, .button = 1, .pressed = 1});
    send(guest, (xxemul_input_event){.type = XXEMUL_INPUT_POINTER_ABSOLUTE, .x = RESOURCE_EDIT_X, .y = RESOURCE_EDIT_Y});
    send(guest, (xxemul_input_event){.type = XXEMUL_INPUT_POINTER_BUTTON, .button = 1});
    run_until(guest, GUEST_WAITING);
    send(guest, (xxemul_input_event){.type = XXEMUL_INPUT_POINTER_ABSOLUTE, .x = RESOURCE_CONTINUE_X, .y = RESOURCE_CONTINUE_Y});
    send(guest, (xxemul_input_event){.type = XXEMUL_INPUT_POINTER_BUTTON, .button = 1, .pressed = 1});
    send(guest, (xxemul_input_event){.type = XXEMUL_INPUT_POINTER_BUTTON, .button = 1});
    run_until(guest, GUEST_WAITING);
    expect(guest_publish_video(guest, devices) == XXEMUL_STATUS_OK && xxemul_devices_get_frame(devices, &frame) &&
               frame.format == XXEMUL_VIDEO_ARGB32 && frame.width == 640 && frame.height == 480,
           "The indirect dialog did not publish its guest GDI raster");
    const uint32_t *painted_row = (const uint32_t *)((const uint8_t *)frame.pixels + 84u * frame.stride);
    expect(painted_row[96] == UINT32_C(0xffd21451) && painted_row[100] == UINT32_C(0xff2450e0),
           "The Win16 rectangle pen and brush colors are missing from the display");
    send(guest, (xxemul_input_event){.type = XXEMUL_INPUT_POINTER_ABSOLUTE, .x = INDIRECT_OK_X, .y = INDIRECT_OK_Y});
    send(guest, (xxemul_input_event){.type = XXEMUL_INPUT_POINTER_BUTTON, .button = 1, .pressed = 1});
    send(guest, (xxemul_input_event){.type = XXEMUL_INPUT_POINTER_BUTTON, .button = 1});
    close_choice(guest, 0);
}

int main(int argc, char **argv)
{
    if (argc != 2 && argc != 3) {
        fprintf(stderr, "Usage: %s <messagebox_choice.exe> [resource_fixture.exe]\n", argv[0]);
        return 2;
    }
    xxemul_devices *devices = xxemul_devices_create();
    expect(devices != NULL, "Cannot allocate the Win16 device session");

    guest_machine *guest = open_fixture(argv[1]);
    check_frame(guest, devices, 0, 0);
    send(guest, (xxemul_input_event){.type = XXEMUL_INPUT_POINTER_ABSOLUTE, .x = YES_X, .y = BUTTON_Y});
    send(guest, (xxemul_input_event){.type = XXEMUL_INPUT_POINTER_BUTTON, .button = 1, .pressed = 1});
    run_until(guest, GUEST_WAITING);
    check_frame(guest, devices, 1, 1);
    send(guest, (xxemul_input_event){.type = XXEMUL_INPUT_POINTER_ABSOLUTE, .x = NO_X, .y = BUTTON_Y});
    send(guest, (xxemul_input_event){.type = XXEMUL_INPUT_POINTER_BUTTON, .button = 1});
    run_until(guest, GUEST_WAITING);
    send(guest, (xxemul_input_event){.type = XXEMUL_INPUT_POINTER_ABSOLUTE, .x = YES_X, .y = BUTTON_Y});
    send(guest, (xxemul_input_event){.type = XXEMUL_INPUT_POINTER_BUTTON, .button = 1, .pressed = 1});
    send(guest, (xxemul_input_event){.type = XXEMUL_INPUT_POINTER_BUTTON, .button = 1});
    close_choice(guest, 0);

    guest = open_fixture(argv[1]);
    send(guest, (xxemul_input_event){.type = XXEMUL_INPUT_POINTER_ABSOLUTE, .x = NO_X, .y = BUTTON_Y});
    send(guest, (xxemul_input_event){.type = XXEMUL_INPUT_POINTER_BUTTON, .button = 1, .pressed = 1});
    send(guest, (xxemul_input_event){.type = XXEMUL_INPUT_POINTER_BUTTON, .button = 1});
    close_choice(guest, 7);

    guest = open_fixture(argv[1]);
    send(guest, (xxemul_input_event){.type = XXEMUL_INPUT_KEY, .key = KEY_ENTER, .pressed = 1});
    close_choice(guest, 7);

    guest = open_fixture(argv[1]);
    send(guest, (xxemul_input_event){.type = XXEMUL_INPUT_KEY, .key = KEY_TAB, .pressed = 1});
    run_until(guest, GUEST_WAITING);
    check_frame(guest, devices, 1, 0);
    send(guest, (xxemul_input_event){.type = XXEMUL_INPUT_KEY, .key = KEY_ENTER, .pressed = 1});
    close_choice(guest, 0);

    if (argc == 3) check_resource_fixture(argv[2], devices);
    xxemul_devices_destroy(devices);
    return 0;
}
