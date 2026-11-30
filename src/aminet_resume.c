/* Private staging records. No network request is initiated by loading one. */
#include "aminet.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define PART_LIMIT 67108864UL
int beam_aminet_strong_etag(const char *tag)
{
    size_t i, n;
    if (!tag || (n = strlen(tag)) < 2 || n >= BEAM_AMINET_ETAG || tag[0] != '"' ||
        tag[n - 1] != '"')
        return 0;
    for (i = 1; i < n - 1; i++)
        if ((unsigned char)tag[i] < 33 || (unsigned char)tag[i] > 126 || tag[i] == '"')
            return 0;
    return 1;
}
unsigned long beam_aminet_partial_hash(unsigned long hash, const unsigned char *bytes,
                                       unsigned int count)
{
    while (count--)
        hash = ((hash ^ *bytes++) * 16777619UL) & 0xffffffffUL;
    return hash;
}
static int state_path(const char *part, char *out, unsigned int cap)
{
    size_t n;
    if (!part || (n = strlen(part)) + 8 >= cap)
        return 0;
    memcpy(out, part, n);
    strcpy(out + n, ".resume");
    return 1;
}
static int line(FILE *file, char *out, unsigned int cap)
{
    size_t n;
    if (!fgets(out, (int)cap, file))
        return 0;
    n = strlen(out);
    if (!n || out[n - 1] != '\n')
        return 0;
    out[n - 1] = 0;
    return !strchr(out, '\r');
}
static int number(const char **text, unsigned long *value, int base, char separator,
                  unsigned long limit)
{
    char *end;
    unsigned long n;
    if (!**text || **text == '-' || **text == '+' || **text == ' ')
        return 0;
    errno = 0;
    n = strtoul(*text, &end, base);
    if (errno || end == *text || n > limit || *end != separator)
        return 0;
    *value = n;
    *text = end + (separator ? 1 : 0);
    return 1;
}
int beam_aminet_partial_info(const char *part,char *remote,unsigned int cap,struct BeamAminetPartial *state)
{
    char metadata[260],text[512],path[401],etag[BEAM_AMINET_ETAG];const char *p;
    FILE *file;unsigned long offset=0,total=0,hash=0;int ok;
    if(!remote || !cap || !state || !state_path(part,metadata,sizeof(metadata)))return 0;
    file=fopen(metadata,"rb");if(!file)return 0;
    ok=line(file,text,sizeof(text)) && !strcmp(text,"Beam68-Aminet-partial-1") &&
       line(file,text,sizeof(text)) && !strcmp(text,"m68k.aminet.net") &&
       line(file,path,sizeof(path)) && path[0]=='/' && beam_aminet_path_valid(path+1) &&
       line(file,etag,sizeof(etag)) && beam_aminet_strong_etag(etag) && line(file,text,sizeof(text));
    if(ok){p=text;ok=number(&p,&offset,10,' ',PART_LIMIT) && number(&p,&total,10,' ',PART_LIMIT) &&
        number(&p,&hash,16,0,0xffffffffUL) && offset>0 && offset<total && fgetc(file)==EOF && !ferror(file);}
    if(fclose(file))ok=0;
    if(!ok || strlen(path)>=cap)return 0;
    strcpy(remote,path);state->offset=offset;state->total=total;state->hash=hash;strcpy(state->etag,etag);return 1;
}
int beam_aminet_partial_load_progress(const char *remote,const char *part,struct BeamAminetPartial *state,
                                    int (*progress)(unsigned long,unsigned long))
{
    char stored[401];unsigned char bytes[4096];struct BeamAminetPartial candidate;
    unsigned long actual=2166136261UL,count=0;FILE *file;size_t n;int ok=1;
    if(!remote || !state || !beam_aminet_partial_info(part,stored,sizeof(stored),&candidate) || strcmp(remote,stored))return 0;
    if(progress && !progress(0,candidate.offset))return -1;
    file=fopen(part,"rb");if(!file)return 0;
    while((n=fread(bytes,1,sizeof(bytes),file))){
        if(n>candidate.offset-count){ok=0;break;}
        actual=beam_aminet_partial_hash(actual,bytes,(unsigned int)n);count+=(unsigned long)n;
        if(progress && !progress(count,candidate.offset)){ok=-1;break;}
    }
    if(ferror(file) || (ok>0 && (count!=candidate.offset || actual!=candidate.hash)))ok=0;
    if(fclose(file))ok=0;
    if(ok>0)*state=candidate;
    return ok;
}
int beam_aminet_partial_load(const char *remote,const char *part,struct BeamAminetPartial *state)
{return beam_aminet_partial_load_progress(remote,part,state,NULL)==1;}
void beam_aminet_partial_forget(const char *part)
{char metadata[260];if(state_path(part,metadata,sizeof(metadata)))remove(metadata);}
int beam_aminet_partial_save(const char *remote, const char *part,
                             const struct BeamAminetPartial *state)
{
    char metadata[260];
    FILE *file;
    int ok;
    if (!remote || strlen(remote) > 400 || strchr(remote, '\r') || strchr(remote, '\n') || !state ||
        !state->offset || state->offset >= state->total || state->total > PART_LIMIT ||
        !beam_aminet_strong_etag(state->etag) || !state_path(part, metadata, sizeof(metadata)))
        return 0;
    file = fopen(metadata, "wb");
    if (!file)
        return 0;
    ok = fprintf(file, "Beam68-Aminet-partial-1\nm68k.aminet.net\n%s\n%s\n%lu %lu %08lx\n", remote,
                 state->etag, state->offset, state->total, state->hash) > 0;
    if (fclose(file))
        ok = 0;
    if (!ok)
        remove(metadata);
    return ok;
}
