#ifndef BEAM68_AMINET_H
#define BEAM68_AMINET_H
#include <stdio.h>
#define BEAM_AMINET_ETAG 128
struct BeamAminetPartial { unsigned long offset,total,hash;char etag[BEAM_AMINET_ETAG]; };
struct BeamAminetResponse { int status;long length;unsigned long total;char etag[BEAM_AMINET_ETAG]; };
int beam_aminet_strong_etag(const char *tag);
unsigned long beam_aminet_partial_hash(unsigned long hash,const unsigned char *bytes,unsigned int count);
/* info reads only bounded metadata; it does not certify the partial bytes. */
int beam_aminet_partial_info(const char *part,char *remote,unsigned int cap,struct BeamAminetPartial *state);
/* 1 checked, 0 invalid, -1 cancelled; never modifies retained files. */
int beam_aminet_partial_load_progress(const char *remote,const char *part,struct BeamAminetPartial *state,
                                    int (*progress)(unsigned long,unsigned long));
int beam_aminet_partial_load(const char *remote,const char *part,struct BeamAminetPartial *state);
int beam_aminet_partial_save(const char *remote,const char *part,const struct BeamAminetPartial *state);
void beam_aminet_partial_forget(const char *part);
int beam_aminet_response_header(const char *header,unsigned long limit,unsigned long offset,
    unsigned long expected_total,const char *expected_tag,struct BeamAminetResponse *response);
#define BEAM_AMINET_PATH 97
#define BEAM_AMINET_QUERY 81
#define BEAM_AMINET_ROWS 6
struct BeamAminetPackage { char path[BEAM_AMINET_PATH]; char title[121]; };
struct BeamAminetResults { struct BeamAminetPackage rows[BEAM_AMINET_ROWS]; int count,seen; };
struct BeamAminetDetails { char summary[121],version[81],author[121],architecture[121],requires[121]; };
int beam_aminet_archive_header(const char *package,const unsigned char *data,unsigned int size);
int beam_aminet_path_valid(const char *path);
int beam_aminet_encode_query(const char *query,char *out,unsigned int cap);
int beam_aminet_readme_path(const char *package,char *out,unsigned int cap);
int beam_aminet_search(FILE *file,int skip,struct BeamAminetResults *results);
int beam_aminet_details(FILE *file,struct BeamAminetDetails *details);
void beam_aminet_plain(const char *text,char *out,unsigned int cap);
/* Validate a complete HTTP header. -1 means no content length. */
int beam_aminet_http_header(const char *header,unsigned long limit,long *length);
/* Overflow-safe percentage; -1 when total is unknown. */
int beam_aminet_percent(unsigned long bytes,unsigned long total);
/* Average transfer rate/ETA; ticks are monotonic elapsed 1/50 seconds. */
void beam_aminet_transfer_stats(unsigned long bytes,unsigned long total,unsigned long ticks,
                              unsigned long *rate,unsigned long *remaining);
#endif
