#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "aminet.h"
static FILE *contents(const char *s)
{ FILE *f=tmpfile();assert(f);assert(fputs(s,f)>=0);rewind(f);return f; }
static void row(FILE *f,int n,const char *package)
{
    fprintf(f,"<tr class=\"lightrow pkg_row\"><td class=\"name_col\"><a href=\"/%s\">package%d</a></td><td><a href=\"/package/util/misc/pkg%d\">A &amp; B &#60;test&#62; &#27; %d</a></td></tr>\n",package,n,n,n);
}
static int cancel_verification(unsigned long done,unsigned long total){(void)done;(void)total;return 0;}
int main(void)
{
    unsigned long rate,remaining;
    beam_aminet_transfer_stats(1000,2000,100,&rate,&remaining);assert(rate==500 && remaining==2);
    beam_aminet_transfer_stats(1000,0,100,&rate,&remaining);assert(rate==500 && remaining==~0UL);
    beam_aminet_transfer_stats(0,1000,10,&rate,&remaining);assert(rate==0 && remaining==~0UL);
    beam_aminet_transfer_stats(2000,2000,100,&rate,&remaining);assert(rate==1000 && remaining==0);
    beam_aminet_transfer_stats(~0UL,~0UL,50,&rate,&remaining);assert(rate==~0UL && remaining==0);

    char out[400],package[100];long length;FILE *f;struct BeamAminetResults r;struct BeamAminetDetails d;int i;
    assert(beam_aminet_percent(0,0)==-1);
    assert(beam_aminet_percent(0,100)==0 && beam_aminet_percent(1,3)==33);
    assert(beam_aminet_percent(2,3)==66 && beam_aminet_percent(3,3)==100);
    assert(beam_aminet_percent(67108863UL,67108864UL)==99);
    assert(beam_aminet_percent(2147483647UL,4294967295UL)==49);
    assert(beam_aminet_percent(4294967295UL,4294967295UL)==100);
    assert(beam_aminet_path_valid("util/wb/Beam68-0.1.lha"));
    assert(beam_aminet_path_valid("mods/pro/a+b_1992.mod"));
    assert(!beam_aminet_path_valid("../wb/package.lha"));
    assert(!beam_aminet_path_valid("util/wb/../evil.lha"));
    assert(!beam_aminet_path_valid("/util/wb/package.lha"));
    assert(!beam_aminet_path_valid("util//package.lha"));
    assert(!beam_aminet_path_valid("util/wb/"));
    assert(!beam_aminet_path_valid("util/wb/package.lha\n"));
    assert(!beam_aminet_path_valid("util/wb/a*\".lha"));
    assert(!beam_aminet_path_valid("util/wb/a%2f..lha"));
    memset(out,'a',sizeof(out));out[sizeof(out)-1]=0;assert(!beam_aminet_path_valid(out));
    assert(beam_aminet_encode_query("demo & game+1992",out,sizeof(out)));
    assert(!strcmp(out,"demo%20%26%20game%2B1992"));
    assert(!beam_aminet_encode_query("a",out,sizeof(out)));
    assert(!beam_aminet_encode_query("ab\r\nInjected",out,sizeof(out)));
    assert(!beam_aminet_encode_query("hello",out,3));
    assert(beam_aminet_readme_path("util/misc/package.tar.gz",out,sizeof(out)));
    assert(!strcmp(out,"/util/misc/package.readme"));
    assert(beam_aminet_readme_path("util/wb/Beam68-0.1.lha",out,sizeof(out)));
    assert(!strcmp(out,"/util/wb/Beam68-0.1.readme"));
    assert(!beam_aminet_readme_path("../wb/evil.lha",out,sizeof(out)));
    beam_aminet_plain(" <b>Hello</b> &amp; &#10;there \033",out,sizeof(out));
    assert(!strcmp(out,"Hello & ?there"));
    f=tmpfile();assert(f);
    fputs("<table>\n<tr><a class=\"sort_link_name\">Name</a></tr>\n",f);
    row(f,0,"util/wb/../../evil.lha");
    for(i=0;i<50;i++) { snprintf(package,sizeof(package),"util/misc/package%d.lha",i);row(f,i,package); }
    fputs("</table>",f);rewind(f);
    assert(beam_aminet_search(f,0,&r));assert(r.count==6 && r.seen==50);
    assert(!strcmp(r.rows[0].path,"util/misc/package0.lha"));
    assert(strstr(r.rows[0].title,"A & B <test> ? 0"));
    rewind(f);assert(beam_aminet_search(f,48,&r));assert(r.count==2 && r.seen==50);
    assert(!strcmp(r.rows[0].path,"util/misc/package48.lha"));fclose(f);
    f=contents("Found 0 matching packages<br>");assert(beam_aminet_search(f,0,&r));assert(!r.count);fclose(f);
    f=contents("<html>Server failure</html>");assert(!beam_aminet_search(f,0,&r));fclose(f);
    f=contents("<tr class=\"pkg_row\"><td class=\"name_col\"><a href=\"/util/misc/x.lha\">x");assert(!beam_aminet_search(f,0,&r));fclose(f);
    f=contents("Short: Test package\nVersion: 1.2\nAuthor: Example\nArchitecture: m68k-amigaos >= 3.0\nRequires: 68020\n\nLong body\n");
    assert(beam_aminet_details(f,&d));assert(!strcmp(d.summary,"Test package"));assert(!strcmp(d.version,"1.2"));assert(!strcmp(d.requires,"68020"));fclose(f);
    f=contents("<html>not a readme</html>\n");assert(!beam_aminet_details(f,&d));fclose(f);
    assert(beam_aminet_http_header("HTTP/1.0 200 OK\r\nContent-Length: 123\r\n\r\n",1000,&length) && length==123);
    assert(beam_aminet_http_header("HTTP/1.1 200 OK\r\nConnection: close\r\n\r\n",1000,&length) && length==-1);
    assert(beam_aminet_http_header("HTTP/1.1 200 OK\r\ncontent-length: 1000\r\nContent-Encoding: identity\r\n\r\n",1000,&length) && length==1000);
    assert(!beam_aminet_http_header("HTTP/1.1 404 Missing\r\n\r\n",1000,&length));
    assert(!beam_aminet_http_header("HTTP/1.1 301 Moved\r\nLocation: http://evil/\r\n\r\n",1000,&length));
    assert(!beam_aminet_http_header("HTTP/1.1 200 OK\r\nContent-Length: 1001\r\n\r\n",1000,&length));
    assert(!beam_aminet_http_header("HTTP/1.1 200 OK\r\nContent-Length: 9999999999999999999\r\n\r\n",1000,&length));
    assert(!beam_aminet_http_header("HTTP/1.1 200 OK\r\nContent-Length: -1\r\n\r\n",1000,&length));
    assert(!beam_aminet_http_header("HTTP/1.1 200 OK\r\nContent-Length: 5abc\r\n\r\n",1000,&length));
    assert(!beam_aminet_http_header("HTTP/1.1 200 OK\r\nContent-Length: 5\r\nContent-Length: 5\r\n\r\n",1000,&length));
    assert(!beam_aminet_http_header("HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n",1000,&length));
    assert(!beam_aminet_http_header("HTTP/1.1 200 OK\r\nContent-Encoding: gzip\r\n\r\n",1000,&length));
    assert(!beam_aminet_http_header("HTTP/1.1 200 OK\r\nContent-Length: 5\r\n",1000,&length));
    assert(beam_aminet_archive_header("util/misc/a.zip",(const unsigned char *)"PK\003\004",4));
    assert(!beam_aminet_archive_header("util/misc/a.zip",(const unsigned char *)"<html>",6));
    assert(beam_aminet_archive_header("util/misc/a.lha",(const unsigned char *)"xx-lh5-",7));
    assert(!beam_aminet_archive_header("util/misc/a.lha",(const unsigned char *)"xx-lh5-",6));
    assert(beam_aminet_archive_header("util/misc/a.tgz",(const unsigned char *)"\037\213\010",3));
    assert(!beam_aminet_archive_header("util/misc/a.run",(const unsigned char *)"xx-lh5-",7));
    {
        struct BeamAminetResponse response;struct BeamAminetPartial partial,loaded;
        const char *good="HTTP/1.1 206 Partial Content\r\nContent-Length: 4\r\nContent-Range: bytes 3-6/7\r\nETag: \"one\"\r\n\r\n";
        const char *part="build/test-aminet-resume.part";
        char changed[512];FILE *file;
        assert(beam_aminet_response_header(good,100,3,7,"\"one\"",&response));
        assert(response.status==206 && response.total==7 && response.length==4);
        assert(!beam_aminet_response_header(good,100,0,7,"\"one\"",&response));
        assert(!beam_aminet_response_header(good,100,2,7,"\"one\"",&response));
        assert(!beam_aminet_response_header(good,100,3,8,"\"one\"",&response));
        assert(!beam_aminet_response_header(good,100,3,7,"\"two\"",&response));
        assert(!beam_aminet_response_header(good,100,3,7,"W/\"one\"",&response));
        assert(!beam_aminet_response_header("HTTP/1.1 416 Range Not Satisfiable\r\nContent-Range: bytes */7\r\n\r\n",100,3,7,"\"one\"",&response));
        assert(beam_aminet_response_header("HTTP/1.0 200 OK\r\nContent-Length: 7\r\nETag: \"two\"\r\n\r\n",100,3,7,"\"one\"",&response) && response.status==200);
        assert(beam_aminet_http_header("HTTP/1.0 200 OK\r\nContent-Length: 7\r\nETag: W/\"one\"\r\n\r\n",100,&length));
        strcpy(changed,good);strstr(changed,"3-6/7")[0]='2';assert(!beam_aminet_response_header(changed,100,3,7,"\"one\"",&response));
        assert(!beam_aminet_response_header("HTTP/1.1 206 Partial Content\r\nContent-Length: 4\r\nContent-Range: bytes 3-6/7\r\nETag: \"one\"\r\nETag: \"one\"\r\n\r\n",100,3,7,"\"one\"",&response));
        assert(!beam_aminet_response_header("HTTP/1.1 206 Partial Content\r\nContent-Length: 4\r\nContent-Range: bytes 3-6/7\r\nContent-Encoding: gzip\r\nETag: \"one\"\r\n\r\n",100,3,7,"\"one\"",&response));
        file=fopen(part,"wb");assert(file);assert(fwrite("xx-",1,3,file)==3);assert(!fclose(file));
        partial.offset=3;partial.total=7;strcpy(partial.etag,"\"one\"");partial.hash=beam_aminet_partial_hash(2166136261UL,(const unsigned char *)"xx-",3);
        assert(beam_aminet_partial_save("/util/wb/a.lha",part,&partial));
        assert(beam_aminet_partial_load("/util/wb/a.lha",part,&loaded) && loaded.offset==3 && loaded.total==7 && loaded.hash==partial.hash);
        {char remote[401];assert(beam_aminet_partial_info(part,remote,sizeof(remote),&loaded) && !strcmp(remote,"/util/wb/a.lha"));
         assert(beam_aminet_partial_load_progress(remote,part,&loaded,cancel_verification)==-1);
         assert(beam_aminet_partial_load(remote,part,&loaded));}
        assert(!beam_aminet_partial_load("/util/wb/b.lha",part,&loaded));
        file=fopen(part,"ab");assert(file);fputc('a',file);fclose(file);
        assert(!beam_aminet_partial_load("/util/wb/a.lha",part,&loaded));
        file=fopen(part,"wb");assert(file);fputs("bad",file);fclose(file);
        assert(!beam_aminet_partial_load("/util/wb/a.lha",part,&loaded));
        partial.offset=7;assert(!beam_aminet_partial_save("/util/wb/a.lha",part,&partial));partial.offset=3;
        strcpy(partial.etag,"W/\"one\"");assert(!beam_aminet_partial_save("/util/wb/a.lha",part,&partial));
        strcpy(partial.etag,"\"one\"\r\nInjected: x");assert(!beam_aminet_partial_save("/util/wb/a.lha",part,&partial));
        beam_aminet_partial_forget(part);remove(part);
        assert(!beam_aminet_partial_load("/util/wb/a.lha",part,&loaded));
    }
    puts("Aminet paths, URL encoding, bounded HTML/readme parsing, paging and HTTP headers: PASS");return 0;
}
