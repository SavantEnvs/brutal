// UI layout mini-language parser (dock/flex/grid, gravity, spacing, sizes), driven the way upstream's
// own test does (sources/utils/test/brutal/ui/parser.c): ui_parse_layout() on a Scan, then the scan
// errors are reported with scan_dump_error(). ui_parse_layout_str() is not used because it
// assert-aborts on any syntax error by contract (its callers pass compile-time layout strings).
#include <brutal-alloc>
#include <brutal-io>
#include <brutal-ui>

int LLVMFuzzerTestOneInput(uint8_t const *data, size_t size)
{
    HeapAlloc heap;
    heap_alloc_init(&heap, NODE_DEFAULT);

    Scan scan;
    scan_init(&scan, str_n$(size, (char const *)data));

    UiLayout layout = {};
    ui_parse_layout(&layout, &scan);

    Buf out;
    buf_init(&out, 512, base$(&heap));
    scan_dump_error(&scan, buf_writer(&out));

    heap_alloc_deinit(&heap);
    return 0;
}
