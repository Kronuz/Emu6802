/******************************************************************
Proposito: Manejo del interface de modo protegido.
þ void DPMI_allocRealSeg(int size,int *sel,int *r_seg)
þ void DPMI_freeRealSeg(unsigned sel)
þ int  DPMI_int86(int intno, RMREGS *in, RMREGS *out)
þ int  DPMI_int86x(int intno, RMREGS *in, RMREGS *out, RMSREGS *sregs)
þ int  DPMI_allocSelector(void)
þ long DPMI_mapPhysicalToLinear(long physAddr,long limit)
þ void DPMI_setSelectorBase(int sel,long linAddr)
þ void DPMI_setSelectorLimit(int sel,long limit)

Compilador: Watcom C/C++ 10.0 - 32 bits.

Las rutinas de manejo de memoria protegida, en este archivo, 
utilizadas por el simulador	Emu6802 por Germán Méndez Bravo, 
estan basadas en el código de distribucion libre de Kendall 
Bennett y Brian Hook.
*******************************************************************/

#ifndef __DPMI_H__
#define __DPMI_H__

// Estructuras para llamar interrupciones en modo real desde el DPMI
typedef struct {
	long    edi;
	long    esi;
	long    ebp;
	long    reserved;
	long    ebx;
	long    edx;
	long    ecx;
	long    eax;
	short   flags;
	short   es,ds,fs,gs,ip,cs,sp,ss;
} _RMREGS;

struct _RMWORDREGS {
	unsigned short ax, bx, cx, dx, si, di, cflag;
};

struct _RMBYTEREGS {
	unsigned char   al, ah, bl, bh, cl, ch, dl, dh;
};

typedef union {
	struct  _RMWORDREGS x;
	struct  _RMBYTEREGS h;
} RMREGS;
typedef struct {
	unsigned short  es;
	unsigned short  cs;
	unsigned short  ss;
	unsigned short  ds;
} RMSREGS;

#define IN(reg)     rmregs.e##reg = in->x.reg
#define OUT(reg)    out->x.reg = rmregs.e##reg

//
// El nombre de las funciones lo dice todo, no? :-)
//

void DPMI_allocRealSeg(int size,int *sel,int *r_seg);
void DPMI_freeRealSeg(unsigned sel);
int  DPMI_int86(int intno, RMREGS *in, RMREGS *out);
int  DPMI_int86x(int intno, RMREGS *in, RMREGS *out, RMSREGS *sregs);
int DPMI_int86x_full(int intno, _RMREGS *in);
int  DPMI_allocSelector(void);
long DPMI_mapPhysicalToLinear(long physAddr,long limit);
void DPMI_setSelectorBase(int sel,long linAddr);
void DPMI_setSelectorLimit(int sel,long limit);
#endif