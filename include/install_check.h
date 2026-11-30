#ifndef BEAM_INSTALL_CHECK_H
#define BEAM_INSTALL_CHECK_H
/* Read-only package/target preflight. No directory creation or app shutdown. */
int beam_install_check(const char *package,const char *parent,char *message,unsigned int cap);
#endif
