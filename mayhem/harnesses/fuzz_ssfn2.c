// SSFN2 font loader, as sources/utils/fontinfo/main.c drives it, over an in-memory buffer,
// then the GfxFont built from the collection measures a string (glyph lookup + advance).
#include <brutal-alloc>
#include <brutal-gfx>
#include <brutal-io>
#include <codec-ssfn2>

int LLVMFuzzerTestOneInput(uint8_t const *data, size_t size)
{
    HeapAlloc heap;
    heap_alloc_init(&heap, NODE_DEFAULT);

    Buf buf;
    buf_init(&buf, size + 1, base$(&heap));
    buf_write(&buf, data, size);

    SSFN2Collection coll;
    if (ssfn2_load(buf_rseek(&buf), &coll, base$(&heap)).succ && coll.len > 0)
    {
        GfxFont font = ssfn2_font(&coll);
        GfxFontStyle style = GFX_FONT_DEFAULT;
        gfx_font_metrics(font, style);
        gfx_font_measure(font, style, str$("Hello, brutal! 0123"));
    }

    heap_alloc_deinit(&heap);
    return 0;
}
