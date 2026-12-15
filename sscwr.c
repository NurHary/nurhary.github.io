#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>
#include <stddef.h>


//~ SEGMENT: SSCWR OBJECT / ATTRIBUTE

typedef struct {
	float margin, padding;
}sscwrposconf;

typedef struct {
	sscwrposconf pos;
	float fontszs;
}ttmplt;

typedef struct {
	sscwrposconf pos;
	float fontszs;
}theader;

typedef enum {
	SLT_UNORDERED, // default
	SLT_ORDERED
}SSCWR_LISTTYPE;

typedef struct{
	sscwrposconf pos;
	SSCWR_LISTTYPE type;
	float fontszs;
}tlist;

typedef struct {
	theader header[10];
	ttmplt tmplt[10];
	tlist list[10];
	char title[128];
	char headerl[128];
	char headerr[128];
	char headerc[128];
	char footerl[128];
	char footerr[128];
	char footerc[128];
	sscwrposconf pos;
}sscwrconfig; // LEFT OFF

//! GLOBAL VARIABLE STATIC sscwrconfig, DIPAKAI DALAM OPERASI
static sscwrconfig docsconfig;

//~ SEGMENT: SYSTEMS DATA STRUCTURE
typedef struct sscwr_context {
	int8_t outp; //? semisal nama: aha; dan ada 5 files, maka akan jadi: aha, aha1, aha2, aha3, aha4.
	int8_t temp;
	uint8_t comp: 1;
	uint8_t link: 1;
	uint8_t igno: 1;
}sscwr_context;

typedef struct {
	size_t cur, line;
}lineloc;

#define NBUFSIZE 64
#define CBUFSIZE 512


//~ SEGMENT: STRING 8: STRING FOR HANDLING FILE NAME AND EXTENSIONS

typedef struct {
	char* str;
	int8_t count;
	int8_t offset;
}s8;

s8
s8_new(char* c){
	size_t len = strlen(c);
	s8 ret = {.offset= 0, .count = len}; // WITHOUT THE \0
	ret.str = c;
	return ret;
}

void
s8_slices(s8* s, int l, int r){
	s->offset += l;
	s->count -= l+r;
}

s8
s8_split(s8* s, char sep){
	int8_t falloff = s->offset;
	int8_t fallcunt = s->count;
	while(s->count){
		if (s->str[s->offset] == sep){
			break;
		}
		s8_slices(s, 1, 0);
	}
	if (s->count == 0){
		s->count = fallcunt;
		s->offset = falloff;
		return (s8){0}; //? BASICALLY NO OP
	}
	
	s8 ret  = (s8){.str = s->str, .offset = s->offset + 1, .count = s->count - 1};
	s->count = s->offset;
	s->offset = falloff;
	return ret;
}

s8
s8_csplit(s8 s, char sep){
	int8_t falloff = s.offset;
	int8_t fallcunt = s.count;
	while(s.count){
		if (s.str[s.offset] == sep){
			break;
		}
		s8_slices(&s, 1, 0);
	}
	if (s.count == 0){
		return (s8){0}; //? BASICALLY NO OP
	}
	
	s8 ret  = (s8){.str = s.str, .offset = s.offset + 1, .count = s.count - 1};
	return ret;
}

//~ SEGMENT: S16: STRING FOR HANDLING FILE READ BUFFER

typedef struct{
	char* str;
	size_t count, offset;
	const size_t  cap;
}s16;

s16
s16_new(char* c){
	size_t len = strlen(c);
	s16 ret = {.offset= 0, .count = len, .cap = len + 1}; // WITHOUT THE \0
	ret.str = c;
	return ret;
}

void
s16_slices(s16* s, int l, int r){
	s->offset += l;
	s->count -= l+r;
}

void
s16_trim(s16* s){
	while(s->count && isspace(s->str[s->offset]))
		s16_slices(s, 1, 0);
	while(s->count && (isspace(s->str[s->offset + s->count - 1]) || s->str[s->offset + s->count - 1]=='\0'))
		s16_slices(s, 0, 1);
}

s16
s16_split(s16* s, char sep){
	int8_t falloff = s->offset;
	int8_t fallcunt = s->count;
	while(s->count){
		if (s->str[s->offset] == sep){
			break;
		}
		s16_slices(s, 1, 0);
	}
	if (s->count == 0){
		s->count = fallcunt;
		s->offset = falloff;
		return (s16){0}; //? BASICALLY NO OP
	}
	
	s16 ret  = (s16){.str = s->str, .offset = s->offset + 1, .count = s->count - 1};
	s->count = s->offset;
	s->offset = falloff;
	return ret;
}

s16
s16_csplit(s16 s, char sep){
	int8_t falloff = s.offset;
	int8_t fallcunt = s.count;
	while(s.count){
		if (s.str[s.offset] == sep){
			break;
		}
		s16_slices(&s, 1, 0);
	}
	if (s.count == 0){
		return (s16){0}; //? BASICALLY NO OP
	}
	
	s16 ret  = (s16){.str = s.str, .offset = s.offset + 1, .count = s.count - 1};
	return ret;
}

//! Function To Get / move s16 offset and count to get between st and en
int /// int determines if success, 1 success 0 non success
s16_gobetween(s16* s, char st, char en){
	
}

int /// return fallback count
s16_readtill(s16* s, char tgt){
	int i = s->offset;
	while (i < s->count){
		if (s->str[i] == tgt){
			size_t ret = s->count;
			s->count = i - s->offset;
			return ret;
		}
		++i;
	}
	return 0;
	
}



void
s16_reset(s16* s){
	s->offset = 0; s->count = s->cap;
}

//~ SEGMENT: HASHMAP

typedef void (*scwroperations)(char*, int); /// FUNCTION POINTER TO HANDLES

typedef struct {
	scwroperations func;
	uint32_t hash;
	uint8_t isfilled : 1;
}hashnodes;

//? QUICK DESIGN.... USE OPEN ADDRESSING I GUESS
typedef struct {
	hashnodes* node;
	int32_t count, mod, cap;
}hashmap;

typedef enum { RLEFT, RRIGHT } LYMEM_ROTATION_DIRECTION;
//? OLD IMPLEMENTATION OF MINE
void
lymemrev(void* d, const size_t n) {
  unsigned char t;
  unsigned char* p = d;
  for (size_t i = 0; i < n / 2; ++i) {
    t = p[i];
    p[i] = p[n - 1 - i];
    p[n - 1 - i] = t;
  }
}

void
lymemrot(void* s, size_t szs, LYMEM_ROTATION_DIRECTION rt, size_t val) {
  if (szs == 0)
    return;
  val %= szs;
  if (val == 0)
    return;
	
  if (rt == RLEFT) {
    lymemrev(s, val);
    lymemrev(s + val, szs - val);
    lymemrev(s, szs);
  } else {
    lymemrev(s, szs - val);
    lymemrev(s + szs - val, val);
    lymemrev(s, szs);
  }
}

//? Murmurhash i implement on another projects
uint32_t
____hashfunction(char* s, size_t len) {
	uint32_t Seed = 0x091190, C1 = 0xcc9e2d51, C2 = 0x1b873593, N = 0xe6546b64;
  uint8_t M = 5, R1 = 15, R2 = 13;
  int32_t tv = len / 4, *Chunks = (int32_t*)s;
  int32_t hash = Seed, k;
  for (int i = 0; i < tv; ++i) {
    k = Chunks[i];
    k *= C1;
    lymemrot((void*)&k, sizeof(k), RLEFT, R1);
		
    hash ^= k;
    lymemrot((void*)&hash, sizeof(hash), RLEFT, R2);
    hash = (hash * M) + N;
  }
	
  const uint8_t* t = (uint8_t*)s + tv * 4;
  k = 0;
	
  switch (len & 3) { // equal as % 4
		case 3:
    k ^= t[2] << 16;
		case 2:
    k ^= t[1] << 8;
		case 1:
    k ^= t[0];
    k *= C1;
    lymemrot((void*)&k, sizeof(k), RLEFT, R1);
    k *= C2;
    hash ^= k;
  }
  hash ^= len;
	hash ^= hash >> 16;
  hash *= 0x85ebca6b;
  hash ^= hash >> 13;
  hash *= 0xc2b2ae35;
  hash ^= hash >> 16;
	
	fprintf(stderr, "HASH FUNCTION: %.*s : %u\n", len, s, hash);
	
  return hash;
}

hashmap
hashmap_new(hashnodes* buff, int32_t mod, int32_t cap){
	hashmap ret = (hashmap){buff, 0, mod, cap};
	return ret;
}

void
hashmap_insert(hashmap* hashmap, char* name, scwroperations func){
	if (hashmap->count >= hashmap->cap){
		fprintf(stderr, "LOG FATAL: ABORT NOT ENOUGH SIZE FOR HASHMAP STORING\n");
		exit(1);
	}
	
	uint32_t hash = ____hashfunction(name, strlen(name));
	hashnodes iv = (hashnodes){func=func, .hash=hash, .isfilled = 1};
	fprintf(stderr, "MASUK HASH: %u\n", iv.hash);
	
	uint32_t hi = hash % hashmap->mod;
	for (size_t i = 0; i < hashmap->cap; ++i){
		size_t idx = (hi + i) % hashmap->cap;
		
		if (!hashmap->node[idx].isfilled){
			hashmap->node[idx] = iv;
			++hashmap->count;
			return;
		}
	}
}

hashnodes*
hashmap_access(hashmap* hashmap, s16* name){
	uint32_t hash = ____hashfunction(name->str + name->offset, name->count);
	uint32_t hi = hash % hashmap->mod;
	for (size_t i = 0; i < hashmap->cap; ++i){
		size_t idx = (hi + i) % hashmap->cap;
		
		if (!hashmap->node[idx].isfilled){
			if (hashmap->node[idx].hash == hash) return &hashmap->node[idx];
		}
	}
	
}

scwroperations
hashmap_accessfunc(hashmap* hashmap, s16* name){
	uint32_t hash = ____hashfunction(name->str + name->offset, name->count);
	uint32_t hi = hash % hashmap->mod;
	for (size_t i = 0; i < hashmap->cap; ++i){
		size_t idx = (hi + i) % hashmap->cap;
		
		if (hashmap->node[idx].isfilled){
			if (hashmap->node[idx].hash == hash) {
				return hashmap->node[idx].func;
			}
		}
	}
	
	
}




//~ SEGMENT: SCWR FUNCTION OPERATIONS
void
scwrp_title(char* bufs, int bszs){}

void
scwrp_pageheaderL(char* bufs, int bszs){}

void
scwrp_pageheaderR(char* bufs, int bszs){}

void
scwrp_pageheaderC(char* bufs, int bszs){}

void
scwrp_pagefooterL(char* bufs, int bszs){}

void
scwrp_pagefooterR(char* bufs, int bszs){}

void
scwrp_pagefooterC(char* bufs, int bszs){}

void //! ./h1.. dst
scwrp_header(char* bufs, int bszs){}

void //! ./t1..dst
scwrp_textplate(char* bufs, int bszs){}

void // ./l
scwrp_list(char* bufs, int bszs){}

void
scwrp_start(char* bufs, int bszs){}

void
scwrp_end(char* bufs, int bszs){}

void
scwrp_set(char* bufs, int bszs){
	fprintf(stderr, "PANGGLAN ALAM DARI SETTTTTT\n");
}

void
scwrp_create(char* bufs, int bszs){}

void
scwrp_sep(char* bufs, int bszs){}


//~ SEGMENT: GLOBAL VARIABLES
static sscwr_context context = {0};

static hashnodes gnodes[32] = {0};
static hashmap ghashmap;

void
init_hashmap(){
	docsconfig = (sscwrconfig){0};
	ghashmap = hashmap_new(gnodes, 16, 32);  // 8 seperations / modulo, and 32 capacity
	hashmap_insert(&ghashmap, "title", &scwrp_title);
	hashmap_insert(&ghashmap, "pageheaderl", &scwrp_pageheaderL);
	hashmap_insert(&ghashmap, "pageheaderr", &scwrp_pageheaderR);
	hashmap_insert(&ghashmap, "pageheaderc", &scwrp_pageheaderC);
	hashmap_insert(&ghashmap, "pagefooterl", &scwrp_pagefooterL);
	hashmap_insert(&ghashmap, "pagefooterr", &scwrp_pagefooterR);
	hashmap_insert(&ghashmap, "pagefooterc", &scwrp_pagefooterC);
	hashmap_insert(&ghashmap, "h", &scwrp_header);
	hashmap_insert(&ghashmap, "t", &scwrp_textplate);
	hashmap_insert(&ghashmap, "l", &scwrp_list);
	hashmap_insert(&ghashmap, "start", &scwrp_start);
	hashmap_insert(&ghashmap, "end", &scwrp_end);
	hashmap_insert(&ghashmap, "set", &scwrp_set);
	hashmap_insert(&ghashmap, "create", &scwrp_create);
	hashmap_insert(&ghashmap, "sep", &scwrp_sep);
}

void
clearhashnodes(){
	memset(gnodes, 0, sizeof(hashnodes)*32);
}

//~ SEGMENT: OPERATION

int
read_template(sscwrconfig* conf, s8* file){
	FILE* fptr;
	fptr = fopen(file->str, "r");
	if (fptr == NULL){
		fprintf(stderr, "LOG FATAL: TIDAK DAPAT MENEMUKAN TEMPLATE FILE: %s\n", file->str);
		exit(1);
	}
	
	char buf[128] = {0};
	scwroperations func;
	
	while(fgets(buf, 128, fptr) != NULL){
		s16 reader = s16_new(buf);
		s16_trim(&reader);
		fprintf(stderr, "DEBUG: %.*s\n", (int)reader.count, reader.str + reader.offset);
		if (reader.str[reader.offset] == '.' && reader.str[reader.offset + 1] == '/'){
			s16_slices(&reader, 2, 0);
			size_t fallcnt = s16_readtill(&reader, '(');
			if (fallcnt){
				
			}
			s16_trim(&reader); // JAGA, JAGA
			fprintf(stderr, "FUNGSI: %.*s\n", reader.count, reader.str + reader.offset);
			func = hashmap_accessfunc(&ghashmap, &reader);
			reader.count = fallcnt; // reset back positions
			func(NULL, 0); // THIS WHERE I LEFT BTW
			
		}
		
	}
}

int
read_document(){
}

int
write_document(){
}

int
fileoperation(int argc, char** argv, int* ibuf, int ibufcnt){
	
	// file opration terdiri dari tiga hal: 
	// 1. print nilai dulu serta konfirmasi
	// 2. scanning template dan input file
	// 3. write files
	
	fprintf(stderr,"\n\n");
	if (context.outp){
		fprintf(stderr, "OUTPT FILE BTW: [%d] %s\n", context.outp, argv[context.outp]);
	}
	if (context.temp){
		fprintf(stderr, "TEMPL FILE BTW: [%d] %s\n", context.temp, argv[context.temp]);
	}
	for (int i = 0; i < ibufcnt; ++i){ 
		fprintf(stderr, "INPUT FILE BTW: [%d] %s\n", ibuf[i], argv[ibuf[i]]);
	}
	
	int conf;
	if (!context.igno){
		printf("\n\nCONFIRM WITH THOSE CONFIGURATION? (y/n): ");
		conf = fgetc(stdin);
	} else conf = 'y';
	if (conf == 'y') fprintf(stderr, "PROSES DILANJUTKAN\n");
	else {
		fprintf(stderr, "PROSES DIBATALKAN\n");
		exit(1);
	}
	if (conf && !context.igno){
		conf = 0; fgetc(stdin);
	}
	
	if (context.temp){
		s8 templatefiles = s8_new(argv[context.temp]);
		s8 templateext = s8_csplit(templatefiles,'.' );
		templatefiles.count += templateext.count;
		
		fprintf(stderr, "TEMP: %.*s\n", (int)templatefiles.count,templatefiles.str + templatefiles.offset );
		
		if ((templateext.str == NULL || strcmp(templateext.str + templateext.offset, "ltd")!=0) && !context.igno){
			printf("LOG WARN: Format File Bukan .ltd (lyra template document), apakah yakin dilanjutkan? (y/n): ");
			conf = fgetc(stdin);
			if (conf == 'y')fprintf(stderr, "\n\nPROSES DILANJUTKAN\n");
			else {
				fprintf(stderr, "\n\nPROSES DIBATALKAN: FILE TEMPLATE BUKAN EXTANSION DARI ltd\n");
				exit(1);
			}
		}
		
		if (conf && !context.igno){
			conf = 0; fgetc(stdin);
		}
		
		fprintf(stderr, "\n\nREADING TEMPLATE\n");
		read_template(&docsconfig, &templatefiles);
	}
	
	
}


int
main(int argc, char** argv){
	init_hashmap();
	//? INIT
	int intbuf[NBUFSIZE] = {0};
	memset(intbuf, 0, NBUFSIZE * sizeof(int));
	int ibufit = 0;
	
	//? ARG PARSER
	if (argc == 1){
		fprintf(stderr, "Masukkan File Yang Ingin Di Ubah Jadi HTML");
		return 1;
	}
	for (int i = 1; i < argc; ++i){
		//? THIS THINGS IS SO SIMPLE IT ONLY SUPPORT "-" and not "--"
		if (argv[i][0] == '-'){
			int j = 1;
			int k = 0;
			size_t len = strlen(argv[i]);
			fprintf(stderr, "DIGITS: %d\n", len);
			while (j < len) {
				if (argv[i][j] == 'c') 
					context.comp = 1;
				else if (argv[i][j] == 'l') 
					context.link = 1; 
				else if (argv[i][j] == 'i') 
					context.igno = 1; 
				else if (argv[i][j] == 'o'){
					if (i + 1 + k > argc){
						fprintf(stderr, "LOG FATAL: TIDAK ADA FILE UNTUK OPSI OUTPUT\n");
						exit(1);
					}
					context.outp = i + 1 + k;
					k++;
				}else if (argv[i][j] == 't'){
					if (i + 1 + k > argc){
						fprintf(stderr, "LOG FATAL: TIDAK ADA FILE UNTUK OPSI TEMPLATE\n");
						exit(1);
					}
					context.temp = i + 1 + k;
					k++;
				}
				else{ 
					fprintf(stderr, "LOG WARN: \tOption yang dimasukkan tidak ada: %c\n", argv[i][j]);
					fprintf(stderr, "LOG WARN: \tLIST OPTION YANG ADA: (l)ink, (c)ompile, \n"
									"\t\t(t)emplate file (sertakan file setelah argumen ini),\n"
									"\t\tdan (o)utput file (sertakan file setelah argumen ini)\n");
				}
				++j;
			}
			i += k;
		} else {
			if (ibufit + 1 > NBUFSIZE){
				fprintf(stderr, "LOG FATAL: ABORT BUFFER INT FILE TELAH MENCAPAI BATAS");
			}
			intbuf[ibufit++] = i; /// stores count keberapa orang memasukkan files
		}
	}
	
	fileoperation(argc, argv, intbuf, ibufit);
	
}