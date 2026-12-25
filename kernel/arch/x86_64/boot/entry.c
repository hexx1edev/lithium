void kentry() {
    volatile char* data = "Some data";

    data[0] = 'f';

    for (;;) {}
}