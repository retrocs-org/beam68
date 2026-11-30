#include "text_preview.h"
#include <stdio.h>
#include <string.h>
static int same(const char *a,const char *b)
{while(*a && *b){int c=(unsigned char)*a++,d=(unsigned char)*b++;if(c>='A' && c<='Z')c+=32;if(d>='A' && d<='Z')d+=32;if(c!=d)return 0;}return !*a && !*b;}
int beam_text_preview_supported(const char *path)
{
    const char *p,*base,*dot=NULL;if(!path)return 0;base=path;
    for(p=path;*p;p++){if(*p==':' || *p=='/'){base=p+1;dot=NULL;}else if(*p=='.')dot=p;}
    return (dot && (same(dot,".txt") || same(dot,".readme") || same(dot,".guide"))) || same(base,"readme");
}
int beam_text_preview_read(const char *path,char *out,unsigned int cap)
{
    unsigned char input[BEAM_TEXT_PREVIEW_BYTES];size_t n,i,used=0;FILE *f;int more,guide,at_start=1;
    if(!out || cap<2 || !beam_text_preview_supported(path))return 0;
    out[0]=0;f=fopen(path,"rb");if(!f)return 0;
    n=fread(input,1,sizeof(input),f);more=n==sizeof(input);if(ferror(f)){fclose(f);return 0;}if(fclose(f))return 0;
    for(i=0;i<n;i++)if(input[i]<32 && input[i]!='\r' && input[i]!='\n' && input[i]!='\t')return -1;
    guide=strrchr(path,'.') && same(strrchr(path,'.'),".guide");
    for(i=0;i<n && used+1<cap;i++){
        unsigned char c=input[i];
        if(guide && at_start && c=='@'){while(i<n && input[i]!='\n')i++;if(i==n)break;c='\n';}
        if(guide && c=='@' && i+1<n && input[i+1]=='{'){i+=2;while(i<n && input[i]!='}')i++;continue;}
        if(c=='\r')continue;
        if(c=='\t')c=' ';
        out[used++]=(char)c;at_start=c=='\n';
    }
    out[used]=0;return more || i<n?2:1;
}
