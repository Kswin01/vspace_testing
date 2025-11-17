#include <microkit.h>
#include <stdint.h>

uint64_t test_var = 0x69420;
volatile uint64_t test_var2 = 0x69420;
static char hexchar(unsigned int v)
{
    return v < 10 ? '0' + v : ('a' - 10) + v;
}


void puthex64(uint64_t val)
{
    char buffer[16 + 3];
    buffer[0] = '0';
    buffer[1] = 'x';
    buffer[16 + 3 - 1] = 0;
    for (unsigned i = 16 + 1; i > 1; i--) {
        buffer[i] = hexchar(val & 0xf);
        val >>= 4;
    }
    microkit_dbg_puts(buffer);
}

void func2() {
    microkit_dbg_puts("We are in func2! Notifying parent to unwind our callstack!\n");
    // TODO: Change this to generate a fault rather than a notification
    microkit_notify(1);
}

void func1() {
    microkit_dbg_puts("We are in func1!\n");
    func2();
}

void init(void) {
    microkit_dbg_puts("Starting child PD!\n");
     uint64_t test_stack_read = 0x12345678;
    microkit_dbg_puts("Starting child PD!\nMaking a PPCALL to parent with address: ");
    puthex64((uint64_t)&test_var);
    microkit_dbg_puts("\n");
    microkit_mr_set(0, (uint64_t) &test_var);
    microkit_ppcall(1, microkit_msginfo_new(0,1));
    microkit_dbg_puts("Asking parent to read a local variable: ");
    puthex64((uint64_t)&test_stack_read);
    microkit_dbg_puts("\n");
    microkit_mr_set(0, (uint64_t) &test_stack_read);
    microkit_ppcall(1, microkit_msginfo_new(0,1));

    func1();

}

void notified(microkit_channel ch) {
    microkit_dbg_puts("We're in the child notified!\n");
}