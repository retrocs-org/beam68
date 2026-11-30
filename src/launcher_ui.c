#include <string.h>
#include "launcher_ui.h"

/* Returns 1 if text OR cursor changes; 0 for ignored/invalid operations.
 * The buffer always remains NUL-terminated and no heap work is required. */
int beam_query_edit(char *text, unsigned int capacity, int *cursor,
                    int operation, char value)
{
    unsigned int n,at;
    if (!text || !cursor || capacity<2) return 0;
    n=(unsigned int)strlen(text);
    if (n>=capacity) return 0;
    if (*cursor<0) *cursor=0;
    if ((unsigned int)*cursor>n) *cursor=(int)n;
    at=(unsigned int)*cursor;
    switch (operation) {
    case BEAM_EDIT_INSERT:
        if ((unsigned char)value<32 || (unsigned char)value>126 || n+1>=capacity)
            return 0;
        memmove(text+at+1,text+at,(size_t)(n-at+1));
        text[at]=value;
        ++*cursor;
        return 1;
    case BEAM_EDIT_BACKSPACE:
        if (!at) return 0;
        memmove(text+at-1,text+at,(size_t)(n-at+1));
        --*cursor;
        return 1;
    case BEAM_EDIT_DELETE:
        if (at>=n) return 0;
        memmove(text+at,text+at+1,(size_t)(n-at));
        return 1;
    case BEAM_EDIT_LEFT:
        if (!at) return 0;
        --*cursor; return 1;
    case BEAM_EDIT_RIGHT:
        if (at>=n) return 0;
        ++*cursor; return 1;
    case BEAM_EDIT_HOME:
        if (!at) return 0;
        *cursor=0; return 1;
    case BEAM_EDIT_END:
        if (at==n) return 0;
        *cursor=(int)n; return 1;
    case BEAM_EDIT_CLEAR:
        if (!n) return 0;
        text[0]=0; *cursor=0; return 1;
    default: return 0;
    }
}

/* Navigation has no heap state and works with the bounded search list.
 * direction < 0 moves up, > 0 moves down. Ctrl takes priority over Shift.
 * Single-row movement wraps; deliberate page and edge jumps remain bounded. */
int beam_result_navigate(int current, int total, int direction,
                         int shift, int control, int page_size)
{
    int step;
    if (total<=0) return -1;
    if (current<0) current=0;
    if (current>=total) current=total-1;
    if (!direction) return current;
    if (control) return direction<0 ? 0 : total-1;
    step=(shift && page_size>1) ? page_size : 1;
    if (!shift) {
        if (direction<0) return current==0?total-1:current-1;
        return current==total-1?0:current+1;
    }
    if (direction<0) return current<step ? 0 : current-step;
    return total-1-current<step ? total-1 : current+step;
}

/* Number of complete rows left between input line and status bar. */
int beam_result_rows(int row_top, int lineheight, int usable_bottom,
                     int maximum)
{
    int rows;
    if (lineheight<=0 || maximum<=0 || usable_bottom<=row_top) return 0;
    rows=(usable_bottom-row_top)/lineheight;
    return rows<maximum?rows:maximum;
}
int beam_result_scroll(int selected, int first, int row_count, int total)
{
    if (row_count<=0 || total<=0) return 0;
    if (selected<0) selected=0;
    if (selected>=total) selected=total-1;
    if (first>selected) first=selected;
    if (selected>=first+row_count) first=selected-row_count+1;
    if (first>total-row_count) first=total-row_count;
    return first<0?0:first;
}

/* Hit testing shares the same geometry as the drawing loop. A click in
 * the input field, below the visible rows, or in the status bar is ignored. */
int beam_hit_result(int y, int row_top, int lineheight,
                    int usable_bottom, int result_count)
{
    int index;
    if (lineheight<=0 || y<row_top-2 || y>=usable_bottom) return -1;
    index=(y-(row_top-2))/lineheight;
    if (index<0 || index>=result_count) return -1;
    if (row_top+index*lineheight+lineheight>usable_bottom) return -1;
    return index;
}

unsigned int beam_text_line(const char *text,unsigned int fit,unsigned int *next)
{
    unsigned int n=0,end;
    if (next) *next=0;
    if (!text || !fit) return 0;
    while (n<fit && text[n] && text[n]!='\n') ++n;
    end=n;
    if (n==fit && text[n] && text[n]!=' ' && text[n]!='\n') {
        unsigned int word=n;
        while (word && text[word-1]!=' ') --word;
        if (word) end=n=word;
    }
    while (end && text[end-1]==' ') --end;
    while (text[n]==' ' || text[n]=='\n') ++n;
    if (next) *next=n;
    return end;
}

int beam_input_flush_search(int kind,unsigned int code,int shift)
{
    if (kind==BEAM_INPUT_TEXT)
        return code==13 || code==10 || code==27 || code==9 ||
               (code==127 && shift);
    if (kind!=BEAM_INPUT_RAW) return 1;
    if (code&0x80) return 0;
    /* Intuition raw codes: navigation, Tab, Escape, function keys, Help,
       page/home/end and wheel. Other raw events do not consume results. */
    return code==0x42 || code==0x45 ||
           (code>=0x4c && code<=0x57) || code==0x5f ||
           code==0x48 || code==0x49 || code==0x70 || code==0x71 ||
           code==0x7a || code==0x7b;
}

void beam_latency_record(struct BeamLatency *metric,unsigned long micros)
{
    metric->last=micros;
    if (micros>metric->maximum) metric->maximum=micros;
    if (metric->samples<~0UL) ++metric->samples;
}

unsigned long beam_elapsed_us(unsigned long start_seconds,unsigned long start_micros,
                              unsigned long end_seconds,unsigned long end_micros)
{
    unsigned long seconds,micros,maximum=~0UL;
    if (end_seconds<start_seconds ||
        (end_seconds==start_seconds && end_micros<start_micros)) return 0;
    seconds=end_seconds-start_seconds;
    if (end_micros<start_micros) {
        --seconds;micros=1000000UL-start_micros+end_micros;
    } else micros=end_micros-start_micros;
    if (seconds>maximum/1000000UL) return maximum;
    seconds*=1000000UL;
    if (micros>maximum-seconds) return maximum;
    return seconds+micros;
}

unsigned long beam_elapsed_ms(unsigned long start_seconds,unsigned long start_micros,
                              unsigned long end_seconds,unsigned long end_micros)
{
    unsigned long seconds,micros,maximum=~0UL;
    if (end_seconds<start_seconds ||
        (end_seconds==start_seconds && end_micros<start_micros)) return 0;
    seconds=end_seconds-start_seconds;
    if (end_micros<start_micros) {
        --seconds;micros=1000000UL-start_micros+end_micros;
    } else micros=end_micros-start_micros;
    if (seconds>maximum/1000UL) return maximum;
    seconds*=1000UL;micros/=1000UL;
    if (micros>maximum-seconds) return maximum;
    return seconds+micros;
}

int beam_inline_complete(const char *typed,const char *name,char *out,unsigned int capacity)
{
    unsigned int n,i,a,b;
    if(!typed || !name || !out || !capacity)return 0;
    a=(unsigned int)strlen(typed);b=(unsigned int)strlen(name);
    if(!a || a>=b || b>=capacity)return 0;
    for(i=0;i<a;i++){
        int x=(unsigned char)typed[i],y=(unsigned char)name[i];
        if(x>='A' && x<='Z')x+=32;
        if(y>='A' && y<='Z')y+=32;
        if(x!=y)return 0;
    }
    for(n=0;n<b;n++)if((unsigned char)name[n]<32 || (unsigned char)name[n]>126)return 0;
    memmove(out,typed,a);memmove(out+a,name+a,b-a+1);return 1;
}

static int settings_lower(int ch){return (ch>='A' && ch<='Z') || (ch>=192 && ch<=222 && ch!=215)?ch+32:ch;}
static int settings_word(const char *text,const char *word,unsigned int length)
{
    unsigned int i;
    if(!text)return 0;
    for(;*text;text++) {
        for(i=0;i<length && text[i];i++)if(settings_lower((unsigned char)text[i])!=settings_lower((unsigned char)word[i]))break;
        if(i==length)return 1;
    }
    return 0;
}
int beam_settings_match(const char *query,const char *label,const char *keywords)
{
    const char *word;
    if(!query || !label)return 0;
    while(*query) {
        while(*query==' ' || *query=='\t')query++;
        word=query;while(*query && *query!=' ' && *query!='\t')query++;
        if(query>word && !settings_word(label,word,(unsigned int)(query-word)) &&
           !settings_word(keywords,word,(unsigned int)(query-word)))return 0;
    }
    return 1;
}
