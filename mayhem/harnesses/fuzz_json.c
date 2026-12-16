// JSON parser (the loader's boot config, service manifests) and emitter.
#include <brutal-alloc>
#include <brutal-io>
#include <json/emit.h>
#include <json/parser.h>

int LLVMFuzzerTestOneInput(uint8_t const *data, size_t size)
{
    HeapAlloc heap;
    heap_alloc_init(&heap, NODE_DEFAULT);

    Json json = json_parse_str(str_n$(size, (char const *)data), base$(&heap));

    // json_parse_str() reports a syntax error as a top-level JSON_ERROR value, which json_emit()
    // does not accept (it panics on unknown types); only emit successfully parsed documents.
    if (json.type != JSON_ERROR)
    {
        Buf out;
        buf_init(&out, 512, base$(&heap));
        Emit emit;
        emit_init(&emit, buf_writer(&out));
        json_emit(json, &emit);
        emit_deinit(&emit);
    }

    heap_alloc_deinit(&heap);
    return 0;
}
