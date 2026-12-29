// A title's name from ns, by every way the console offers. Plain C, also included from C++.
//
// The first question is the one every libnx program asks (command 0). On Switch 2 it doesn't give a usable name for
// some titles; the newer command (6, nsGetApplicationControlData2) is asked then, with the plain icon, the small icon
// and the title's second set of control data (Switch 2 Edition), and with room for bigger icons.
#pragma once

#include <stdio.h>
#include <switch.h>
#include "nacp_name.h"

// Returns false when no way gave a name. `diag` gets what each way answered, for the log.
static inline bool title_name_from_ns(u64 id, int lang_slot, char *out, size_t out_size, char *diag, size_t diag_size) {
    const size_t room = 0x80000;
    diag[0] = '\0';
    NsApplicationControlData *ctrl = (NsApplicationControlData *)malloc(room);
    if (!ctrl) {
        snprintf(diag, diag_size, "out of memory");
        return false;
    }
#if defined(__SWITCH2__)
    const int ways = 5;
#else
    const int ways = 1;
#endif
    bool ok = false;
    size_t used = 0;
    for (int way = 0; way < ways && !ok; way++) {
        memset(ctrl, 0, sizeof(ctrl->nacp));
        u64 size = 0;
        Result rc;
        if (way == 0) {
            rc = nsGetApplicationControlData(NsApplicationControlSource_Storage, id, ctrl, sizeof(*ctrl), &size);
        } else {
#if defined(__SWITCH2__)
            u32 unk = 0;
            rc = nsGetApplicationControlData2(NsApplicationControlSource_Storage, id, ctrl, room,
                                              (u8)((way - 1) & 1), (u8)((way - 1) >> 1), &size, &unk);
#else
            break;
#endif
        }
        if (R_SUCCEEDED(rc)) ok = nacp_title_name(&ctrl->nacp, lang_slot, out, out_size);
        const u8 *n = (const u8 *)&ctrl->nacp;
        int w = snprintf(diag + used, diag_size - used, "%s%d: 0x%X size 0x%X format %u %02X%02X%02X%02X", used ? ", " : "",
                         way, (unsigned)rc, (unsigned)size, n[NACP_FORMAT_OFFSET], n[0], n[1], n[2], n[3]);
        if (w > 0) used += (size_t)w < diag_size - used ? (size_t)w : diag_size - used - 1;
    }
    free(ctrl);
    return ok;
}
