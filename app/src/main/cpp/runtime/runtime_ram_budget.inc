/* sotc-android: SOTC_RAM_BUDGET_MB (default 0 = off): keeps the physical memory of the game process
 * (guest memory resident + native anonymous memory + GPU memory) under a budget by sending the
 * guest pages nobody touched lately to swap. Included at the end of runtime_memory.c.
 *
 * SOTC_GUEST_COLD_MB never did this: the pool is mapped twice (the guest's own mappings and
 * backing_base), and MADV_COLD / MADV_PAGEOUT skip a page that has no entry in the mapping they are
 * called on or that is mapped more than once (tried on the Odin 3, kernel 6.6: 0 of 4096 pages went;
 * with the other mapping dropped, 4096 of 4096 went and read back right).
 *
 * Each cycle reads which pages have a page table entry (/proc/self/pagemap: touched since the last
 * cycle), then drops those entries with MADV_DONTNEED. On a shared mapping that loses nothing: the
 * data stays in the memfd and the next touch is a minor fault. A page without an entry for some
 * cycles is idle; over the budget, runs of idle pages are mapped in a third view and paged out,
 * oldest first. SOTC_RAM_LOG=1: one "SOTC RAM" line per second, also with the budget off. */
#if defined(__linux__) && !defined(_WIN32)
#include <fcntl.h>
#define RB_PAGE UINT64_C(4096)
#define RB_PIECE (UINT64_C(16)<<20)
#define RB_PIECE_PAGES (RB_PIECE/RB_PAGE)
static unsigned char *rb_age;      /* cycles since the last touch, per 4 KiB page of the pool */
static unsigned char *rb_touched;  /* seen in this cycle */
/* Per 64 KiB (what one fault maps back, fault_around_bytes): cycles until its entries are dropped again, and
 * the interval, doubled each time it was found in use. Dropping everything each cycle cost the game a
 * fault per 64 KiB of its working set: frames over 50 ms went from 4.7 to 9.3 per 5 s with nothing
 * paged out (22/12). SOTC_RAM_BACKOFF=1 drops everything each cycle again. */
#define RB_CHUNK_PAGES 16u
static unsigned char *rb_wait, *rb_interval;
static uint64_t rb_dropped;        /* bytes of mappings whose entries were dropped in this cycle */
static uint64_t rb_entries[RB_PIECE_PAGES];
static unsigned char rb_core[RB_PIECE_PAGES];
static int rb_pagemap=-1;
static uint64_t rb_ms(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC,&t); return (uint64_t)t.tv_sec*1000+(uint64_t)t.tv_nsec/1000000; }
static uint64_t rb_number(const char *path) {
    unsigned long long v=0; FILE *f=fopen(path,"r");
    if (f) { if (fscanf(f,"%llu",&v)!=1) v=0; fclose(f); }
    return v;
}
static uint64_t rb_field(const char *path, const char *name) { /* bytes of a "Name: n kB" line */
    char line[160]; unsigned long long v=0; const size_t n=strlen(name); FILE *f=fopen(path,"r");
    if (!f) return 0;
    while (fgets(line,sizeof line,f)) if (!strncmp(line,name,n)) { sscanf(line+n,"%llu",&v); break; }
    fclose(f);
    return (uint64_t)v<<10;
}
/* Marks the pages of [at,at+len) (pool offset phys) that have an entry and drops the entries. */
static int rb_scan(uintptr_t at, uint64_t len, uint64_t phys) {
    const size_t pages=len/RB_PAGE;
    if (pread(rb_pagemap,rb_entries,pages*8,(off_t)(at/RB_PAGE*8))!=(ssize_t)(pages*8)) return -1;
    const uint64_t first=phys/RB_PAGE;
    size_t from=0; int open=0, any=0; /* runs of pages to drop, joined */
    for (size_t p=0;p<pages;) {
        const uint64_t chunk=(first+p)/RB_CHUNK_PAGES;
        size_t e=p+(RB_CHUNK_PAGES-(first+p)%RB_CHUNK_PAGES); if (e>pages) e=pages;
        int present=0;
        for (size_t q=p;q<e;++q) if (rb_entries[q]>>63) { rb_touched[first+q]=1; present=1; }
        const int drop=present && !rb_wait[chunk];
        if (drop && !open) { from=p; open=1; }
        if (!drop && open) { madvise((void *)(at+from*RB_PAGE),(p-from)*RB_PAGE,MADV_DONTNEED); rb_dropped+=(p-from)*RB_PAGE; open=0; any=1; }
        p=e;
    }
    if (open) { madvise((void *)(at+from*RB_PAGE),(pages-from)*RB_PAGE,MADV_DONTNEED); rb_dropped+=(pages-from)*RB_PAGE; any=1; }
    return any;
}
static uint64_t rb_resident(uint64_t total) {
    uint64_t pages=0;
    for (uint64_t off=0;off<total;off+=RB_PIECE) {
        const uint64_t len=total-off<RB_PIECE ? total-off : RB_PIECE;
        if (mincore(backing_base+off,len,rb_core)) continue;
        for (size_t p=0;p<len/RB_PAGE;++p) pages+=rb_core[p]&1;
    }
    return pages*RB_PAGE;
}
/* Pages out idle pages at least [age] cycles old, at most [want] bytes; returns the bytes asked. */
static uint64_t rb_page_out(unsigned char *view, uint64_t total, unsigned age, uint64_t want, uint64_t *cursor) {
    uint64_t done=0;
    for (uint64_t seen=0; seen<total && done<want; seen+=RB_PIECE) {
        const uint64_t off=*cursor, len=total-off<RB_PIECE ? total-off : RB_PIECE;
        *cursor=off+RB_PIECE>=total ? 0 : off+RB_PIECE;
        const unsigned char *a=rb_age+off/RB_PAGE;
        if (mincore(backing_base+off,len,rb_core)) continue;
        for (size_t p=0;p<len/RB_PAGE;) {
            if (!(rb_core[p]&1) || a[p]<age) { ++p; continue; }
            size_t e=p; while (e<len/RB_PAGE && (rb_core[e]&1) && a[e]>=age) ++e;
            const uint64_t at=off+p*RB_PAGE, n=(e-p)*RB_PAGE;
            if (!madvise(view+at,n,22 /* MADV_POPULATE_READ */)) {
                madvise(view+at,n,21 /* MADV_PAGEOUT */);
                madvise(view+at,n,MADV_DONTNEED); /* what the kernel kept: no third entry stays */
                done+=n;
            }
            p=e;
        }
    }
    return done;
}
/* Native heap (scudo): written at the start and rarely read again (shader modules and tables: 1.0 GB in
 * the first second). Its hot pages come back at the next touch. Returns the bytes asked. */
static uint64_t rb_heap_out(void) {
    FILE *f=fopen("/proc/self/maps","r"); char line[512]; uint64_t done=0;
    static struct { uintptr_t a, b; } r[2048]; size_t n=0; /* read first: madvise under a half-read list */
    if (!f) return 0;
    while (n<2048 && fgets(line,sizeof line,f)) {
        unsigned long long a,b; char prot[8];
        if (strstr(line,"scudo:") && sscanf(line,"%llx-%llx %7s",&a,&b,prot)==3 && prot[0]=='r') { r[n].a=(uintptr_t)a; r[n].b=(uintptr_t)b; ++n; }
    }
    fclose(f);
    for (size_t i=0;i<n;++i) for (uintptr_t at=r[i].a; at<r[i].b; at+=RB_PIECE) {
        const uint64_t len=r[i].b-at<RB_PIECE ? r[i].b-at : RB_PIECE;
        if (!madvise((void *)at,len,21 /* MADV_PAGEOUT */)) done+=len;
        struct timespec gap={0,1000000}; nanosleep(&gap,NULL);
    }
    return done;
}
static void *ram_budget_thread(void *arg) {
    (void)arg;
    const char *b=getenv("SOTC_RAM_BUDGET_MB"), *l=getenv("SOTC_RAM_LOG"), *c=getenv("SOTC_RAM_CYCLE_S"), *m=getenv("SOTC_RAM_MARGIN_MB");
    const uint64_t budget=(b ? strtoull(b,NULL,10) : 0ull)<<20, margin=(m ? strtoull(m,NULL,10) : 400ull)<<20;
    const uint64_t target=budget>margin ? budget-margin : budget/2, cycle_ms=(c ? strtoull(c,NULL,10) : 4ull)*1000;
    const int log=l && l[0]!='0';
    if (!budget && !log) return NULL;
    const uint64_t total=POOL_SIZE+FLEX_SPAN;
    unsigned char *view=NULL;
    if (budget) {
        rb_pagemap=open("/proc/self/pagemap",O_RDONLY|O_CLOEXEC);
        rb_age=calloc(total/RB_PAGE,1); rb_touched=calloc(total/RB_PAGE,1);
        rb_wait=calloc(total/RB_PAGE/RB_CHUNK_PAGES+1,1); rb_interval=calloc(total/RB_PAGE/RB_CHUNK_PAGES+1,1);
        void *v=mmap(NULL,total,PROT_READ,MAP_SHARED|MAP_NORESERVE,pool_fd,0);
        if (rb_pagemap<0 || !rb_age || !rb_touched || !rb_wait || !rb_interval || v==MAP_FAILED) { fprintf(stderr,"SOTC RAM: budget off, setup failed (pagemap %d, errno %d)\n",rb_pagemap,errno); return NULL; }
        view=v;
    }
    char gpu_path[96]; snprintf(gpu_path,sizeof gpu_path,"/sys/class/kgsl/kgsl/proc/%d/kernel",(int)getpid());
    /* Pages idle for SOTC_RAM_EARLY_AGE cycles go SOTC_RAM_EARLY_MB before the budget, so that an area
     * load finds room (1.2 GB of guest memory and 0.8 GB of GPU memory came within 3 s). 1536 MB and
     * 8 cycles held 6.18 GB but swapped 22 GB in 6 min: 29 -> 25.7 FPS (22/12). */
    const char *eh=getenv("SOTC_RAM_EARLY_MB"), *ea=getenv("SOTC_RAM_EARLY_AGE");
    const uint64_t head=(eh ? strtoull(eh,NULL,10) : 900ull)<<20;
    unsigned early_age=ea ? (unsigned)strtoul(ea,NULL,10) : 15u;
    if (early_age<1) early_age=1; else if (early_age>255) early_age=255;
    const uint64_t early=budget>head ? budget-head : target;
    const char *bo=getenv("SOTC_RAM_BACKOFF");
    unsigned backoff=bo ? (unsigned)strtoul(bo,NULL,10) : 16u;
    if (backoff<1) backoff=1; else if (backoff>64) backoff=64;
    const struct timespec gap={0,500000}; /* between pieces: the faults come spread, not in one frame */
    uint64_t prev=0, next_log=0, dropped=0;
    const uint64_t heap_every=300000; uint64_t next_heap=rb_ms()+20000;
    uint64_t next_cycle=rb_ms()+cycle_ms, cursor=0, peak=0, sum=0, count=0, out_total=0, over=0;
    for (;;) {
        const uint64_t t0=rb_ms();
        const uint64_t guest=rb_resident(total), t1=rb_ms();
        const uint64_t gpu=rb_number(gpu_path), anon=rb_field("/proc/self/status","RssAnon:"), file=rb_field("/proc/self/status","RssFile:");
        const uint64_t used=guest+gpu+anon+file;
        uint64_t scan_ms=0, out=0, out_ms=0;
        if (budget && t1>=next_cycle) {
            rb_dropped=0;
            for (uintptr_t at=0;;) { /* guest mappings, one piece per hold of the table lock */
                read_lock();
                size_t i=vma_index(at);
                while (i<vma_count && V(i).kind==KIND_RESERVED) ++i;
                if (i==vma_count) { read_unlock(); break; }
                const Vma v=V(i);
                const uintptr_t start=v.start>at ? v.start : at;
                const uint64_t len=v.end-start<RB_PIECE ? v.end-start : RB_PIECE;
                const int any=rb_scan(start,len,v.phys+(start-v.start));
                read_unlock();
                if (any>0) nanosleep(&gap,NULL);
                at=start+len;
            }
            for (uint64_t off=0;off<total;off+=RB_PIECE) if (rb_scan((uintptr_t)backing_base+off,total-off<RB_PIECE ? total-off : RB_PIECE,off)>0) nanosleep(&gap,NULL);
            for (uint64_t k=0;k<total/RB_PAGE/RB_CHUNK_PAGES;++k) {
                if (rb_wait[k]) { --rb_wait[k]; continue; }
                int hot=0;
                for (unsigned p=0;p<RB_CHUNK_PAGES;++p) hot|=rb_touched[k*RB_CHUNK_PAGES+p];
                unsigned n=hot ? (rb_interval[k] ? rb_interval[k]*2u : 1u) : 0u;
                if (n>backoff) n=backoff;
                rb_interval[k]=(unsigned char)n;
                rb_wait[k]=(unsigned char)(n>1 ? n-1-(n>=4 ? (unsigned)((k*2654435761u)>>16)%(n/2) : 0) : 0); /* not all at once */
            }
            dropped=rb_dropped;
            for (uint64_t p=0;p<total/RB_PAGE;++p) {
                if (rb_touched[p]) { rb_age[p]=0; rb_touched[p]=0; } else if (rb_age[p]<255) ++rb_age[p];
            }
            scan_ms=rb_ms()-t1; next_cycle=rb_ms()+cycle_ms;
        }
        const uint64_t growth=prev && used>prev ? (used-prev<(UINT64_C(800)<<20) ? used-prev : UINT64_C(800)<<20) : 0;
        prev=used;
        if (budget && used+growth>early) {
            const uint64_t t2=rb_ms();
            /* pages used seconds ago only when over: taking them earlier swapped the working set
             * in and out (22/12: 16 GB in 4 min, 29 -> 26 FPS) */
            out=rb_page_out(view,total,early_age,used+growth-early,&cursor);
            if (used+growth>target+out) out+=rb_page_out(view,total,3,used+growth-target-out,&cursor); /* a load: room for its next second */
            if (used>budget+out) out+=rb_page_out(view,total,1,used-budget-out,&cursor);
            if (used>target && t2>=next_heap && anon>(UINT64_C(700)<<20)) {
                const uint64_t h=rb_heap_out(); next_heap=rb_ms()+heap_every;
                fprintf(stderr,"SOTC RAM: native heap paged out (%llu MiB of maps): %llu -> %llu MiB in RAM, %llu ms\n",(unsigned long long)(h>>20),
                        (unsigned long long)(anon>>20),(unsigned long long)(rb_field("/proc/self/status","RssAnon:")>>20),(unsigned long long)(rb_ms()-t2));
            }
            out_ms=rb_ms()-t2; out_total+=out;
        }
        if (used>peak) peak=used;
        const int tick=t0>=next_log; /* the counters stay one per second; the peak sees every sample */
        if (tick) { next_log=t0+990; sum+=used; ++count; if (budget && used>budget) ++over; }
        if (log && tick) fprintf(stderr,"SOTC RAM: %llu MiB = guest %llu + gpu %llu + anon %llu + file %llu; peak %llu, mean %llu, over %llu/%llu s; out %llu MiB in %llu ms (total %llu); scan %llu ms (dropped %llu MiB), count %llu ms; device free %llu, avail %llu, file cache %llu\n",
                         (unsigned long long)(used>>20),(unsigned long long)(guest>>20),(unsigned long long)(gpu>>20),(unsigned long long)(anon>>20),(unsigned long long)(file>>20),
                         (unsigned long long)(peak>>20),(unsigned long long)(sum/count>>20),(unsigned long long)over,(unsigned long long)count,
                         (unsigned long long)(out>>20),(unsigned long long)out_ms,(unsigned long long)(out_total>>20),(unsigned long long)scan_ms,(unsigned long long)(dropped>>20),(unsigned long long)(t1-t0),
                         (unsigned long long)(rb_field("/proc/meminfo","MemFree:")>>20),(unsigned long long)(rb_field("/proc/meminfo","MemAvailable:")>>20),
                         (unsigned long long)((rb_field("/proc/meminfo","Active(file):")+rb_field("/proc/meminfo","Inactive(file):"))>>20));
        const uint64_t spent=rb_ms()-t0, period=budget && used+growth>target ? 250 : 1000;
        if (spent<period) { struct timespec s={0,(long)(period-spent)*1000000}; if (s.tv_nsec>999999999) s.tv_nsec=999999999; nanosleep(&s,NULL); }
    }
    return NULL;
}
#endif
