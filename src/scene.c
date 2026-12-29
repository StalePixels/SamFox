#include <stdint.h>
#include <arch/zxn.h>

#include "file/file.h"
#include "layer2/layer2.h"
#include "spooge.h"
#include "scene.h"

#define PAGES 6                 /* 8K pages in one picture */
#define LONGEST 4096            /* the longest packed page: tools/art/pack.py checks it */

typedef struct {
    int32_t at;                 /* from the start of SPO/OGE's data, negative */
    uint16_t length;
} entry_t;

static entry_t table[PAGES];
static uint8_t packed[LONGEST];

uint8_t scene_show(uint8_t n)
{
    uint8_t page;

    /* The table is the end of the pictures, and they end where SPO/OGE's own
     * data starts. sp_nex_data_seek counts from there. */
    if (sp_nex_data_seek((uint32_t)-(int32_t)((SCENES - n) * sizeof table))
        || sp_nex_data_read(table, sizeof table) != sizeof table)
        return SPO_PROGRAM;
    sp_l2_hide();
    load_palette(n == SCENE_TITLE ? SET_TITLE : SET_FOX, RPC_SELECT_LAYER_2_PALETTE_0);
    for (page = 0; page < PAGES; ++page) {
        if (sp_nex_data_seek((uint32_t)table[page].at)
            || sp_nex_data_read(packed, table[page].length) != table[page].length)
            return SPO_PROGRAM;
        sp_l2_256_zx7_load_page(page, packed);
    }
    sp_l2_show();
    return SPO_OK;
}
