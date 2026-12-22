#include "wikipedia_status.h"
int beam_wiki_fetch_error(long result)
{
    switch(result){
    case 5:case 6:return BEAM_WIKI_DNS;
    case 7:return BEAM_WIKI_CONNECT;
    case 28:return BEAM_WIKI_TIMEOUT;
    case 35:case 59:case 64:case 66:case 80:return BEAM_WIKI_TLS;
    case 51:case 58:case 60:case 77:case 82:case 83:case 90:case 91:return BEAM_WIKI_CERT;
    case 22:return BEAM_WIKI_HTTP;
    case 23:case 26:return BEAM_WIKI_WRITE;
    case 27:return BEAM_WIKI_MEMORY;
    case 63:return BEAM_WIKI_SIZE;
    case 1:case 2:case 3:case 4:case 48:return BEAM_WIKI_TOOL;
    default:return BEAM_WIKI_NETWORK;
    }
}
