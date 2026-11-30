#define ROOT "RAM:Beam68UpdateJournalQA"
#define SOURCE "RAM:Beam68UpdateJournalSourceQA"
#define main portable_update_qa
#include "../test_install_update.c"
#undef main
#include "stack_guard.h"
static int qa(int argc,char **argv){if(argc!=2 || strcmp(argv[1],"DISPOSABLE-QA"))return 20;return portable_update_qa();}
int main(int argc,char **argv){return beam_run_with_stack(65536UL,qa,argc,argv);}
