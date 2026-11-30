/* Loopback-only HTTP fixture. Never contacts an external service. */
#include "stack_guard.h"
#include <exec/types.h>
#include <proto/bsdsocket.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
struct Library *SocketBase;
static int send_all(int fd, const char *text)
{
    int n;
    size_t left = strlen(text);
    while (left)
    {
        n = send(fd, (char *)text, left, 0);
        if (n <= 0)
            return 0;
        text += n;
        left -= (size_t)n;
    }
    return 1;
}
static int fixture(int argc, char **argv)
{
    int listener = -1, fd = -1, scenario, i, ok = 0;
    struct sockaddr_in address;
    socklen_t size = sizeof(address);
    FILE *file = NULL, *log = NULL;
    char request[2048];
    if (argc != 4)
        return 20;
    scenario = atoi(argv[1]);
    SocketBase = OpenLibrary("bsdsocket.library", 4);
    if (!SocketBase)
        return 20;
    listener = socket(AF_INET, SOCK_STREAM, 0);
    if (listener < 0)
        goto finish;
    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = inet_addr("127.0.0.1");
    if (bind(listener, (struct sockaddr *)&address, sizeof(address)) < 0 ||
        listen(listener, 1) < 0 || getsockname(listener, (struct sockaddr *)&address, &size) < 0)
        goto finish;
    log = fopen(argv[3], "w");
    file = fopen(argv[2], "w");
    if (!log || !file)
        goto finish;
    fprintf(file, "%u\n", (unsigned int)ntohs(address.sin_port));
    fclose(file);
    file = NULL;
    for (i = 0; i < (scenario == 0 ? 2 : 1); i++)
    {
        fd_set descriptors;
        struct timeval timeout;
        int used = 0, n, range;
        FD_ZERO(&descriptors);
        FD_SET(listener, &descriptors);
        timeout.tv_secs = 20;
        timeout.tv_micro = 0;
        if (WaitSelect(listener + 1, &descriptors, NULL, NULL, &timeout, NULL) <= 0)
            goto finish;
        fd = accept(listener, NULL, NULL);
        if (fd < 0)
            goto finish;
        do
        {
            n = recv(fd, request + used, sizeof(request) - 1 - used, 0);
            if (n <= 0)
                goto finish;
            used += n;
            request[used] = 0;
        } while (!strstr(request, "\r\n\r\n") && used < (int)sizeof(request) - 1);
        fprintf(log, "REQUEST %d\n%s\n", i + 1, request);
        fflush(log);
        range = strstr(request, "Range: bytes=3-\r\n") && strstr(request, "If-Range: \"one\"\r\n");
        if (!strstr(request, "GET /util/wb/Fixture.lha HTTP/1.") ||
            !strstr(request, "Host: m68k.aminet.net\r\n"))
            goto finish;
        if ((scenario == 0 && i == 1) || (scenario >= 1 && scenario <= 5))
        {
            if (!range)
                goto finish;
        }
        else if (strstr(request, "\r\nRange:"))
            goto finish;
        if ((scenario == 0 && i == 0) || scenario == 7)
        {
            if (!send_all(fd, "HTTP/1.0 200 OK\r\nContent-Length: 7\r\nETag: \"one\"\r\n\r\nxx-"))
                goto finish;
        }
        else if (scenario == 1 || scenario == 3 || scenario == 6)
        {
            if (!send_all(fd,
                          "HTTP/1.0 200 OK\r\nContent-Length: 7\r\nETag: \"two\"\r\n\r\nNEWBODY"))
                goto finish;
        }
        else if (scenario == 2)
        {
            if (!send_all(fd, "HTTP/1.1 206 Partial Content\r\nContent-Length: 4\r\nContent-Range: "
                              "bytes 3-6/7\r\nETag: \"two\"\r\n\r\nlh5-"))
                goto finish;
        }
        else if (scenario == 4)
        {
            if (!send_all(fd, "HTTP/1.1 416 Range Not Satisfiable\r\nContent-Range: bytes "
                              "*/7\r\nContent-Length: 0\r\n\r\n"))
                goto finish;
        }
        else
        {
            if (!send_all(fd, scenario == 5
                                  ? "HTTP/1.1 206 Partial Content\r\nContent-Length: "
                                    "4\r\nContent-Range: bytes 3-6/7\r\nETag: \"one\"\r\n\r\nlh"
                                  : "HTTP/1.1 206 Partial Content\r\nContent-Length: "
                                    "4\r\nContent-Range: bytes 3-6/7\r\nETag: \"one\"\r\n\r\nlh5-"))
                goto finish;
        }
        CloseSocket(fd);
        fd = -1;
    }
    fputs("PASS: loopback fixture requests verified\n", log);
    ok = 1;
finish:
    if (file)
        fclose(file);
    if (log)
        fclose(log);
    if (fd >= 0)
        CloseSocket(fd);
    if (listener >= 0)
        CloseSocket(listener);
    CloseLibrary(SocketBase);
    SocketBase = NULL;
    return ok ? 0 : 20;
}
int main(int argc, char **argv)
{
    return beam_run_with_stack(32768UL, fixture, argc, argv);
}
