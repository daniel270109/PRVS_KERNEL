#include <stdint.h>
#include <stddef.h>


struct hw_video_mode {
    uint64_t    pitch;
    uint64_t    width;
    uint64_t    height;
    uint16_t    bpp;
    uint8_t     memory_model;
    uint8_t     red_mask_size;
    uint8_t     red_mask_shift;
    uint8_t     green_mask_size;
    uint8_t     green_mask_shift;
    uint8_t     blue_mask_size;
    uint8_t     blue_mask_shift;
};

struct hw_framebuffer {
    void*       address;
    uint64_t    width;
    uint64_t    height;
    uint64_t    pitch;
    uint16_t    bpp;
    uint8_t     memory_model;
    uint8_t     red_mask_size;
    uint8_t     red_mask_shift;
    uint8_t     green_mask_size;
    uint8_t     green_mask_shift;
    uint8_t     blue_mask_size;
    uint8_t     blue_mask_shift;
    uint8_t     unused[7];
    uint64_t    edid_size;
    void *      edid;
    /* Response revision 1 */
    uint64_t    mode_count;
    struct hw_video_mode* modes;
};

/* BASIC HARDWARE INFO 
 * ENTHÄLT:     
 *  - RAM Total
 *  - RAM Usable
 *  - (RAM Reserved über "RAM TOTAL - RAM USABLE")
 *  - PAGE ARRAY
 *  - Boot Time
 *  - Framebuffer Info (übernommen von Limine)
 *  - Boot Code Base (für SMP)
 */
typedef struct {
    size_t total_ram;
    size_t usable_ram;
    size_t hhdm_size;

    uint64_t* page_array;

    int64_t boot_time;

    struct {
        uint64_t fb_count;
        struct hw_framebuffer** fb;
    } fb_info;

    uintptr_t boot_code_base;
    uintptr_t rsdp_base;

} hw_info_t;

// HARDWARE INFO STRUCTURE
extern hw_info_t hw_info;