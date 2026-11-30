#include "install_check.h"
#include "beam.h"
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <exec/memory.h>
#include <exec/types.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <stdio.h>
#include <string.h>
struct CheckFrame
{
    struct CheckFrame *parent;
    BPTR lock;
    struct FileInfoBlock *fib;
    char path[BEAM_MAX_PATH];
};
static struct CheckFrame *frame(const char *path, struct CheckFrame *parent)
{
    struct CheckFrame *f = AllocVec(sizeof(*f), MEMF_PUBLIC | MEMF_CLEAR);
    if (!f)
        return NULL;
    f->parent = parent;
    beam_copy(f->path, path, sizeof(f->path));
    f->lock = Lock((STRPTR)path, ACCESS_READ);
    if (f->lock)
        f->fib = AllocDosObject(DOS_FIB, NULL);
    if (!f->fib || !Examine(f->lock, f->fib) || (f->fib->fib_DirEntryType != ST_USERDIR && f->fib->fib_DirEntryType != ST_ROOT))
    {
        if (f->fib)
            FreeDosObject(DOS_FIB, f->fib);
        if (f->lock)
            UnLock(f->lock);
        FreeVec(f);
        return NULL;
    }
    return f;
}
static void pop(struct CheckFrame **top)
{
    struct CheckFrame *f = *top;
    *top = f->parent;
    FreeDosObject(DOS_FIB, f->fib);
    UnLock(f->lock);
    FreeVec(f);
}
int beam_install_check(const char *package, const char *parent, char *message, unsigned int cap)
{
    struct Process *process = (struct Process *)FindTask(NULL);
    APTR previous = process->pr_WindowPtr;
    struct CheckFrame *top = NULL;
    BPTR target = 0;
    struct InfoData *info = NULL;
    struct FileInfoBlock *fib = NULL;
    unsigned long required = 65536UL, blocks, needed;
    int result = 20, depth = 0, files = 0;
    const char *error = "Cannot inspect the installation package.";
    char path[BEAM_MAX_PATH];
    if (!message || !cap)
        return 20;
    message[0] = 0;
    process->pr_WindowPtr = (APTR)-1;
    target = Lock((STRPTR)parent, ACCESS_READ);
    fib = AllocDosObject(DOS_FIB, NULL);
    info = AllocVec(sizeof(*info), MEMF_PUBLIC | MEMF_CLEAR);
    if (!target || !fib || !Examine(target, fib) || fib->fib_DirEntryType <= 0)
    {
        error = "The installation destination is unavailable or is not a drawer.";
        result = 10;
        goto finish;
    }
    if (!info || !Info(target, info) || info->id_BytesPerBlock <= 0)
    {
        error = "Cannot check free space on the installation destination.";
        goto finish;
    }
    if (info->id_DiskState == ID_WRITE_PROTECTED)
    {
        error = "The installation destination is write protected.";
        result = 10;
        goto finish;
    }
    top = frame(package, NULL);
    if (!top)
        goto finish;
    while (top)
    {
        struct FileInfoBlock *entry = top->fib;
        if (!ExNext(top->lock, entry))
        {
            if (IoErr() != ERROR_NO_MORE_ENTRIES)
                goto finish;
            pop(&top);
            depth--;
            continue;
        }
        if (!strcmp(entry->fib_FileName, ".") || !strcmp(entry->fib_FileName, ".."))
            continue;
        if (++files > 2048 || required > 128UL * 1024UL * 1024UL)
            goto finish;
        if (entry->fib_DirEntryType == ST_USERDIR)
        {
            struct CheckFrame *child;
            beam_copy(path, top->path, sizeof(path));
            if (depth >= 24 || !AddPart(path, entry->fib_FileName, sizeof(path)) ||
                !(child = frame(path, top)))
                goto finish;
            top = child;
            depth++;
            required += 1024UL;
        }
        else if (entry->fib_DirEntryType == ST_FILE && entry->fib_Size >= 0)
        {
            unsigned long n = (unsigned long)entry->fib_Size;
            if (n > 128UL * 1024UL * 1024UL - required)
                goto finish;
            required += ((n + 511UL) & ~511UL) + 1024UL;
        }
        else
        {
            error = "The installation package contains an unsupported file or link.";
            goto finish;
        }
    }
    blocks = info->id_NumBlocks >= info->id_NumBlocksUsed
                 ? (unsigned long)(info->id_NumBlocks - info->id_NumBlocksUsed)
                 : 0;
    needed = required / (unsigned long)info->id_BytesPerBlock +
             (required % (unsigned long)info->id_BytesPerBlock ? 1UL : 0UL);
    if (blocks < needed)
    {
        snprintf(
            message, cap,
            "Not enough free space on the destination. Allow at least %lu KB for this package.",
            (required + 1023UL) / 1024UL);
        result = 10;
        goto finish;
    }
    result = 0;
    error = "Installation destination is writable and has sufficient free space.";
finish:
    while (top)
        pop(&top);
    if (fib)
        FreeDosObject(DOS_FIB, fib);
    if (info)
        FreeVec(info);
    if (target)
        UnLock(target);
    process->pr_WindowPtr = previous;
    if (!message[0])
        beam_copy(message, error, cap);
    return result;
}
