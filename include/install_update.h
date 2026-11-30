#ifndef BEAM_INSTALL_UPDATE_H
#define BEAM_INSTALL_UPDATE_H
/* A bounded file-replacement journal. Returns 1 on success; never runs code.
   Recovery is explicit and preserves conflicting files under a new name. */
int beam_update_pending(const char *root);
int beam_update_begin(const char *root);
int beam_update_watch(const char *root,const char *target);
int beam_update_file(const char *root,const char *source,const char *target);
int beam_update_recover(const char *root);
int beam_update_commit(const char *root);
#ifdef BEAM_UPDATE_TEST
extern int beam_update_fail_at;
#endif
#endif
