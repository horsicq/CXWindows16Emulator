/* SPDX-License-Identifier: MIT */
#include "guest_machine.h"

#include <stdio.h>
#include <stdlib.h>

enum { ENTER = 0x28, ESCAPE = 0x29, RIGHT = 0x4f, DOWN = 0x51, UP = 0x52 };

static void expect(int condition, const char *description)
{
    if (!condition) {
        fprintf(stderr, "%s\n", description);
        exit(1);
    }
}

static void run_until(guest_machine *guest, guest_result expected)
{
    guest_result status = guest_run(guest, 1000000, NULL);
    if (status != expected || (status == GUEST_EXITED && guest_exit_code(guest))) {
        fprintf(stderr, "Expected status %d, received %d, guest exit %d. %s\n",
                (int)expected, (int)status, guest_exit_code(guest), guest_error(guest));
        exit(1);
    }
}

static guest_machine *open_fixture(const char *path)
{
    guest_options options = {.path = path, .format = "ne", .enable_display = 1};
    char error[512];
    guest_machine *guest = guest_open(&options, NULL, NULL, error, sizeof(error));
    expect(guest != NULL, error);
    run_until(guest, GUEST_WAITING);
    return guest;
}

static const uint32_t *picture(guest_machine *guest, xxemul_devices *devices)
{
    xxemul_video_frame frame;
    expect(guest_publish_video(guest, devices) == XXEMUL_STATUS_OK &&
           xxemul_devices_get_frame(devices, &frame), "Missing Win16 frame");
    expect(frame.format == XXEMUL_VIDEO_ARGB32 && frame.width == 640 && frame.height == 480 &&
           frame.stride == 640 * sizeof(uint32_t), "Expected a 640 by 480 Win16 desktop");
    return frame.pixels;
}

static void send(guest_machine *guest, xxemul_input_event event)
{
    expect(guest_device_input(guest, &event) == XXEMUL_STATUS_OK, "Cannot send Win16 menu input");
}

static void key(guest_machine *guest, uint16_t usage)
{
    send(guest, (xxemul_input_event){.type = XXEMUL_INPUT_KEY, .key = usage, .pressed = 1});
    send(guest, (xxemul_input_event){.type = XXEMUL_INPUT_KEY, .key = usage});
}

static void click(guest_machine *guest, int x, int y, uint8_t button)
{
    send(guest, (xxemul_input_event){.type = XXEMUL_INPUT_POINTER_ABSOLUTE, .x = x, .y = y});
    send(guest, (xxemul_input_event){.type = XXEMUL_INPUT_POINTER_BUTTON, .button = button, .pressed = 1});
    send(guest, (xxemul_input_event){.type = XXEMUL_INPUT_POINTER_BUTTON, .button = button});
}

static void check_console(const char *path, xxemul_devices *devices)
{
    /* Reference rows from TextOut("hello") with the emulator's 8x16 system font. */
    static const uint64_t hello[16] = {
        0, 0, 0x4000303000, 0x4000303000, 0x4000303000, 0x4000101000, 0x5838101038, 0x5838101038,
        0x6444101044, 0x6444101044, 0x447c101044, 0x4440101044, 0x4440101044, 0x4438383838, 0x4438383838, 0
    };
    guest_machine *guest = open_fixture(path);
    const uint32_t *pixels = picture(guest, devices);
    /* Caption, menu bar and the Standard IO child caption precede the first output line. */
    for (unsigned y = 0; y < 16; ++y) {
        for (unsigned x = 0; x < 40; ++x) {
            uint32_t expected = (hello[y] >> (39 - x)) & 1u ? 0xff000000u : 0xffffffffu;
            expect(pixels[(54 + y) * 640 + x] == expected, "Expected hello in the Watcom console");
        }
    }
    click(guest, 15, 25, 1); /* File */
    expect(picture(guest, devices)[36 * 640] == 0xff000000u, "Missing File popup");
    click(guest, 30, 89, 1); /* Exit */
    run_until(guest, GUEST_EXITED);
    guest_close(guest);
}

static void check_popup(const char *path, xxemul_devices *devices)
{
    guest_machine *guest = open_fixture(path);
    const uint32_t *pixels = picture(guest, devices);
    expect(pixels[150 * 640 + 200] == 0xff000000u && pixels[181 * 640 + 206] == 0xff000000u,
           "Missing popup border or check mark");
    key(guest, DOWN);
    key(guest, ENTER); /* Disabled */
    run_until(guest, GUEST_WAITING);
    key(guest, DOWN);
    expect(picture(guest, devices)[170 * 640 + 202] == 0xff000080u, "Missing menu selection");
    key(guest, ENTER); /* Go */
    run_until(guest, GUEST_WAITING);
    key(guest, UP); /* More */
    key(guest, RIGHT);
    key(guest, ENTER); /* Nested */
    run_until(guest, GUEST_WAITING);
    click(guest, 218, 195, 2); /* Stop */
    run_until(guest, GUEST_WAITING);
    key(guest, ESCAPE);
    run_until(guest, GUEST_EXITED);
    guest_close(guest);
}

int main(int argc, char **argv)
{
    expect(argc == 3, "Expected console and popup guests");
    xxemul_devices *devices = xxemul_devices_create();
    expect(devices != NULL, "Cannot allocate Win16 devices");
    check_console(argv[1], devices);
    check_popup(argv[2], devices);
    xxemul_devices_destroy(devices);
    return 0;
}
