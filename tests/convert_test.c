#include "convert.h"
#include "image.h"
#include <Files.h>
#include <Errors.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
static unsigned char output[143360];
static long written;
static int temporary, destination, opened, failures;
static int same(const unsigned char *name,const char *plain)
{ return name[0]==strlen(plain) && !memcmp(name+1,plain,name[0]); }
OSErr FSMakeFSSpec(short vol,long dir,const unsigned char *name,FSSpec *spec)
{ spec->vRefNum=vol;spec->parID=dir;memcpy(spec->name,name,name[0]+1);
  return (same(name,"MacADTPro Converting") ? temporary : destination) ? noErr : fnfErr; }
OSErr FSpCreate(const FSSpec *spec,unsigned long creator,unsigned long type,short script)
{ (void)creator;(void)type;(void)script;assert(same(spec->name,"MacADTPro Converting"));temporary=1;written=0;return 0; }
OSErr FSpOpenDF(const FSSpec *spec,short mode,short *ref)
{ assert(same(spec->name,"MacADTPro Converting") && mode==fsRdWrPerm);*ref=1;opened=1;return 0; }
OSErr FSWrite(short ref,long *count,const void *data)
{ assert(ref==1 && opened && *count==4096 && written+*count<=(long)sizeof(output));
  if (failures) return -34;
  memcpy(output+written,data,*count);written+=*count;return 0; }
OSErr FSClose(short ref) { assert(ref==1 && opened);opened=0;return 0; }
OSErr FSpRename(const FSSpec *spec,const unsigned char *name)
{ assert(temporary && !destination && same(spec->name,"MacADTPro Converting") && same(name,"GAME.dsk"));
  temporary=0;destination=1;return 0; }
OSErr FSpDelete(const FSSpec *spec)
{ assert(temporary && same(spec->name,"MacADTPro Converting"));temporary=0;return 0; }
unsigned char imageOpen(const ImageFolder *folder,const unsigned char *name,DiskImage *image)
{ (void)folder;assert(same(name,"GAME.WOZ"));image->ref=1;image->blocks=280;return 0; }
OSErr imageClose(DiskImage *image) { image->ref=0;return 0; }
OSErr imageRead(DiskImage *image,unsigned short start,unsigned short blocks,unsigned char *data)
{ unsigned i;assert(image->ref && blocks==8 && start%8==0);
  for(i=0;i<4096;i++)data[i]=(unsigned char)((start/8)*17+(i/256)*11+i);
  return 0; }
int main(void)
{
 ImageFolder folder={0};unsigned char name[]={8,'G','A','M','E','.','W','O','Z'};
 unsigned char dest[32];OSErr macError;unsigned t,b,i;
 assert(!convertWozToDsk(&folder,name,dest,&macError));
 assert(same(dest,"GAME.dsk") && destination && !temporary && !opened && written==sizeof(output));
 for(t=0;t<35;t++)for(b=0;b<8;b++)for(i=0;i<256;i++){
   static const unsigned char first[]={0,13,11,9,7,5,3,1};
   static const unsigned char second[]={14,12,10,8,6,4,2,15};
   unsigned char a=(unsigned char)(t*17+(b*512/256)*11+i);
   unsigned char c=(unsigned char)(t*17+((b*512+256)/256)*11+256+i);
   assert(output[t*4096+first[b]*256+i]==a);
   assert(output[t*4096+second[b]*256+i]==c);
 }
 assert(convertWozToDsk(&folder,name,dest,&macError)==2 && destination && !temporary);
 destination=0;failures=1;
 assert(convertWozToDsk(&folder,name,dest,&macError)==3 && macError==-34);
 assert(!temporary && !destination && !opened);
 puts("WOZ conversion writes DOS sector order, refuses overwrite, and removes failed output");
 return 0;
}
