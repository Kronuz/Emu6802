/******************************************************************
Las rutinas de manejo de memoria protegida, en este archivo, 
utilizadas por el simulador	Emu6802 por Germán Méndez Bravo, 
estan basadas en el código de distribucion libre de Kendall 
Bennett y Brian Hook.
*******************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <conio.h>
#include <dos.h>
#include "dpmi.h"

//
// Manejo de errores en las llamadas al MODO PROTEGIDO.
//
void DPMI_Error(char *msg)
{
	fprintf(stderr,"%s\n", msg);
	exit(1);
}

void DPMI_allocRealSeg(int size,int *sel,int *r_seg)
{
	union REGS r;

	r.w.ax = 0x100;
	r.w.bx = (size + 0xF) >> 4;
	int386(0x31, &r, &r);
	if (r.w.cflag)
		DPMI_Error("ERROR ejecutando DPMI_allocRealSeg");
	*sel = r.w.dx;
	*r_seg = r.w.ax;
}

void DPMI_freeRealSeg(unsigned sel)
{
	union REGS r;

	r.w.ax = 0x101;
	r.w.dx = sel;
	int386(0x31, &r, &r);
}

int DPMI_int86(int intno, RMREGS *in, RMREGS *out)
{
	_RMREGS         rmregs;
	union REGS      r;
	struct SREGS    sr;

	memset(&rmregs, 0, sizeof(rmregs));
	IN(ax); IN(bx); IN(cx); IN(dx); IN(si); IN(di);

	segread(&sr);
	r.w.ax = 0x300;
	r.h.bl = intno;
	r.h.bh = 0;
	r.w.cx = 0;
	sr.es = sr.ds;
	r.x.edi = (unsigned)&rmregs;
	int386x(0x31, &r, &r, &sr);

	OUT(ax); OUT(bx); OUT(cx); OUT(dx); OUT(si); OUT(di);
	out->x.cflag = rmregs.flags & 0x1;
	return out->x.ax;
}

int DPMI_int86x(int intno, RMREGS *in, RMREGS *out, RMSREGS *sregs)
{
	_RMREGS         rmregs;
	union REGS      r;
	struct SREGS    sr;

	memset(&rmregs, 0, sizeof(rmregs));
	IN(ax); IN(bx); IN(cx); IN(dx); IN(si); IN(di);
	rmregs.es = sregs->es;
	rmregs.ds = sregs->ds;

	segread(&sr);
	r.w.ax = 0x300;
	r.h.bl = intno;
	r.h.bh = 0;
	r.w.cx = 0;
	sr.es = sr.ds;
	r.x.edi = (unsigned)&rmregs;
	int386x(0x31, &r, &r, &sr);

	OUT(ax); OUT(bx); OUT(cx); OUT(dx); OUT(si); OUT(di);
	sregs->es = rmregs.es;
	sregs->cs = rmregs.cs;
	sregs->ss = rmregs.ss;
	sregs->ds = rmregs.ds;
	out->x.cflag = rmregs.flags & 0x1;
	return out->x.ax;
}
int DPMI_int86x_full(int intno, _RMREGS *in)
{
	union REGS      r;
	struct SREGS    sr;

	segread(&sr);
	r.w.ax = 0x300;
	r.h.bl = intno;
	r.h.bh = 0;
	r.w.cx = 0;
	sr.es = sr.ds;
	r.x.edi = (unsigned)in;
	int386x(0x31, &r, &r, &sr);
	return in->eax;
}

int DPMI_allocSelector(void)
{
	int         sel;
	union REGS  r;

	r.w.ax = 0;
	r.w.cx = 1;
	int386(0x31, &r, &r);
	if (r.x.cflag)
		DPMI_Error("ERROR ejecutando DPMI_allocSelector()");
	sel = r.w.ax;

	r.w.ax = 9;
	r.w.bx = sel;
	r.w.cx = 0x8092;
	int386(0x31, &r, &r);
	return sel;
}

long DPMI_mapPhysicalToLinear(long physAddr,long limit)
{
	union REGS  r;

	r.w.ax = 0x800;
	r.w.bx = physAddr >> 16;
	r.w.cx = physAddr & 0xFFFF;
	r.w.si = limit >> 16;
	r.w.di = limit & 0xFFFF;
	int386(0x31, &r, &r);
	if (r.x.cflag)
		DPMI_Error("ERROR ejecutando DPMI_mapPhysicalToLinear");
	return ((long)r.w.bx << 16) + r.w.cx;
}

void DPMI_setSelectorBase(int sel,long linAddr)
{
	union REGS  r;

	r.w.ax = 7;
	r.w.bx = sel;
	r.w.cx = linAddr >> 16;
	r.w.dx = linAddr & 0xFFFF;
	int386(0x31, &r, &r);
	if (r.x.cflag)
		DPMI_Error("ERROR ejecutando DPMI_setSelectorBase");
}

void DPMI_setSelectorLimit(int sel,long limit)
{
	union REGS  r;

	r.w.ax = 8;
	r.w.bx = sel;
	r.w.cx = limit >> 16;
	r.w.dx = limit & 0xFFFF;
	int386(0x31, &r, &r);
	if (r.x.cflag)
		DPMI_Error("ERROR ejecutando DPMI_setSelectorLimit");
}
