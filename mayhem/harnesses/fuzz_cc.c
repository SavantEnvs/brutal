// C front-end, as sources/utils/cc/main.c drives it: lex, preprocess, report scan errors
// (scan_dump_error), parse, sema, AST JSON dump and C emission. Output goes to an in-memory buffer
// instead of stdout/stderr.
#include <brutal-alloc>
#include <brutal-io>
#include <cc/dump.h>
#include <cc/lex/pproc.h>
#include <cc/parse.h>
#include <cc/sema.h>
#include <cc/trans.h>
#include <json/emit.h>

int LLVMFuzzerTestOneInput(uint8_t const *data, size_t size)
{
    HeapAlloc heap;
    heap_alloc_init(&heap, NODE_DEFAULT);

    Buf source_buf;
    buf_init(&source_buf, size + 1, base$(&heap));
    buf_write(&source_buf, data, size);

    Scan scan;
    scan_init(&scan, buf_str(&source_buf));

    Lex unprocessed = clex(&scan, base$(&heap));
    Lex processed = cproc_file(&unprocessed, str$("input.c"), base$(&heap));

    Buf out;
    buf_init(&out, 512, base$(&heap));

    if (!scan_dump_error(&scan, buf_writer(&out)))
    {
        CUnit unit = cparse_unit(&processed, base$(&heap));
        CSema sema;
        csema_init(&sema, base$(&heap));
        unit = csema_unit(&sema, unit, base$(&heap));

        Emit emit;
        emit_init(&emit, buf_writer(&out));
        Json json = cdump_unit(unit, base$(&heap));
        json_emit(json, &emit);
        cc_trans_unit(&emit, unit);
        emit_deinit(&emit);
    }

    heap_alloc_deinit(&heap);
    return 0;
}
