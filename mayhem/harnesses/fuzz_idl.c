// IDL compiler, as sources/utils/idl/main.c drives it. The first input byte picks the backend the
// CLI selects with --json / --header / --source; output goes to an in-memory buffer.
#include <brutal-alloc>
#include <brutal-io>
#include <cc/trans.h>
#include <idl/cgen.h>
#include <idl/json.h>
#include <idl/parse.h>
#include <idl/sema.h>
#include <json/emit.h>

int LLVMFuzzerTestOneInput(uint8_t const *data, size_t size)
{
    if (size < 1)
    {
        return 0;
    }

    int mode = data[0] % 3;
    data++;
    size--;

    HeapAlloc heap;
    heap_alloc_init(&heap, NODE_DEFAULT);

    Buf source_buf;
    buf_init(&source_buf, size + 1, base$(&heap));
    buf_write(&source_buf, data, size);

    Scan scan;
    scan_init(&scan, buf_str(&source_buf));

    IdlModule module = idl_parse_module(&scan, base$(&heap));

    Buf out;
    buf_init(&out, 512, base$(&heap));

    // idl_sema_module() loads each `import` from sources/protos/<name>.idl relative to the working
    // directory and panics ("File not found!") when it is missing, as the CLI does when run outside
    // the source tree. That is an environment precondition, not a parser bug: only run sema/codegen
    // when every import resolves (idl_import_module is the same public loader sema uses).
    bool imports_ok = true;
    vec_foreach_v(import, &module.imports)
    {
        IdlModule imported;
        if (!idl_import_module(import.name, &imported, base$(&heap)).succ)
        {
            imports_ok = false;
            break;
        }
    }

    if (!scan_dump_error(&scan, buf_writer(&out)) && imports_ok)
    {
        Emit emit;
        emit_init(&emit, buf_writer(&out));
        module = idl_sema_module(module, base$(&heap));

        if (mode == 0)
        {
            json_emit(idl_jgen_module(module, base$(&heap)), &emit);
        }
        else if (mode == 1)
        {
            cc_trans_unit(&emit, idl_cgen_header(module, base$(&heap)));
        }
        else
        {
            cc_trans_unit(&emit, idl_cgen_source(module, base$(&heap)));
        }

        emit_deinit(&emit);
    }

    heap_alloc_deinit(&heap);
    return 0;
}
