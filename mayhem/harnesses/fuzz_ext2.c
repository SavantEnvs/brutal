// ext2 image walker, as sources/utils/fstools/main.c drives it, with the block device backed by
// the fuzz input (read-only; reads past the end are zero-filled) instead of a file. Parse errors
// return instead of UNWRAP-aborting like the CLI does.
#include <brutal-alloc>
#include <brutal-ds>
#include <brutal-mem>
#include <fs/block.h>
#include <fs/ext2/ext2.h>

typedef struct
{
    void *buf;
    size_t count;
} MemBlockData;

typedef struct
{
    FsBlockImpl _impl;
    uint8_t const *data;
    size_t size;
    Alloc *alloc;
    Vec(MemBlockData) blocks;
} MemBlock;

static FsBlockResult mem_block_acquire(MemBlock *self, void **buf, size_t count, size_t lba, FsBlockFlags flags)
{
    MemBlockData block = {.count = count};
    block.buf = alloc_malloc(self->alloc, count * 512);
    mem_set(block.buf, 0, count * 512);

    if ((flags & FS_BLOCK_READ) && lba <= self->size / 512)
    {
        size_t off = lba * 512;
        if (off < self->size)
        {
            size_t n = self->size - off;
            if (n > count * 512)
            {
                n = count * 512;
            }
            mem_cpy(block.buf, self->data + off, n);
        }
    }

    *buf = block.buf;
    vec_push(&self->blocks, block);
    return OK(FsBlockResult, (Success){});
}

// Same lookup as fstools' file_block_release: ext2 passes back the buffer pointer it acquired.
static FsBlockResult mem_block_release(MemBlock *self, void const **buf)
{
    vec_foreach_idx(i, v, &self->blocks)
    {
        if (v->buf == (void const *)buf)
        {
            void *b = v->buf;
            vec_splice(&self->blocks, i, 1);
            alloc_free(self->alloc, b);
            return OK(FsBlockResult, (Success){});
        }
    }
    return ERR(FsBlockResult, FS_BLOCK_ERROR);
}

typedef struct
{
    Ext2Fs *fs;
    int depth;
    int files;
} WalkCtx;

// Recursive directory walk like fstools' file_block_dump, bounded so a directory cycle in the image
// terminates.
static Iter walk(Ext2FsFile *file, WalkCtx *ctx)
{
    if (++ctx->files > 4096)
    {
        return ITER_STOP;
    }

    if (!str_eq(file->name, str$(".")) && !str_eq(file->name, str$("..")) && ctx->depth < 8)
    {
        ctx->depth++;
        ext2_fs_iter(ctx->fs, &file->inode, (Ext2IterFileFn *)walk, ctx);
        ctx->depth--;
    }

    return ITER_CONTINUE;
}

int LLVMFuzzerTestOneInput(uint8_t const *data, size_t size)
{
    HeapAlloc heap;
    heap_alloc_init(&heap, NODE_DEFAULT);

    MemBlock block = {
        ._impl = {
            .acquire = (FsAcquireBlock *)mem_block_acquire,
            .release = (FsReleaseBlock *)mem_block_release,
            .block_size = 512,
        },
        .data = data,
        .size = size,
        .alloc = base$(&heap),
    };
    vec_init(&block.blocks, base$(&heap));

    Ext2Fs fs = {};
    if (ext2_init(&fs, &block._impl, base$(&heap)).succ)
    {
        Ext2FsInode root = {};
        if (ext2_inode(&fs, &root, 2).succ)
        {
            WalkCtx ctx = {.fs = &fs};
            ext2_fs_iter(&fs, &root, (Ext2IterFileFn *)walk, &ctx);
        }
    }

    heap_alloc_deinit(&heap);
    return 0;
}
