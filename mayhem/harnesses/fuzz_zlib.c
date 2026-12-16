// zlib decoder: header, adler32 and the fixed-buffer *_data inflate path.
#include <codec-zlib>

static uint8_t out[64 * 1024];

int LLVMFuzzerTestOneInput(uint8_t const *data, size_t size)
{
    zlib_decompress_data(data, size, out, sizeof(out));
    return 0;
}
