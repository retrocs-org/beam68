/* Real native socket/file transport, served only by our loopback fixture. */
#include "aminet.h"
#include "aminet_http.h"
#include "stack_guard.h"
#include <dos/dos.h>
#include <dos/dostags.h>
#include <exec/types.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
unsigned short beam_aminet_qa_port;
static char root[120], part[200], port_file[200], server_log[200];
static const char *remote = "/util/wb/Fixture.lha";
static int check(int ok, const char *name)
{
    printf("%s: %s\n", ok ? "PASS" : "FAIL", name);
    fflush(stdout);
    return ok;
}
static int start(int scenario)
{
    char command[700];
    int i;
    FILE *file;
    unsigned int port = 0;
    sprintf(port_file, "%s/port-%d", root, scenario);
    sprintf(server_log, "%s/server-%d.log", root, scenario);
    sprintf(command, "Run >NIL: Builds:AminetHTTPFixture %d \"%s\" \"%s\"", scenario, port_file,
            server_log);
    if (SystemTags(command, NP_StackSize, 32768UL, TAG_DONE))
        return 0;
    for (i = 0; i < 200; i++)
    {
        file = fopen(port_file, "r");
        if (file)
        {
            fscanf(file, "%u", &port);
            fclose(file);
            if (port > 0 && port < 65536U)
                break;
        }
        Delay(1);
    }
    beam_aminet_qa_port = (unsigned short)port;
    return port > 0 && port < 65536U;
}
static int seed(void)
{
    FILE *file = fopen(part, "wb");
    struct BeamAminetPartial partial;
    if (!file)
        return 0;
    fputs("xx-", file);
    if (fclose(file))
        return 0;
    partial.offset = 3;
    partial.total = 7;
    partial.hash = beam_aminet_partial_hash(2166136261UL, (const unsigned char *)"xx-", 3);
    strcpy(partial.etag, "\"one\"");
    return beam_aminet_partial_save(remote, part, &partial);
}
static int content(const char *expected)
{
    char text[20] = {0};
    FILE *file = fopen(part, "rb");
    size_t n;
    if (!file)
        return 0;
    n = fread(text, 1, sizeof(text), file);
    fclose(file);
    return n == strlen(expected) && !memcmp(text, expected, n);
}
static int cancelled(unsigned long bytes, unsigned long total)
{
    (void)total;
    return bytes < 3;
}
static int qa(int argc, char **argv)
{
    struct BeamAminetPartial partial;
    BPTR dir;
    int i, ok = 1, rc;
    char error[160];
    (void)argc;
    (void)argv;
    for (i = 0; i < 100; i++)
    {
        sprintf(root, "T:Beam68ResumeQA%02d", i);
        dir = CreateDir(root);
        if (dir)
            break;
    }
    if (!dir)
        return 20;
    UnLock(dir);
    sprintf(part, "%s/archive.part", root);
    if (!check(start(0), "Loopback-only fixture starts"))
        return 20;
    rc = beam_aminet_fetch_resume(remote, part, 1024, 20, NULL, error, sizeof(error));
    ok &= check(!rc && beam_aminet_partial_load(remote, part, &partial) && partial.offset == 3,
                "Truncated 200 retains checked strong-validator partial");
    rc = beam_aminet_fetch_resume(remote, part, 1024, 20, NULL, error, sizeof(error));
    ok &= check(rc && content("xx-lh5-") && !beam_aminet_partial_load(remote, part, &partial),
                "Matching 206 appends exact remaining bytes and clears sidecar");
    remove(part);
    for (i = 1; i <= 5; i++)
    {
        if (!seed() || !start(i))
            return 20;
        rc = beam_aminet_fetch_resume(remote, part, 1024, 20, NULL, error, sizeof(error));
        if (i == 1 || i == 3)
            ok &= check(rc && content("NEWBODY"),
                        "200 replaces old prefix rather than appending changed/full body");
        else if (i == 5)
            ok &= check(!rc && content("xx-lh") &&
                            beam_aminet_partial_load(remote, part, &partial) && partial.offset == 5,
                        "Truncated 206 saves newly checked partial bytes");
        else
            ok &= check(!rc && !content("xx-lh5-") &&
                            !beam_aminet_partial_load(remote, part, &partial),
                        "Changed validator/416 cannot append or preserve unsafe state");
        remove(part);
        beam_aminet_partial_forget(part);
    }
    if (!start(6))
        return 20;
    {
        char missing[240];
        sprintf(missing, "%s/NoParent/archive.part", root);
        rc = beam_aminet_fetch_resume(remote, missing, 1024, 20, NULL, error, sizeof(error));
        ok &= check(!rc, "Unavailable local output cannot commit a download");
    }
    if (!start(7))
        return 20;
    rc = beam_aminet_fetch_resume(remote, part, 1024, 20, cancelled, error, sizeof(error));
    ok &= check(!rc && beam_aminet_partial_load(remote, part, &partial),
                "Interrupted callback leaves caller-owned checked partial for explicit cleanup");
    remove(part);
    beam_aminet_partial_forget(part);
    printf("Native Aminet resume transport: %s\n", ok ? "PASS" : "FAIL");
    return ok ? 0 : 20;
}
int main(int argc, char **argv)
{
    return beam_run_with_stack(65536UL, qa, argc, argv);
}
