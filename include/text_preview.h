#ifndef BEAM_TEXT_PREVIEW_H
#define BEAM_TEXT_PREVIEW_H
#define BEAM_TEXT_PREVIEW_BYTES 4096
int beam_text_preview_supported(const char *path);
/* 1 complete, 2 bounded prefix, 0 read/argument failure, -1 non-text.
   No command execution or Guide directive processing. Caller owns UI. */
int beam_text_preview_read(const char *path,char *out,unsigned int cap);
#endif
