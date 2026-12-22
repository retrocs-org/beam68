#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "browser_command.h"
#include "wikipedia_status.h"
int main(void)
{
    static const char *ports[]={"NETSURF","netsurf.1","NETSURF.12"};unsigned int i;char out[300],small[8];
    const char *custom="VISIT \"%u\"",*active="OPEN \"%u\" NEWTAB ACTIVE";
    for(i=0;i<sizeof(ports)/sizeof(ports[0]);i++)assert(!strcmp(beam_browser_template(ports[i],"OPEN %u NEW"),"OPEN \"%u\" NEWTAB"));
    assert(beam_browser_template("NETSURF",active)==active);
    assert(!strcmp(beam_browser_template("IBROWSE",custom),"NEWBROWSER \"%u\""));
    assert(!strcmp(beam_browser_template("ibrowse.2",custom),"NEWBROWSER \"%u\""));
    assert(!strcmp(beam_browser_template("AMELINIUM.1",custom),"NEWTAB \"%u\""));
    assert(!strcmp(beam_browser_template("TACHYON",custom),"NEWTAB \"%u\""));
    assert(beam_browser_template("NETSURF.OTHER",custom)==custom);
    assert(beam_browser_template("NETSURF.",custom)==custom);
    assert(beam_browser_template("NETSURF_PROXY",custom)==custom);
    assert(beam_browser_template("UNKNOWN",custom)==custom);
    assert(beam_browser_expand(beam_browser_template("IBROWSE",custom),"https://en.wikipedia.org/?curid=1980",out,sizeof(out)));
    assert(!strcmp(out,"NEWBROWSER \"https://en.wikipedia.org/?curid=1980\""));
    assert(beam_browser_expand("OPEN %u %p %%","https://example.test/",out,sizeof(out)));
    assert(!strcmp(out,"OPEN https://example.test/ Workbench %"));
    assert(!beam_browser_expand("OPEN %x","https://example.test/",out,sizeof(out)));
    assert(!beam_browser_expand("OPEN %","https://example.test/",out,sizeof(out)));
    assert(!beam_browser_expand("OPEN %u","https://example.test/",small,sizeof(small)));
    assert(!beam_browser_expand("","x",out,sizeof(out)));
    assert(!beam_browser_expand(NULL,"x",out,sizeof(out)));
    assert(beam_browser_opener("OpenURL \"{url}\"",out,sizeof(out)) && !strcmp(out,"C:OpenURL"));
    assert(beam_browser_opener("\"Work:Tools/OpenURL\" \"{url}\" NEWWIN",out,sizeof(out)) && !strcmp(out,"Work:Tools/OpenURL"));
    assert(!beam_browser_opener("OpenURL {url}",out,sizeof(out)));
    assert(!beam_browser_opener("OpenURL \"{url}\" SHOW",out,sizeof(out)));
    assert(!beam_browser_opener("OtherTool \"{url}\"",out,sizeof(out)));
    assert(!beam_browser_opener("OpenURL \"{url}\"",small,sizeof(small)));
    assert(beam_wiki_fetch_error(6)==BEAM_WIKI_DNS);
    assert(beam_wiki_fetch_error(7)==BEAM_WIKI_CONNECT);
    assert(beam_wiki_fetch_error(28)==BEAM_WIKI_TIMEOUT);
    assert(beam_wiki_fetch_error(35)==BEAM_WIKI_TLS);
    assert(beam_wiki_fetch_error(60)==BEAM_WIKI_CERT && beam_wiki_fetch_error(77)==BEAM_WIKI_CERT);
    assert(beam_wiki_fetch_error(22)==BEAM_WIKI_HTTP);
    assert(beam_wiki_fetch_error(23)==BEAM_WIKI_WRITE);
    assert(beam_wiki_fetch_error(27)==BEAM_WIKI_MEMORY);
    assert(beam_wiki_fetch_error(63)==BEAM_WIKI_SIZE);
    assert(beam_wiki_fetch_error(1)==BEAM_WIKI_TOOL);
    assert(beam_wiki_fetch_error(999)==BEAM_WIKI_NETWORK);
    puts("Browser new-tab templates, numbered ports, custom profiles and bounds: PASS");return 0;
}
