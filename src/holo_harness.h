//
// Created by an_owl on 30/11/2026.
//

#ifndef HOLODOOM_HOLO_HARNESS_H
#define HOLODOOM_HOLO_HARNESS_H

#include <stdint.h>

/**
 *
*/
struct MemoryRangeInfo
{
    /// Indicates the file descriptor this NSID is mapped to
    int file_descriptor;
    // Indicates the ID of the NS that this range targets.
    int32_t namespace_id;
    /**
     * Indicates the offset into the NS that this range describes.
     * The NS should not be accessed outside the ns_offset..size range.
    */
    size_t ns_offset;
    /// Indicates the size of the indicated range.
    size_t size;
};

/**
 * Contains the configuration passed to doom from Holo.
 * `setup_holo_harness` will map all memory ranges into a flat memory range
 * and pass a pointer to and length of the namespace memory.
*/
struct HoloConfig
{
    uint64_t cparm1;
    uint64_t cparm2;

    char* memory_range_ptr;
    uint64_t memory_size;
};

static struct HoloConfig HOLO_CONFIGURATION;
#define USER_INPUT_OFFSET 0
#define PALETTE_OFFSET 256 // Palette is 256*3 bytes, so the end is at 1024.
#define FRAME_OFFSET 1024
#define PALETTE_LEN (256*3)

#define CTL_BITMAP_LEN (256/8)

struct UserInput
{
    unsigned char bitmap[CTL_BITMAP_LEN];
};

/**
 * Reads stdin to fetch the args passed by Holo.
 * Returns a pointer to a `HoloConfig` structure.
 *
 * Upon an error this fn will *not* return.
 * It will exit the process with a nonzero status.
*/
struct HoloConfig* setup_holo_harness();

/**
 * Reads over the `UserInputDif` to fetch a keycode.
 * The `diff.old` bit representing the keycode shall be cleared to `0`
 *
 * If no keycodes remain then this function shall return `-1`
*/
uint16_t user_input_iter(struct UserInputDif* diff);

#define HOLO_FRAME (HOLO_CONFIGURATION.memory_range_ptr + FRAME_OFFSET)
#define HOLO_FRAME_LEN (HOLO_CONFIGURATION.memory_size - FRAME_OFFSET)

#endif //HOLODOOM_HOLO_HARNESS_H
