/* sotc-android: SOTC_RAM_BUDGET_MB (default 6144 since v0.80; 0 = off): keeps the physical memory of the game process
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
#include <sys/prctl.h>
#define RB_PAGE UINT64_C(4096)
#define RB_PIECE (UINT64_C(16)<<20)
#define RB_PIECE_PAGES (RB_PIECE/RB_PAGE)
/* All per chunk of 64 KiB. A write fault on a shared mapping maps back 4 KiB, so dropping whole chunks in use
 * cost the game's threads thousands of faults per cycle: 29.0 -> 27.6 FPS and twice the frames over 50 ms
 * with nothing paged out, same temperature (22/12). A chunk in use now loses one page, another one each
 * time, and whole chunks go only once the sampled page stayed untouched. */
#define RB_CHUNK_PAGES 16u
#define RB_WHOLE 2u                 /* idle cycles after which the whole chunk is dropped */
#define RB_IDLE (RB_WHOLE+2u)       /* ... and after which nothing can have an entry: may be paged out */
static unsigned char *rb_age;      /* cycles since the last touch */
static unsigned char *rb_hit;      /* seen in this cycle */
static unsigned char *rb_gone;     /* nothing of it in RAM; until its next touch */
static unsigned char *rb_stay, *rb_block; /* times in a row it was asked out and stayed; cycles until asked again */
static unsigned char *rb_probe;    /* the page sampled */
static unsigned char *rb_wait, *rb_interval; /* cycles until the next look; doubled each time it was in use (SOTC_RAM_BACKOFF) */
static uint64_t rb_dropped;        /* bytes of mappings whose entries were dropped in this cycle */
static uint64_t rb_stuck;          /* bytes asked out that stayed, in all */
static int rb_drop=1;              /* SOTC_RAM_SCAN_DROP=0: reads the tables only (to measure the cost) */
static uint64_t rb_entries[RB_PIECE_PAGES];
static unsigned char rb_core[RB_PIECE_PAGES];
static int rb_pagemap=-1;
/* A release APK (not debuggable) runs non-dumpable: its /proc/self belongs to root and pagemap (0400)
 * refuses to open (EACCES), so the budget was off in the published v0.80-v0.82 and on in every test
 * build (23/12). Dumpable only while it opens; the descriptor keeps working after. */
static int rb_open_pagemap(void) {
    int fd=open("/proc/self/pagemap",O_RDONLY|O_CLOEXEC);
    if (fd>=0) return fd;
    const int was=prctl(PR_GET_DUMPABLE,0,0,0,0);
    if (was==1 || prctl(PR_SET_DUMPABLE,1,0,0,0)) return -1;
    fd=open("/proc/self/pagemap",O_RDONLY|O_CLOEXEC);
    const int error=errno;
    prctl(PR_SET_DUMPABLE,0,0,0,0);
    errno=error;
    return fd;
}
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
/* Looks at the chunks of [at,at+len) (pool offset phys) that are due and drops their entries. */
static void rb_drop_pages(uintptr_t at, size_t from, size_t to) {
    if (!rb_drop) return;
    madvise((void *)(at+from*RB_PAGE),(to-from)*RB_PAGE,MADV_DONTNEED); rb_dropped+=(to-from)*RB_PAGE;
}
static int rb_scan(uintptr_t at, uint64_t len, uint64_t phys) {
    const size_t pages=len/RB_PAGE;
    if (pread(rb_pagemap,rb_entries,pages*8,(off_t)(at/RB_PAGE*8))!=(ssize_t)(pages*8)) return -1;
    const uint64_t first=phys/RB_PAGE, before=rb_dropped;
    size_t from=0; int open=0; /* run of whole chunks to drop, joined */
    for (size_t p=0;p<pages;) {
        const uint64_t chunk=(first+p)/RB_CHUNK_PAGES;
        const size_t start=(first+p)%RB_CHUNK_PAGES;
        size_t e=p+(RB_CHUNK_PAGES-start); if (e>pages) e=pages;
        int whole=0;
        if (!rb_wait[chunk]) {
            if (rb_age[chunk]>=RB_WHOLE) {
                for (size_t q=p;q<e && !whole;++q) whole=(int)(rb_entries[q]>>63);
                /* the first whole drop finds what was touched before the samples: not a use */
                if (whole && rb_age[chunk]>RB_WHOLE) rb_hit[chunk]=1;
            } else {
                const size_t now=rb_probe[chunk], next=(now+5)%RB_CHUNK_PAGES;
                if (now>=start && now-start<e-p && rb_entries[p+now-start]>>63) rb_hit[chunk]=1;
                if (next>=start && next-start<e-p && rb_entries[p+next-start]>>63) rb_drop_pages(at,p+next-start,p+next-start+1);
            }
        }
        if (whole && !open) { from=p; open=1; }
        if (!whole && open) { rb_drop_pages(at,from,p); open=0; }
        p=e;
    }
    if (open) rb_drop_pages(at,from,pages);
    return rb_dropped!=before;
}
static uint64_t rb_resident(uint64_t total, int spread) {
    uint64_t pages=0; const struct timespec gap={0,1000000};
    for (uint64_t off=0;off<total;off+=RB_PIECE) {
        const uint64_t len=total-off<RB_PIECE ? total-off : RB_PIECE;
        if (mincore(backing_base+off,len,rb_core)) continue;
        for (size_t p=0;p<len/RB_PAGE;++p) pages+=rb_core[p]&1;
        if (spread) nanosleep(&gap,NULL);
    }
    return pages*RB_PAGE;
}
static int64_t rb_shmem(const char *gpu) { return (int64_t)rb_field("/proc/meminfo","Shmem:")-(int64_t)rb_number(gpu); }
/* Guest memory in RAM without walking it: the device's Shmem, less the GPU memory
 * (kgsl allocates from shmem too) and what is not ours (measured now and then).
 * Walking it every second (mincore) was the whole cost of the budget: modes alternated every 40 s in
 * one run, 29.9 FPS with nothing, 28.4 with the count alone, 29.8 dropping every mapping without it
 * (22/12). SOTC_RAM_COUNT=1 walks it every second as before. */
static uint64_t rb_guest(uint64_t total, const char *gpu, int log) {
    static int64_t others; static uint64_t next;
    const uint64_t now=rb_ms(); int64_t shmem=rb_shmem(gpu);
    if (now>=next) {
        const int64_t walked=(int64_t)rb_resident(total,1), after=rb_shmem(gpu);
        const int64_t moved=after>shmem ? after-shmem : shmem-after;
        if (!next || moved<(INT64_C(32)<<20)) { /* a load in the middle: keep the old one, try again soon */
            const int64_t was=others; others=(shmem+after)/2-walked;
            if (log) fprintf(stderr,"SOTC RAM: guest walked %lld MiB, shmem less gpu %lld, others %lld -> %lld\n",(long long)(walked>>20),(long long)(after>>20),(long long)(was>>20),(long long)(others>>20));
            next=rb_ms()+120000;
        } else next=rb_ms()+10000;
        shmem=after;
    }
    return shmem>others ? (uint64_t)(shmem-others) : 0;
}
/* madvise holds the process' table lock during the whole call: 16 MiB to swap at 400 MB/s kept the game's
 * mprotects and faults waiting 40 ms, call after call (frames of 0.5-1.4 s beside every 200-600 MB paged
 * out, 22/12). In slices, with a gap for who waits. SOTC_RAM_SLICE_KB (default 256; 16384 = as before). */
static uint64_t rb_slice=UINT64_C(256)<<10;
static void rb_out_slices(unsigned char *at, uint64_t n, int shared) {
    const struct timespec gap={0,50000};
    for (uint64_t d=0;d<n;d+=rb_slice) {
        const uint64_t l=n-d<rb_slice ? n-d : rb_slice;
        if (shared && madvise(at+d,l,22 /* MADV_POPULATE_READ */)) continue;
        madvise(at+d,l,21 /* MADV_PAGEOUT */);
        if (shared) madvise(at+d,l,MADV_DONTNEED); /* what the kernel kept: no third entry stays */
        nanosleep(&gap,NULL);
    }
}
/* Pages out idle pages at least [age] cycles old, at most [want] bytes; returns the bytes that went. Only
 * chunks not looked at since they went idle: asking about all of them again on each pass walked most
 * of the pool, 100-230 ms several times a second (22/12). */
#define RB_LOOK 256u               /* pages looked at per call (1 MiB) */
static int rb_can_go(uint64_t k, unsigned age) { return rb_age[k]>=age && !rb_gone[k] && !rb_block[k]; }
static uint64_t rb_page_out(unsigned char *view, uint64_t total, unsigned age, uint64_t want, uint64_t *cursor) {
    uint64_t done=0;
    const uint64_t look=RB_LOOK*RB_PAGE;
    if (age<RB_IDLE) age=RB_IDLE;
    for (uint64_t seen=0; seen<total && done<want; seen+=look) {
        const uint64_t off=*cursor, len=total-off<look ? total-off : look, first=off/RB_PAGE/RB_CHUNK_PAGES;
        const uint64_t chunks=(len/RB_PAGE+RB_CHUNK_PAGES-1)/RB_CHUNK_PAGES;
        *cursor=off+look>=total ? 0 : off+look;
        int any=0; for (uint64_t k=0;k<chunks && !any;++k) any=rb_can_go(first+k,age);
        if (!any || mincore(backing_base+off,len,rb_core)) continue;
        for (size_t p=0;p<len/RB_PAGE;) {
            if (!(rb_core[p]&1) || !rb_can_go(first+p/RB_CHUNK_PAGES,age)) { ++p; continue; }
            size_t e=p; while (e<len/RB_PAGE && (rb_core[e]&1) && rb_can_go(first+e/RB_CHUNK_PAGES,age)) ++e;
            rb_out_slices(view+off+p*RB_PAGE,(e-p)*RB_PAGE,1);
            done+=(e-p)*RB_PAGE;
            p=e;
        }
        static unsigned char left[RB_LOOK];
        if (mincore(backing_base+off,len,left)) continue;
        for (uint64_t k=0;k<chunks;++k) {
            if (!rb_can_go(first+k,age)) continue;
            uint64_t kept=0;
            for (size_t q=k*RB_CHUNK_PAGES;q<(k+1)*RB_CHUNK_PAGES && q<len/RB_PAGE;++q) kept+=left[q]&1;
            if (!kept) { rb_gone[k+first]=1; rb_stay[k+first]=0; continue; }
            /* cannot go now (pinned by the GPU import, busy): asked again after 2, 4, ... 128 cycles */
            if (rb_stay[k+first]<7) ++rb_stay[k+first];
            rb_block[k+first]=(unsigned char)(1u<<rb_stay[k+first]);
            rb_stuck+=kept*RB_PAGE; done-=done<kept*RB_PAGE ? done : kept*RB_PAGE;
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
        rb_out_slices((unsigned char *)at,len,0); done+=len;
    }
    return done;
}
static void *ram_budget_thread(void *arg) {
    (void)arg;
    const char *l=getenv("SOTC_RAM_LOG"), *c=getenv("SOTC_RAM_CYCLE_S"), *m=getenv("SOTC_RAM_MARGIN_MB");
    const uint64_t budget=ram_budget_mb()<<20, margin=(m ? strtoull(m,NULL,10) : 400ull)<<20;
    const uint64_t target=budget>margin ? budget-margin : budget/2, cycle_ms=(c ? strtoull(c,NULL,10) : 4ull)*1000;
    const int log=l && l[0]!='0';
    const char *sl=getenv("SOTC_RAM_SLICE_KB"); if (sl && strtoull(sl,NULL,10)>=4) rb_slice=(strtoull(sl,NULL,10)&~3ull)<<10;
    const char *ct=getenv("SOTC_RAM_COUNT"); const int exact=ct && ct[0]=='1';
    if (!budget && !log) return NULL;
    const uint64_t total=POOL_SIZE+FLEX_SPAN;
    unsigned char *view=NULL;
    if (budget) {
        rb_pagemap=rb_open_pagemap();
        const size_t chunks=total/RB_PAGE/RB_CHUNK_PAGES+1;
        rb_age=calloc(chunks,1); rb_hit=calloc(chunks,1); rb_probe=calloc(chunks,1); rb_stay=calloc(chunks,1); rb_gone=calloc(chunks,1); rb_block=calloc(chunks,1); rb_wait=calloc(chunks,1); rb_interval=calloc(chunks,1);
        const char *dr=getenv("SOTC_RAM_SCAN_DROP"); rb_drop=!dr || dr[0]!='0';
        void *v=mmap(NULL,total,PROT_READ,MAP_SHARED|MAP_NORESERVE,pool_fd,0);
        if (rb_pagemap<0 || !rb_age || !rb_hit || !rb_probe || !rb_stay || !rb_gone || !rb_block || !rb_wait || !rb_interval || v==MAP_FAILED) { fprintf(stderr,"SOTC RAM: budget off, setup failed (pagemap %d, errno %d); cold memory instead\n",rb_pagemap,errno); ram_budget_failed=1; return guest_cold_thread(NULL); }
        view=v;
    }
    char gpu_path[96]; snprintf(gpu_path,sizeof gpu_path,"/sys/class/kgsl/kgsl/proc/%d/kernel",(int)getpid());
    /* Pages idle for SOTC_RAM_EARLY_AGE cycles go SOTC_RAM_EARLY_MB before the budget, so that an area
     * load finds room (1.2 GB of guest memory and 0.8 GB of GPU memory came within 3 s). 1400 MB and
     * 8 cycles: 28.9 FPS, peak 6039 MB; 900 MB and 15 cycles: 28.6 FPS, peak 6667 MB (22/12).
     * 1500 MB is what the 45-minute runs of 22-23/12 used. */
    const char *eh=getenv("SOTC_RAM_EARLY_MB"), *ea=getenv("SOTC_RAM_EARLY_AGE");
    const uint64_t head=(eh ? strtoull(eh,NULL,10) : 1500ull)<<20;
    unsigned early_age=ea ? (unsigned)strtoul(ea,NULL,10) : 8u;
    if (early_age<1) early_age=1; else if (early_age>255) early_age=255;
    const uint64_t early=budget>head ? budget-head : target;
    /* An area load brings 1-1.5 GB of guest memory in 12 s, each page used once; at one look every 4 s none
     * was idle for long enough to go before the GPU memory came on top (6654 MB, 11 s over, nothing to
     * page out, 22/12). SOTC_RAM_FAST_MB above the early mark (default 600, 0 = off) it looks every
     * second and takes what was idle for 4 looks. */
    const char *fm=getenv("SOTC_RAM_FAST_MB");
    const uint64_t fast_mb=fm ? strtoull(fm,NULL,10) : 600ull, fast=fast_mb ? early+(fast_mb<<20) : UINT64_MAX;
    fprintf(stderr,"SOTC RAM: budget %llu MiB, early %llu MiB, age %u, fast %llu MiB, margin %llu MiB, slice %llu KiB\n",(unsigned long long)(budget>>20),(unsigned long long)(head>>20),early_age,(unsigned long long)fast_mb,(unsigned long long)(margin>>20),(unsigned long long)(rb_slice>>10));
    const char *bo=getenv("SOTC_RAM_BACKOFF");
    unsigned backoff=bo ? (unsigned)strtoul(bo,NULL,10) : 16u;
    if (backoff<1) backoff=1; else if (backoff>64) backoff=64;
    const struct timespec gap={0,500000}; /* between pieces: the faults come spread, not in one frame */
    uint64_t prev=0, next_log=0, dropped=0;
    const uint64_t heap_every=300000; uint64_t next_heap=rb_ms()+20000;
    uint64_t next_cycle=rb_ms()+cycle_ms, cursor=0, peak=0, sum=0, count=0, out_total=0, over=0;
    for (;;) {
        const uint64_t t0=rb_ms();
        const uint64_t guest=exact ? rb_resident(total,0) : rb_guest(total,gpu_path,log), t1=rb_ms();
        const uint64_t gpu=rb_number(gpu_path), anon=rb_field("/proc/self/status","RssAnon:"), file=rb_field("/proc/self/status","RssFile:");
        const uint64_t used=guest+gpu+anon+file;
        uint64_t scan_ms=0, out=0, out_ms=0;
        if (budget && (t1>=next_cycle || (used>fast && t1+cycle_ms>=next_cycle+1000))) {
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
                if (rb_block[k]) --rb_block[k];
                if (rb_wait[k]) { --rb_wait[k]; continue; }
                const int hot=rb_hit[k]; rb_hit[k]=0; if (hot) rb_gone[k]=0;
                if (rb_age[k]<RB_WHOLE) rb_probe[k]=(unsigned char)((rb_probe[k]+5)%RB_CHUNK_PAGES);
                if (hot) rb_age[k]=0; else if (rb_age[k]<255) ++rb_age[k];
                unsigned n=hot ? (rb_interval[k] ? rb_interval[k]*2u : 1u) : 0u;
                if (n>backoff) n=backoff;
                rb_interval[k]=(unsigned char)n;
                rb_wait[k]=(unsigned char)(n>1 ? n-1-(n>=4 ? (unsigned)((k*2654435761u)>>16)%(n/2) : 0) : 0); /* not all at once */
            }
            dropped=rb_dropped;
            scan_ms=rb_ms()-t1; next_cycle=rb_ms()+cycle_ms;
        }
        const uint64_t growth=prev && used>prev ? (used-prev<(UINT64_C(800)<<20) ? used-prev : UINT64_C(800)<<20) : 0;
        prev=used;
        if (budget && used+growth>early) {
            const uint64_t t2=rb_ms();
            /* pages used seconds ago only when over: taking them earlier swapped the working set
             * in and out (22/12: 16 GB in 4 min, 29 -> 26 FPS) */
            out=rb_page_out(view,total,early_age,used+growth-early,&cursor);
            if (used>fast+out) out+=rb_page_out(view,total,RB_IDLE,used-fast-out,&cursor);
            /* a load: only what is really used counts. With the predicted growth, 605 MB used seconds ago went
             * out with 1.1 GB free, and came back in a frame of 1.4 s (22/12). */
            if (used>target+out) out+=rb_page_out(view,total,3,used-target-out,&cursor);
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
        if (log && tick) fprintf(stderr,"SOTC RAM: %llu MiB = guest %llu + gpu %llu + anon %llu + file %llu; peak %llu, mean %llu, over %llu/%llu s; out %llu MiB in %llu ms (total %llu); scan %llu ms (dropped %llu MiB), count %llu ms; device free %llu, avail %llu, file cache %llu, swap free %llu, stayed %llu\n",
                         (unsigned long long)(used>>20),(unsigned long long)(guest>>20),(unsigned long long)(gpu>>20),(unsigned long long)(anon>>20),(unsigned long long)(file>>20),
                         (unsigned long long)(peak>>20),(unsigned long long)(sum/count>>20),(unsigned long long)over,(unsigned long long)count,
                         (unsigned long long)(out>>20),(unsigned long long)out_ms,(unsigned long long)(out_total>>20),(unsigned long long)scan_ms,(unsigned long long)(dropped>>20),(unsigned long long)(t1-t0),
                         (unsigned long long)(rb_field("/proc/meminfo","MemFree:")>>20),(unsigned long long)(rb_field("/proc/meminfo","MemAvailable:")>>20),
                         (unsigned long long)((rb_field("/proc/meminfo","Active(file):")+rb_field("/proc/meminfo","Inactive(file):"))>>20),
                         (unsigned long long)(rb_field("/proc/meminfo","SwapFree:")>>20),(unsigned long long)(rb_stuck>>20));
        const uint64_t spent=rb_ms()-t0, period=budget && used+growth>target ? 250 : 1000;
        if (spent<period) { struct timespec s={0,(long)(period-spent)*1000000}; if (s.tv_nsec>999999999) s.tv_nsec=999999999; nanosleep(&s,NULL); }
    }
    return NULL;
}
#endif
