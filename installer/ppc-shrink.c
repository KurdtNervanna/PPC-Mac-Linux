/* ppc-shrink: makes a Mac OS X volume (HFS+) smaller where it is, so that Linux fits beside it. The installer uses it.
 *	ppc-shrink --look VOLUME	what it is: "size MIB", "least MIB" (what is used now), or "no REASON". Reads only a few blocks, changes nothing
 *	ppc-shrink VOLUME MIB		makes it MIB large. "PROGRESS PERCENT", then "DONE", or "ERROR REASON". The partition itself is left to the caller
 * VOLUME: a partition such as /dev/sda3, or for tests FILE@START:LENGTH in bytes.
 *
 * The files stay whole at every moment, also if the power goes off in the middle:
 *	1. Everything is read and compared first: each file's place against the volume's own map of used blocks. If anything doesn't fit together, nothing is changed.
 *	2. What lies past the new end is copied to free blocks in front of it, and each copy is read back and compared. The files still point to the old place.
 *	3. The files are pointed to the copies, one after the other. The old blocks haven't been touched, so either place is right for each of them.
 *	4. The lists of files themselves are moved in the same way, and at last one single sector, the volume's header, is written: from then on the volume is small.
 *	(A disk writes whole sectors, and the list of a file's places can lie in two of them. Such a file gets its new place so that the list is right with either half written.
 *	Only if there is no room for that, the list is written alone: then this one file is in danger for as long as the disk takes from one sector to the next.)
 * If it was cut off, the volume can be used as before; some free blocks are then marked as used. The next run (or Disk Utility) frees them again.
 * HFS+ is described in Apple's Technical Note 1150. All its numbers have the highest byte first.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#define _GNU_SOURCE
#define _FILE_OFFSET_BITS 64
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <linux/fs.h>

typedef uint32_t u32; typedef uint64_t u64; typedef unsigned char u8;
#define MIB 1048576
#define CHUNK (4 * MIB)
enum { EXTENTS = 3, CATALOG = 4, BAD = 5, ALLOC = 6, STARTUP = 7, ATTRS = 8 };
struct run { u32 start, count; };
struct file { int id, at, n; u32 blocks; u64 size; struct run *r; };	/* one of the volume's own files; "at": where the header has it */
struct move { u32 from, count, to, piece; int own, whole, half; u64 sum; };	/* own: 0 a file's, else which of the volume's own; piece: how far into the old extent it begins; whole: 2 it can't be cut, 1 better not;
	half: 1 the number of its first block lies in two sectors of the disk, two bytes in each, 2 and it has a place with the same lower half */

static int fd = -1, look, changed; static u64 base, length, volume; static u32 bs, total, spare, limit, last;	/* length: the partition's, volume: what of it the volume uses; spare: free blocks; limit: the first block that must be empty; last: blocks of the new volume */
static u8 vh[512], *map, *mine, *first; static struct file own[] = { { .id = ALLOC, .at = 112 }, { .id = EXTENTS, .at = 192 }, { .id = CATALOG, .at = 272 }, { .id = ATTRS, .at = 352 }, { .id = STARTUP, .at = 432 } };
static struct move *mv; static u32 nmv, room; static u32 jib, journal, journal_blocks; static u64 to_do, done;

static void undo(void);
static void out(const char *what, const char *f, va_list a) { printf("%s ", what); vprintf(f, a); printf("\n"); fflush(stdout); }
static void __attribute__((noreturn, format(printf, 1, 2))) no(const char *f, ...) { va_list a; undo(); va_start(a, f); out(look ? "no" : "ERROR", f, a); va_end(a); exit(1); }
#define DAMAGED "The Mac's own list of files doesn't fit together. Repair the volume with Disk Utility in Mac OS X first."
static u32 b16(const u8 *p) { return p[0] << 8 | p[1]; }
static u32 b32(const u8 *p) { return (u32)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
static u64 b64(const u8 *p) { return (u64)b32(p) << 32 | b32(p + 4); }
static void p32(u8 *p, u32 v) { p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v; }
static void p64(u8 *p, u64 v) { p32(p, v >> 32); p32(p + 4, v); }
static void *need(void *p) { if (!p) no("There isn't enough memory."); return p; }
static int bit(const u8 *m, u32 b) { return m[b >> 3] >> (7 - (b & 7)) & 1; }
static void set(u8 *m, u32 b) { m[b >> 3] |= 128 >> (b & 7); }

static void get(void *b, size_t n, u64 at)
{
	u8 *p = b; if (at + n > length) no(DAMAGED);
	while (n) { ssize_t k = pread(fd, p, n, base + at); if (k < 0 && errno == EINTR) continue; if (k <= 0) no("Part of the disk can't be read, so it isn't safe to move anything on it."); p += k; n -= k; at += k; }
}
static void put(const void *b, size_t n, u64 at)
{
	const u8 *p = b; if (at + n > length) no(DAMAGED);
	while (n) { ssize_t k = pwrite(fd, p, n, base + at); if (k < 0 && errno == EINTR) continue; if (k <= 0) no("Part of the disk can't be written."); p += k; n -= k; at += k; }
}
static void flush(void) { if (fsync(fd)) no("The disk didn't take what was written."); }

/* the volume's own files */
static u8 *node; static int alone;	/* the piece of a tree that is being looked at; it is to be written by itself */
static int over(const u8 *e) { size_t o = node ? e - node : 0; return node && o / 512 != (o + 63) / 512; }	/* does this list of extents lie in two sectors of the disk? Then half of it could be written when the power goes off */
static struct file *which(int id) { unsigned i; for (i = 0; i < 5; i++) if (own[i].id == id) return &own[i]; return NULL; }
static void add(struct file *f, const u8 *e) { int i; for (i = 0; i < 8 && b32(e + 8 * i + 4); i++) { f->r = need(realloc(f->r, (f->n + 1) * sizeof *f->r)); f->r[f->n].start = b32(e + 8 * i); f->r[f->n++].count = b32(e + 8 * i + 4); } }
static u32 have(struct file *f) { int i; u32 n = 0; for (i = 0; i < f->n; i++) n += f->r[i].count; return n; }
static void io(struct file *f, u8 *b, size_t n, u64 at, int write)	/* a piece of such a file, wherever its parts lie */
{
	int i; for (i = 0; i < f->n && n; i++) {
		u64 z = (u64)f->r[i].count * bs; size_t k; if (at >= z) { at -= z; continue; }
		k = z - at < n ? z - at : n; if (write) put(b, k, (u64)f->r[i].start * bs + at); else get(b, k, (u64)f->r[i].start * bs + at); b += k; n -= k; at = 0; }
	if (n) no(DAMAGED);
}

/* every list of eight extents on the volume, one after the other. The visitor says whether it changed it */
typedef int visitor(u8 *extents, u32 id);
static void tree(struct file *f, int (*record)(u8 *r, u32 n, visitor *v), visitor *v)
{
	u8 h[512], *b; u32 n, z, nodes, seen = 0; if (!f->size) return; io(f, h, 512, 0, 0); z = b16(h + 32); n = b32(h + 24); nodes = b32(h + 36);
	if (h[8] != 1 || z < 512 || z > 32768 || (z & (z - 1)) || (u64)nodes * z > f->size) no(DAMAGED); b = node = need(malloc(z));
	while (n) {
		u32 i, c; int dirty = 0; if (n >= nodes || seen++ > nodes) no(DAMAGED); io(f, b, z, (u64)n * z, 0); c = b16(b + 10); if (b[8] != 0xff || 14 + 2 * (c + 1) > z) no(DAMAGED);
		for (i = 0; i < c; i++) { u32 a = b16(b + z - 2 * i - 2), e = b16(b + z - 2 * i - 4); if (a < 14 || e <= a || e > z - 2 * (c + 1)) no(DAMAGED); dirty |= record(b + a, e - a, v); }
		if (dirty) { if (alone) flush(); io(f, b, z, (u64)n * z, 1); if (alone) flush(); alone = 0; }
		n = b32(b);
	}
	free(b); node = NULL;
}
static int catalog(u8 *r, u32 n, visitor *v)
{
	u32 k = 2 + b16(r); k += k & 1; if (k + 2 > n) no(DAMAGED); if (b16(r + k) != 2) return 0; if (k + 248 > n) no(DAMAGED);	/* 2: a file, with a data fork and a resource fork */
	return v(r + k + 104, b32(r + k + 8)) | v(r + k + 184, b32(r + k + 8));
}
static int extents(u8 *r, u32 n, visitor *v) { if (n < 76 || b16(r) != 10) no(DAMAGED); return v(r + 12, b32(r + 4)); }
static int attributes(u8 *r, u32 n, visitor *v)
{
	u32 k = 2 + b16(r), t; k += k & 1; if (k + 4 > n) no(DAMAGED); t = b32(r + k); if (t != 0x20 && t != 0x30) return 0;	/* one that is kept in blocks of its own, and more of its extents */
	if (k + (t == 0x20 ? 88 : 72) > n) no(DAMAGED); return v(r + k + (t == 0x20 ? 24 : 8), ATTRS + 1);
}
static int more(u8 *e, u32 id) { struct file *f = id == EXTENTS ? NULL : which(id); if (f && have(f) < f->blocks) add(f, e); return 0; }

/* what is here */
static void open_volume(char *name)
{
	char *at = strchr(name, '@'); struct stat s; u32 a; u8 h[512]; unsigned i;
	if (at) { char *c = strchr(at, ':'); *at = 0; base = strtoull(at + 1, NULL, 10); length = c ? strtoull(c + 1, NULL, 10) : 0; }
	fd = open(name, (look ? O_RDONLY : O_RDWR | O_EXCL) | O_CLOEXEC); if (fd < 0 || fstat(fd, &s)) no(errno == EBUSY ? "The volume is in use." : "The volume can't be opened.");
	if (!at && (!S_ISBLK(s.st_mode) || ioctl(fd, BLKGETSIZE64, &length))) no("That isn't a partition."); length &= ~511ULL; if (length < 64 * MIB) no("It is too small.");
	get(vh, 512, 1024); if (vh[0] == 'B' && vh[1] == 'D') no("It has a very old format, Mac OS Standard, or a wrapper of that kind around it.");
	if (vh[0] != 'H' || (vh[1] != '+' && vh[1] != 'X')) no("It isn't a volume of Mac OS X's."); bs = b32(vh + 40); total = b32(vh + 44); spare = b32(vh + 48); a = b32(vh + 4);
	if (bs < 512 || bs > MIB || (bs & (bs - 1)) || !total || (u64)total * bs > length || spare > total) no(DAMAGED);
	volume = length; if (length - (u64)total * bs >= 2 * (u64)bs + 1024) { volume = (u64)total * bs; get(h, 512, volume - 1024); if (memcmp(h, vh, 2)) { get(h, 512, length - 1024); if (memcmp(h, vh, 2)) no(DAMAGED); } }	/* (made smaller once already, but not the partition) */
	if (!(a & 0x100) || a & 0x800) no("Mac OS X wasn't shut down in the usual way, or is asleep. Start it once more, choose Shut Down, and come back.");	/* (the unmounted bit, the inconsistent one) */
	if (a & 0x8000) no("The volume is write-protected.");
	if (a & 0x2000 && (jib = b32(vh + 12))) {	/* the journal: only if nothing waits in it */
		u8 j[512]; u64 o, z; get(h, 512, (u64)jib * bs); if (!(b32(h) & 1) || b32(h) & 2) no("Its journal is on another disk."); o = b64(h + 36); z = b64(h + 44); get(j, 512, o);
		if (!((!memcmp(j, "JNLx", 4) && b32(j + 4) == 0x12345678) || (!memcmp(j, "xLNJ", 4) && b32(j + 4) == 0x78563412))) { if (b32(h) & 4) goto fresh; no(DAMAGED); }	/* (4: it is still to be made) */
		if (memcmp(j + 8, j + 16, 8)) no("Mac OS X hasn't finished writing: its journal isn't empty. Start it once more, choose Shut Down, and come back.");
fresh:		if (o % bs || z % bs || !z) no(DAMAGED); journal = o / bs; journal_blocks = z / bs;
	}
	for (i = 0; i < 5; i++) { struct file *f = &own[i]; f->size = b64(vh + f->at); f->blocks = b32(vh + f->at + 12); add(f, vh + f->at + 16); }
}

/* 1: read all of it and see that it fits together */
static int count(u8 *e, u32 id)
{
	int i, o = id >= EXTENTS && id <= ATTRS ? (int)id : 0, w = b32(e + 60) ? 2 : over(e); if (id == BAD) no("The disk has bad blocks. Such a disk should be replaced, not divided anew.");
	for (i = 0; i < 8; i++) {
		u32 s = b32(e + 8 * i), n = b32(e + 8 * i + 4), b; if (!n) break; if (s >= total || n > total - s) no(DAMAGED);
		for (b = s; b < s + n; b++) { if (bit(mine, b) || !bit(map, b)) no(DAMAGED); set(mine, b); }
		if (s + n > limit) { if (nmv == room) mv = need(realloc(mv, (room = room * 2 + 1024) * sizeof *mv)); mv[nmv++] = (struct move){ s, n, 0, 0, o, s == jib || s == journal ? 2 : w, node && (e + 8 * i - node) % 512 == 510, 0 }; }
	}
	return 0;
}
static void all(visitor *v)
{
	unsigned i; tree(which(CATALOG), catalog, v); tree(which(EXTENTS), extents, v); tree(which(ATTRS), attributes, v); for (i = 0; i < 5; i++) v(vh + own[i].at + 16, own[i].id);
}
static u32 map_size(void) { return (total + 7) / 8; }
/* the largest free run first, on a heap */
static struct run *heap; static u32 nheap;
static void sink(u32 i) { for (;;) { u32 k = 2 * i + 1; struct run t; if (k >= nheap) return; if (k + 1 < nheap && heap[k + 1].count > heap[k].count) k++; if (heap[k].count <= heap[i].count) return; t = heap[i]; heap[i] = heap[k]; heap[k] = t; i = k; } }
static int larger(const void *a, const void *b) { const struct move *x = a, *y = b; if (x->whole != y->whole) return y->whole - x->whole; return x->count < y->count ? 1 : x->count > y->count ? -1 : x->from < y->from ? -1 : x->from > y->from; }
static int sooner(const void *a, const void *b) { const struct move *x = a, *y = b; u32 p = x->from + x->piece, q = y->from + y->piece; return p < q ? -1 : p > q; }
static void places(void)
{
	u32 b, s, i, n = nmv; u64 want = 0, is = 0; u8 *m = need(malloc(map_size())); memcpy(m, map, map_size());
	for (i = 0; i < nmv; i++) {	/* a number in two sectors: if only one of the two is written it must be right as well. So one half of it stays as it is */
		struct move *v = &mv[i]; if (!v->half) continue;
		for (b = v->from & 65535; b < limit && v->count <= limit - b; b += 65536) { for (s = 0; s < v->count && !bit(m, b + s); s++) ; if (s < v->count) continue; for (s = 0; s < v->count; s++) set(m, b + s); v->to = b; v->half = 2; to_do += v->count; break; } }
	for (b = 0; b < limit; b = s + 1) { for (s = b; s < limit && !bit(m, s); s++) ; if (s > b) { if (!(nheap & 4095)) heap = need(realloc(heap, (nheap + 4096) * sizeof *heap)); heap[nheap++] = (struct run){ b, s - b }; is += s - b; } }
	free(m); for (i = 0; i < nmv; i++) if (mv[i].half != 2) want += mv[i].count; if (want > is) no("There are more files on it than would fit: %llu MB more.", (unsigned long long)((want - is) * bs / 1000000 + 1));
	for (i = nheap / 2; i-- > 0; ) sink(i);
	qsort(mv, nmv, sizeof *mv, larger);
	for (i = 0; i < n; i++) {	/* those first that should stay whole, then the big ones; one that fits nowhere in one piece is cut */
		struct move m = mv[i]; u32 left = m.count, off = 0; if (m.half == 2) continue;
		while (left) {
			u32 k = heap[0].count < left ? heap[0].count : left; if (!k || (m.whole == 2 && k < left)) no("Its free space is in too many small pieces."); if (off && nmv == room) mv = need(realloc(mv, (room = room * 2) * sizeof *mv));
			{ struct move *w = off ? &mv[nmv++] : &mv[i]; *w = m; w->piece = off; w->count = k; w->to = heap[0].start; if (off) w->half = 0; }
			heap[0].start += k; heap[0].count -= k; sink(0); off += k; left -= k; to_do += k;
		}
	}
	free(heap); qsort(mv, nmv, sizeof *mv, sooner);
}
static struct move *find(u32 from) { u32 a = 0, b = nmv; while (a < b) { u32 m = (a + b) / 2; if (mv[m].from + mv[m].piece < from) a = m + 1; else b = m; } return a < nmv && mv[a].from == from && !mv[a].piece ? &mv[a] : NULL; }
/* 3: the eight extents of a list, with the new places in it */
static int dry, stage; static u32 split;	/* stage: 0 the files, 1 the volume's own; split: lists that have to be written alone */
static int point(u8 *e, u32 id)
{
	u8 t[64] = { 0 }; int i, n = 0, any = 0, cut = 0; if ((id >= EXTENTS && id <= ATTRS) != stage) return 0;
	for (i = 0; i < 8; i++) {
		u32 s = b32(e + 8 * i), c = b32(e + 8 * i + 4); struct move *m; if (!c) break;
		if (s + c <= limit) { if (n < 8) { p32(t + 8 * n, s); p32(t + 8 * n + 4, c); } n++; continue; }
		if (!(m = find(s))) no(DAMAGED); any = 1; if (m->half == 1) { alone = 1; split += dry; }
		for (; m < mv + nmv && m->from == s; m++, n++) if (cut |= !!m->piece, n < 8) { p32(t + 8 * n, m->to); p32(t + 8 * n + 4, m->count); }
	}
	if (n > 8) no("Its free space is in too many small pieces."); if (cut && over(e)) { alone = 1; split += dry; } if (dry || !any) return 0; memcpy(e, t, 64); return 1;
}

/* the map of used blocks */
static void save_map(const u8 *m) { struct file *f = which(ALLOC); u32 a, z = map_size(); for (a = 0; a < z; a += CHUNK) io(f, (u8 *)m + a, z - a < CHUNK ? z - a : CHUNK, a, 1); }
static void save_all(const u8 *m) { struct file *f = which(ALLOC); u64 a, e = (u64)have(f) * bs; u8 *n = need(calloc(1, CHUNK)); save_map(m); for (a = map_size(); a < e; a += CHUNK) io(f, n, e - a < CHUNK ? e - a : CHUNK, a, 1); free(n); }	/* and nothing past the volume's end */
static void undo(void) { int c = changed; changed = 0; if (c == 1) { save_map(first); fsync(fd); } }	/* before any file was pointed elsewhere: as it was */

/* 2: the copies */
static u64 sum(const u8 *b, size_t n, u64 h) { u32 x = h >> 32, y = h, w; for (; n >= 4; n -= 4, b += 4) { memcpy(&w, b, 4); x += w + 0x9e3779b9; y = (y << 5 | y >> 27) ^ x; } return (u64)x << 32 | y; }
static void tell(u64 more) { static int was = -1; int p; done += more; p = to_do ? done * 100 / (2 * to_do) : 100; if (p != was) { printf("PROGRESS %d\n", was = p > 100 ? 100 : p); fflush(stdout); } }
static void copy(int id)
{
	u8 *b = need(malloc(CHUNK)); u32 i, k, n, since = 0;
	for (i = 0; i < nmv; i++) { struct move *m = &mv[i]; if (m->own != id) continue; m->sum = 0;
		for (k = 0; k < m->count; k += n) { n = CHUNK / bs; if (n > m->count - k) n = m->count - k; get(b, (size_t)n * bs, (u64)(m->from + m->piece + k) * bs); m->sum = sum(b, (size_t)n * bs, m->sum); put(b, (size_t)n * bs, (u64)(m->to + k) * bs); tell(n); since += n;
			if ((u64)since * bs >= 64 * MIB) { flush(); posix_fadvise(fd, 0, 0, POSIX_FADV_DONTNEED); since = 0; } } }
	flush(); posix_fadvise(fd, 0, 0, POSIX_FADV_DONTNEED); ioctl(fd, BLKFLSBUF, 0);	/* (so that what is compared comes from the disk itself) */
	for (i = 0; i < nmv; i++) { struct move *m = &mv[i]; u64 h = 0; if (m->own != id) continue;
		for (k = 0; k < m->count; k += n) { n = CHUNK / bs; if (n > m->count - k) n = m->count - k; get(b, (size_t)n * bs, (u64)(m->to + k) * bs); h = sum(b, (size_t)n * bs, h); tell(n); }
		if (h != m->sum) no("A copy that was read back is different. This disk isn't to be trusted."); }
	free(b);
}

static void shrink(u64 mib)
{
	u64 size = mib * MIB; u8 *m; u32 b, i, z = map_size(), used = 0; struct file *f; struct move *j; int small;
	if (size > length || size < 64 * MIB) no("That isn't smaller."); small = size == length || (volume < length && size >= volume);	/* small: it is already, and only what an earlier run left is put right */
	last = small ? total : size / bs; limit = small ? total : (size - 1024) / bs; if (!small && total <= limit) no("That isn't smaller.");
	f = which(ALLOC); if (have(f) < f->blocks || have(which(EXTENTS)) < which(EXTENTS)->blocks) no("Its free space is in too many small pieces."); if (f->size < z) no(DAMAGED);
	map = need(malloc(z)); mine = need(calloc(1, z)); io(f, map, z, 0, 0); tree(which(EXTENTS), extents, more); for (i = 0; i < 5; i++) if (have(&own[i]) != own[i].blocks) no(DAMAGED);
	all(count); for (b = 0; b < total; b++) used += bit(map, b);
	if (used != total - spare) {	/* blocks that are marked as used but are nobody's, or the volume's last ones that aren't marked: left by a run that was cut off. The header knows the right number */
		u32 head = 1535 / bs + 1, tail = (volume - 1024) / bs; if (tail > total - 1) tail = total - 1;
		for (b = head; b < tail; b++) if (!bit(mine, b)) map[b >> 3] &= ~(128 >> (b & 7));
		for (; b < total; b++) set(map, b);
		for (used = b = 0; b < total; b++) used += bit(map, b);
		if (used != total - spare) no(DAMAGED);
	}
	free(mine); if (small) { save_all(map); put(vh, 512, size - 1024); flush(); printf("DONE\n"); return; }
	places(); dry = 1; stage = 0; all(point); stage = 1; all(point); dry = alone = 0;	/* (up to here nothing was written) */ fprintf(stderr, "ppc-shrink: %u pieces to move, %u lists to be written alone\n", nmv, split);
	if (jib && journal + journal_blocks > limit && (!(j = find(journal)) || j->count < journal_blocks)) no(DAMAGED);
	first = need(malloc(z)); memcpy(first, map, z); for (i = 0; i < nmv; i++) for (b = 0; b < mv[i].count; b++) set(map, mv[i].to + b);
	signal(SIGINT, SIG_IGN); signal(SIGTERM, SIG_IGN); signal(SIGHUP, SIG_IGN); signal(SIGPIPE, SIG_IGN); changed = 1; save_map(map); flush(); copy(0);
	if (jib) {	/* the journal's place is written down in a block of its own, too */
		u8 h[512]; u32 at = (j = find(jib)) ? j->to : jib; get(h, 512, (u64)at * bs); if ((j = find(journal))) { p64(h + 36, (u64)j->to * bs); put(h, 512, (u64)at * bs); flush(); } p32(vh + 12, at); }
	changed = 2; stage = 0; tree(which(CATALOG), catalog, point); tree(which(EXTENTS), extents, point); tree(which(ATTRS), attributes, point); flush();
	copy(CATALOG); copy(ATTRS); copy(STARTUP); copy(ALLOC); stage = 1; tree(which(EXTENTS), extents, point); flush(); copy(EXTENTS); for (i = 0; i < 5; i++) point(vh + own[i].at + 16, own[i].id);
	/* 4: the last step. What lay past the end is out of the volume now, and what was cut there is free */
	m = need(calloc(1, z)); memcpy(m, map, (limit + 7) / 8); for (b = limit; b < ((limit + 7) & ~7U) && b < total; b++) m[b >> 3] &= ~(128 >> (b & 7));
	for (i = 0; i < nmv; i++) for (b = mv[i].from + mv[i].piece; b < limit && b < mv[i].from + mv[i].piece + mv[i].count; b++) m[b >> 3] &= ~(128 >> (b & 7));
	for (b = limit; b < last; b++) set(m, b); for (used = b = 0; b < last; b++) used += bit(m, b); p32(vh + 44, last); p32(vh + 48, last - used); if (b32(vh + 52) >= limit) p32(vh + 52, 0);
	put(vh, 512, 1024); flush(); put(vh, 512, size - 1024); put(vh, 512, length - 1024);	/* (the second header last: until the first one is written, one of the old lists may still be needed where it goes) */
	for (i = 0; i < 5; i++) if (own[i].id == ALLOC) { own[i].n = 0; add(&own[i], vh + own[i].at + 16); } save_all(m); flush(); changed = 0; printf("DONE\n");
}
int main(int c, char **v)
{
	look = c == 3 && !strcmp(v[1], "--look");
	if (c != 3) { fprintf(stderr, "ppc-shrink --look VOLUME | VOLUME MIB\n"); return 2; }
	open_volume(v[look ? 2 : 1]); if (look) printf("size %llu\nleast %llu\n", (unsigned long long)(length / MIB), (unsigned long long)(((u64)(total - spare) * bs + MIB - 1) / MIB)); else shrink(strtoull(v[2], NULL, 10)); return 0;
}
