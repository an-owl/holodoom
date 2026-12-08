//
// Created by an_owl on 30/11/2026.
//

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <sys/mman.h>

#include "holo_harness.h"
#include "i_video.h"
#include "v_video.h"
#include "d_event.h"
#include "d_main.h"

int read_exact(int fd, void* buf, size_t nbytes)
{
    ssize_t cursor = 0;
    while (cursor < nbytes)
    {
        ssize_t rc = read(fd, buf, nbytes - cursor);
        switch (rc)
        {
        case 0:
            return EOF;
        case -1:
            return errno;
        default:
            cursor += rc;
        }
    }

    return 0;
}

int setup_ns_memory(struct HoloConfig *cfg, const struct MemoryRangeInfo range_info[], const int range_info_len)
{
    size_t len = 0;
    for (int i = 0; i < range_info_len; i++)
    {
        len += range_info[i].size;
    }

    cfg->memory_size = len;
    cfg->memory_range_ptr = aligned_alloc(0x1000,len);
    if (cfg->memory_range_ptr == NULL)
    {
        printf("Out of memory");
        return -1;
    }

    size_t cursor = 0;
    for (int i = 0; i < range_info_len; i++)
    {
        int *err = mmap(
            cfg->memory_range_ptr + cursor,
            range_info[i].size,
            PROT_READ | PROT_WRITE, MAP_SHARED | MAP_FIXED,
            range_info[i].file_descriptor,
            range_info[i].ns_offset
        );

        if (err == MAP_FAILED)
        {
            printf("Failed to map memory range - %s\n", strerror(errno));
            exit(2);
        }

        cursor = range_info[i].size + cursor;
    }
    return 0;
}

struct HoloConfig* setup_holo_harness()
{
    struct HoloConfig* cfg = &HOLO_CONFIGURATION;

    int32_t num_ranges;
    int32_t info_typ_size;
    struct MemoryRangeInfo* range_info;
    int64_t cparm[2];
    char newline_char;
    ssize_t err = 0;


    err = read_exact(STDIN_FILENO, &num_ranges, sizeof(num_ranges));
    if (err) goto fail;

    err = read_exact(STDIN_FILENO, &info_typ_size, sizeof(info_typ_size));
    if (err) goto fail;

    if (info_typ_size != sizeof(struct MemoryRangeInfo))
    {
        printf("Unexpected config format; failing\n");
        goto fail;
    }

    range_info = malloc(num_ranges * info_typ_size);
    if (range_info == NULL)
    {
        printf("Out of memory\n");
        exit(1);
    };
    err = read_exact(STDIN_FILENO, range_info, num_ranges * info_typ_size);
    if (err) goto fail;

    err = read_exact(STDIN_FILENO, cparm, sizeof(cparm));
    if (err) goto fail;

    cfg->cparm1 = cparm[0];
    cfg->cparm2 = cparm[1];

    err = read_exact(STDIN_FILENO, &newline_char, sizeof(newline_char));
    if (err) goto fail;

    setup_ns_memory(cfg, range_info, num_ranges);

    return cfg;

fail:
    printf("Failed to get Holo args from stdin. Exiting with status %d\n", errno);
    exit(err);
}

void I_InitGraphics()
{
    I_ShutdownGraphics();
    screens[0] = HOLO_FRAME;
}

void I_ShutdownGraphics()
{
    if (HOLO_CONFIGURATION.memory_range_ptr == NULL) {
        printf("Who nuked the config?\n");
    }
    // Just wipes the framebuffer
    memset(HOLO_CONFIGURATION.memory_range_ptr + PALETTE_OFFSET,0,PALETTE_LEN);
    memset(HOLO_FRAME,0, HOLO_FRAME_LEN);
}

struct PixColour
{
    unsigned char red;
    unsigned char green;
    unsigned char blue;
};

void I_SetPalette(unsigned char* palette)
{
    struct PixColour *colors = (struct PixColour*)(HOLO_CONFIGURATION.memory_range_ptr + PALETTE_OFFSET);

    int i;
    int c;

    // set the X colormap entries
    for (i = 0; i < 256; i++)
    {
        c = gammatable[usegamma][*palette++];
        colors[i].red = c;
        c = gammatable[usegamma][*palette++];
        colors[i].green = c;
        c = gammatable[usegamma][*palette++];
        colors[i].blue = c;
    }
}

void I_UpdateNoBlit()
{
    // IDK that this is supposed to do.
    // Original doesn't seem to know either
}

void I_FinishUpdate(void)
{
    // This function looks like its job is to push the framebuffer to the display.
    // In our case it's the hosts job to fetch and draw the framebuffer
}

void I_ReadScreen(byte* scr)
{
    memcpy(scr, HOLO_FRAME, SCREENWIDTH * SCREENHEIGHT);
}

void I_StartFrame()
{
        // er?
}



/// Fetches user inputs
static void submit_ctl(unsigned char ctl, boolean pos)
{
    event_t event = {0};
    event.type = (pos) ? ev_keydown : ev_keyup;
    event.data1 = ctl;

    D_PostEvent(&event);
}

void I_StartTic()
{
    static struct UserInput old_input = { .bitmap = {0} };
    struct UserInput new_input;
    memcpy(&new_input, HOLO_CONFIGURATION.memory_range_ptr, sizeof(new_input));
    unsigned char ctl_diff[CTL_BITMAP_LEN];

    for (int i = 0; i < CTL_BITMAP_LEN; i++)
    {
        ctl_diff[i] = old_input.bitmap[i] ^ new_input.bitmap[i];
    }

    unsigned char ctl;
    boolean state;

    for (int i = 0; i < CTL_BITMAP_LEN; i++)
    {
        for (int bit = 0; bit < 8; bit++)
        {
            unsigned char mask = 1u << bit;
            if (ctl_diff[i] & mask)
            {
                ctl = i * 8 + bit;
                state = (new_input.bitmap[i] & mask) != 0;
                submit_ctl(ctl, state);
            }
        }
    }

    old_input = new_input;
}