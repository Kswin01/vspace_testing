#include <microkit.h>
#include <stdint.h>
#include <sel4/sel4.h>
#include "vspace.h"
#include <sddf/util/printf.h>

#define VSPACE_CAP 3

uintptr_t small_mapping_mr;
uintptr_t large_mapping_mr;


// Define table data regions for our child
// microkit_uint64_t table_metadata[64];
// // microkit_uint64_t table_data[0x800 * (2 + 100)];

// #define ALIGN_DOWN_4K(addr) ((addr) & ~(0xFFF))

// static char hexchar(unsigned int v)
// {
//     return v < 10 ? '0' + v : ('a' - 10) + v;
// }

// void puthex64(uint64_t val)
// {
//     char buffer[16 + 3];
//     buffer[0] = '0';
//     buffer[1] = 'x';
//     buffer[16 + 3 - 1] = 0;
//     for (unsigned i = 16 + 1; i > 1; i--) {
//         buffer[i] = hexchar(val & 0xf);
//         val >>= 4;
//     }
//     microkit_dbg_puts(buffer);
// }

// void print_metadata() {
//     for (int i = 0; i < 64; i++) {
//         puthex64(i);
//         microkit_dbg_puts(" index with value: ");
//         puthex64(table_metadata[i]);
//         microkit_dbg_puts("\n");
//     }
// }

// void print_table(microkit_uint64_t *start, int lvl)
// {
//     for (int i = 0; i < 512; i++) {
//         if (start[i] != 0xffffffffffffffff) {
//             microkit_dbg_puts("Index: ");
//             puthex64(((uint64_t)&start[i] - (uint64_t)&table_data));
//             microkit_dbg_puts(" --- Level: ");
//             puthex64(lvl);
//             microkit_dbg_puts(" --- Entry: ");
//             puthex64(start[i]);
//             microkit_dbg_puts("\n");
//         }

//         if (start[i] != 0xffffffffffffffff && lvl < 3) {
//             return print_table(&table_data[start[i]/8], lvl + 1);
//         }
//     }
// }

// void print_table_all() {
//     for (int i = 0; i < 0x800 * (1 + 100); i++) {
//         if (table_data[i] != 0xffffffffffffffff && table_data[i] != 0) {
//             microkit_dbg_puts("Index: ");
//             puthex64(((uint64_t)&table_data[i] - (uint64_t)&table_data));
//             microkit_dbg_puts(" -- Found valid entry: ");
//             puthex64(table_data[i]);
//             microkit_dbg_puts("\n");
//         }
//     }
//     microkit_dbg_puts("\n");
// }

// microkit_uint64_t walk_table(microkit_uint64_t *start, uintptr_t addr, int lvl)
// {
//     // Get the 9 bit index for this level.
//     uintptr_t index = 0;
//     if (lvl == 1) {
//         // Index into the PUD
//         index = (addr & ((uintptr_t)0x1ff << 30)) >> 30;
//     } else if (lvl == 2) {
//         // Index into the PD
//         index = (addr & ((uintptr_t)0x1ff << 21)) >> 21;
//     } else if (lvl == 3) {
//         // Index into the PT
//         index = (addr & ((uintptr_t)0x1ff << 12)) >> 12;
//     }
//     // Multiple the index by 8, as

//     microkit_dbg_puts("This is the index we got: ");
//     puthex64(index);
//     microkit_dbg_puts("--- also written as index: ");
//     puthex64(((uint64_t)&start[index] - (uint64_t)&table_data));
//     microkit_dbg_puts(" -- And this is the value at start[index]: ");
//     puthex64(start[index]);
//     microkit_dbg_puts("\n");

//     if (lvl == 3) {
//         puthex64(start[index]);
//         microkit_dbg_puts("\n");
//        return start[index];
//     } else {
//         walk_table(&table_data[start[index]/8], addr, lvl + 1);
//     }
// }

// seL4_Word get_page(uint8_t child_id, uintptr_t addr) {
//     // assert(child_id < 64);
//     // assert(table_metadata[child_id] != 0xffffffffffffffff);
//     // Pass through the address to the PUD
//     microkit_uint64_t page = walk_table(&table_data[table_metadata[0]/8], addr, 1);
//     microkit_dbg_puts("This is what we got from walk_table:  ");
//     puthex64(page);
//     microkit_dbg_puts("\n");

//     return page;
// }

// uint32_t read_addr(uintptr_t addr_read, uintptr_t *val) {
//     seL4_Word page = get_page(0, addr_read);
//     // seL4_Word page = table_data[1];
//     if (page == 0 || page == 0xffffffffffffffff) {
//         return 1;
//     }
//     seL4_ARM_Page_Map(page, VSPACE_CAP, 0x600000, seL4_AllRights, seL4_ARM_Default_VMAttributes);

//     microkit_dbg_puts("We mapped the page!\nAttempting to read: ");
//     uint64_t *ptr_to_page = (uint64_t *) (0x600000 + (addr_read & 0xfff));
//     puthex64(*ptr_to_page);
//     microkit_dbg_puts("\n");
//     *val = *ptr_to_page;
//     return 0;
// }

microkit_msginfo protected(microkit_channel ch, microkit_msginfo msginfo) {
    uintptr_t ptr = microkit_mr_get(0);
    sddf_dprintf("We got a PPC in Parent!\nThis is the address we have been given: %p\n", ptr);

    // microkit_dbg_puts("\n");
    // print_table_all();
    uintptr_t ret = 0;
    libvspace_read_word(0, ptr, &ret);

    sddf_dprintf("This is the value we read: 0x%x\n", ret);

    return microkit_msginfo_new(0, 0);
}

// void unwind_callstack()
// {
//     // Get the current frame pointer for the child process, stored in the x29 register.
//     seL4_UserContext child_context = {0};
//     seL4_TCB_ReadRegisters(BASE_TCB_CAP + 0, seL4_False, 0, 36, &child_context);
//     microkit_dbg_puts("Read registers from child!\nReading register x29: ");
//     puthex64(child_context.x29);
//     microkit_dbg_puts("\n");
//     seL4_Word fp = child_context.x29;

//     // Loop and read the start of the frame pointer, save the lr value and load the next fp
//     for (int i = 0; i < 4; i++) {
//         // The LR should be one word above the FP
//         seL4_Word lr_addr = fp + sizeof(seL4_Word);

//         // We need to traverse the frame stack chain. We want to save the value of the LR in the frame
//         // entry as part of our perf callchain, and then look at the next frame record.
//         seL4_Word read_lr = 0;
//         uint32_t lr_err = (seL4_Word) read_addr(lr_addr, &read_lr);
//         seL4_Word read_fp = 0;
//         uint32_t fp_err = (seL4_Word) read_addr(fp, &read_fp);
//         if (!lr_err && !fp_err) {
//             // Set the fp value to the next frame entry
//             fp = read_fp;
//             microkit_dbg_puts("This is the LR for stack frame ");
//             puthex64(i);
//             microkit_dbg_puts(": ");
//             puthex64(read_lr);
//             microkit_dbg_puts("\n");
//             // If the fp is 0, then we have reached the end of the frame stack chain
//             if (fp == 0) {
//                 break;
//             }
//         } else {
//             microkit_dbg_puts("Unable to read, finishing call stack unwinding!\n");
//             break;
//         }
//     }

// }

void init(void) {
    microkit_dbg_puts("Starting parent PD!\n");
    libvspace_set_small_mapping_region(small_mapping_mr);
    libvspace_set_large_mapping_region(large_mapping_mr);

    // microkit_dbg_puts("This is the size of table_metadata: ");
    // puthex64(0x800 * (1 + 100));
    // microkit_dbg_puts("\n");
    // print_metadata();
    // print_table_all();
    // Attempting to read things
    // print_table(&table_data[table_metadata[0]/8], 0);
    // microkit_uint64_t page = walk_table(&table_data[table_metadata[0]/8], 0);
    // Find specific page that we want to map in
    // microkit_dbg_puts("This is the page that we got: ");
    // puthex64(page);
    // microkit_dbg_puts("\nAttempting to Map the page somewhere\n");

    // seL4_ARM_Page_Map(page, VSPACE_CAP, 0x300000, seL4_AllRights, seL4_ARM_Default_VMAttributes);

    // microkit_dbg_puts("We mapped the page!\nAttempting to read: ");
    // uint64_t *ptr_to_page = (uint64_t *) 0x300000;
    // puthex64(*ptr_to_page);
    // microkit_dbg_puts("\n");
}

void notified(microkit_channel ch) {
    // microkit_dbg_puts("We're in the parent notified! Attempting to unwind callstack!\n");
    // unwind_callstack();
}