/* Local-only pages for optional real browser interoperability checks. */
#include <exec/types.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/bsdsocket.h>
#include <stdio.h>
#include <string.h>
#include "stack_guard.h"
struct Library *SocketBase;
static int serve(int argc,char **argv)
{
    int listener=-1,client=-1,n,i,ok=0;struct sockaddr_in a;socklen_t size=sizeof(a);
    FILE *f,*log;char request[2048],response[1024],body[512];(void)argc;(void)argv;
    SocketBase=OpenLibrary("bsdsocket.library",4);if(!SocketBase)return 20;
    listener=socket(AF_INET,SOCK_STREAM,0);if(listener<0)goto done;
    memset(&a,0,sizeof(a));a.sin_family=AF_INET;a.sin_addr.s_addr=inet_addr("127.0.0.1");
    if(bind(listener,(struct sockaddr *)&a,sizeof(a))<0 || listen(listener,8)<0 || getsockname(listener,(struct sockaddr *)&a,&size)<0)goto done;
    f=fopen("T:beam-browser-port","w");if(!f)goto done;fprintf(f,"%u",(unsigned int)ntohs(a.sin_port));fclose(f);
    log=fopen("AutoRun:browser-http.log","w");if(!log)goto done;
    for(i=0;i<100;i++){
        fd_set readfds;struct timeval timeout;BPTR stop;
        stop=Lock((STRPTR)"T:beam-browser-stop",ACCESS_READ);if(stop){UnLock(stop);break;}
        FD_ZERO(&readfds);FD_SET(listener,&readfds);timeout.tv_secs=2;timeout.tv_micro=0;
        if(WaitSelect(listener+1,&readfds,NULL,NULL,&timeout,NULL)<=0)continue;
        client=accept(listener,NULL,NULL);if(client<0)break;
        n=recv(client,request,sizeof(request)-1,0);if(n<=0){CloseSocket(client);client=-1;continue;}request[n]=0;
        fprintf(log,"%.180s\n",request);fflush(log);
        snprintf(body,sizeof(body),"<html><head><title>Beam68 %s fixture</title></head><body><h1>Beam68 %s fixture</h1></body></html>",strstr(request,"/second.html")?"second":"first",strstr(request,"/second.html")?"second":"first");
        snprintf(response,sizeof(response),"HTTP/1.0 200 OK\r\nContent-Type: text/html; charset=ISO-8859-1\r\nContent-Length: %lu\r\nConnection: close\r\n\r\n%s",(unsigned long)strlen(body),body);
        {int used=0,length=(int)strlen(response);while(used<length){n=send(client,response+used,length-used,0);if(n<=0)break;used+=n;}}
        CloseSocket(client);client=-1;
    }
    fclose(log);ok=1;
done:
    if(client>=0)CloseSocket(client);
    if(listener>=0)CloseSocket(listener);
    CloseLibrary(SocketBase);return ok?0:20;
}
int main(int argc,char **argv){return beam_run_with_stack(32768UL,serve,argc,argv);}
