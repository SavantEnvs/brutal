// gzip stream decoder, as sources/utils/gunzip/main.c drives it, from memory into memory.
#include <brutal-alloc>
#include <brutal-io>
#include <codec-gzip>

int LLVMFuzzerTestOneInput(uint8_t const *data, size_t size)
{
    HeapAlloc heap;
    heap_alloc_init(&heap, NODE_DEFAULT);

    IoMem in;
    io_mem_init(&in, size, data);

    Buf out;
    buf_init(&out, 512, base$(&heap));

    gzip_decompress_stream(buf_writer(&out), io_mem_reader(&in));

    heap_alloc_deinit(&heap);
    return 0;
}
