// gzip/deflate compressor round trip, as sources/utils/gzip + gunzip do: compress the input,
// decompress the result, and abort if the bytes differ (a compressor/decompressor bug).
#include <brutal-alloc>
#include <brutal-debug>
#include <brutal-io>
#include <codec-gzip>

static bool same_bytes(uint8_t const *a, uint8_t const *b, size_t n)
{
    for (size_t i = 0; i < n; i++)
    {
        if (a[i] != b[i])
        {
            return false;
        }
    }
    return true;
}

int LLVMFuzzerTestOneInput(uint8_t const *data, size_t size)
{
    HeapAlloc heap;
    heap_alloc_init(&heap, NODE_DEFAULT);

    IoMem in;
    io_mem_init(&in, size, data);

    Buf compressed;
    buf_init(&compressed, 512, base$(&heap));
    IoResult res = gzip_compress_stream(buf_writer(&compressed), io_mem_reader(&in));

    if (res.succ)
    {
        IoMem cin;
        io_mem_init(&cin, buf_used(&compressed), buf_begin(&compressed));

        Buf round;
        buf_init(&round, size + 1, base$(&heap));
        IoResult dres = gzip_decompress_stream(buf_writer(&round), io_mem_reader(&cin));

        if (!dres.succ || buf_used(&round) != size || !same_bytes(buf_begin(&round), data, size))
        {
            panic$("deflate round trip mismatch: in={} out={}", size, buf_used(&round));
        }
    }

    heap_alloc_deinit(&heap);
    return 0;
}
