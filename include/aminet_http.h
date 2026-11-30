#ifndef BEAM68_AMINET_HTTP_H
#define BEAM68_AMINET_HTTP_H
/* progress(bytes,total) returns zero to cancel; total=0 means not yet known. HTTP/1.0, identity body, fixed Aminet host. */
int beam_aminet_fetch(const char *path,const char *destination,unsigned long limit,
                      unsigned long seconds,int require_length,int (*progress)(unsigned long,unsigned long),
                      char *error,unsigned int error_cap);
/* Keeps trustworthy private .resume state after interruption; 200 restarts,
 * only a matching strong-validator 206 appends. Callers own staging cleanup. */
int beam_aminet_fetch_resume(const char *path,const char *destination,unsigned long limit,
                      unsigned long seconds,int (*progress)(unsigned long,unsigned long),
                      char *error,unsigned int error_cap);
int beam_aminet_fetch_resume_checked(const char *path,const char *destination,unsigned long limit,
    unsigned long seconds,int (*progress)(unsigned long,unsigned long),
    int (*verify)(unsigned long,unsigned long),char *error,unsigned int cap);
#endif
