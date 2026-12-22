#ifndef BEAM_BROWSER_COMMAND_H
#define BEAM_BROWSER_COMMAND_H
const char *beam_browser_template(const char *port,const char *configured);
int beam_browser_expand(const char *pattern,const char *url,char *out,unsigned int cap);
int beam_browser_is_openurl(const char *tool);
int beam_browser_opener(const char *text,char *tool,unsigned int cap);
#endif
