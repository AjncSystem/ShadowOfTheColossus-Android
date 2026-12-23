/* "Exit game" (runtime_savedata_quiesce): it waits for a save mounted for writing, the save and its
 * backup are complete when it returns, a save that never ends is not cut, and no save starts after
 * it. bash tools/test_trophy.sh runs it. */
#include "../app/src/main/cpp/runtime/runtime_savedata.c"
#include <assert.h>

static char user_dir[512];
const char *runtime_file_user_dir(void) { return user_dir; }
int runtime_file_mount(const char *guest, const char *host) { (void)guest; (void)host; return 0; }
void runtime_file_unmount(const char *guest) { (void)guest; }
uintptr_t runtime_lookup(const RuntimeExport *t, size_t n, const char *nid) { (void)t; (void)n; (void)nid; return 0; }

static MountResult mounted;
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC,&t); return t.tv_sec+t.tv_nsec/1e9; }
static void write_save(const char *text) {
    char path[800]; snprintf(path,sizeof(path),"%s/savedata/1/UNKNOWN/slot/USR-DATA",user_dir);
    FILE *f=fopen(path,"w"); assert(f); fputs(text,f); fclose(f);
}
static void *finish(void *arg) { (void)arg; sleep(2); write_save("whole"); save_umount_backup(&mounted.point); return NULL; }
static volatile int started;
static void *late(void *arg) { (void)arg; DirName d={"slot"}; MountResult r; mount(1,NULL,&d,96,2|MODE_CREATE2,&r); started=1; return NULL; }

int main(void) {
    char base[]="/tmp/quiesce-XXXXXX"; assert(mkdtemp(base)); snprintf(user_dir,sizeof(user_dir),"%s",base);
    save_initialize(NULL);
    DirName d={"slot"};
    assert(!mount(1,NULL,&d,96,2|MODE_CREATE2,&mounted));
    write_save("half");
    assert(runtime_savedata_quiesce(600)==0); /* still writing: not cut, nothing blocked */
    pthread_t t; double from=now();
    pthread_create(&t,NULL,finish,NULL);
    assert(runtime_savedata_quiesce(10000)==1);
    assert(now()-from>=2.9);
    char path[800], text[16]=""; snprintf(path,sizeof(path),"%s/savedata/1/UNKNOWN/slot.sce_backup/data/USR-DATA",base);
    FILE *f=fopen(path,"r"); assert(f && fgets(text,sizeof(text),f) && !strcmp(text,"whole")); fclose(f);
    pthread_t l; pthread_create(&l,NULL,late,NULL); sleep(1);
    assert(!started); /* the process ends here: no new save */
    puts("save quiesce test passed");
    fflush(stdout); /* _exit does not flush */
    _exit(0);
}
