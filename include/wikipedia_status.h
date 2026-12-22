#ifndef BEAM_WIKIPEDIA_STATUS_H
#define BEAM_WIKIPEDIA_STATUS_H
/* Stable categories for curl's documented exit codes; no raw response text. */
enum BeamWikiFetchError { BEAM_WIKI_NETWORK,BEAM_WIKI_DNS,BEAM_WIKI_CONNECT,BEAM_WIKI_TIMEOUT,
    BEAM_WIKI_TLS,BEAM_WIKI_CERT,BEAM_WIKI_HTTP,BEAM_WIKI_WRITE,BEAM_WIKI_MEMORY,BEAM_WIKI_SIZE,BEAM_WIKI_TOOL };
int beam_wiki_fetch_error(long result);
#endif
