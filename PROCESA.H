#ifndef __PROCESA_H
#define __PROCESA_H

#include <ctype.h>
#include <time.h>
#include <dos.h>
#include <stdio.h>
#include <conio.h>
#include <iostream.h>
#include <string.h>
#include <stdlib.h>
#include <malloc.h>
#include <assert.h>

#include "mnem.h"
#include "instlen.h"

void Procesa();

#define TRUE  1
#define FALSE 0

#define CC_Byte_Acarreo     0x01
#define CC_Sobreflujo       0x02
#define CC_Cero             0x04
#define CC_Negativo         0x08
#define CC_Interrupcion     0x10
#define CC_Nibble_Acarreo   0x20
#define CC_Reserved1        0x40
#define CC_Reserved2        0x80

#define HR  0x00000001
#define HS  0x00000002
#define IR  0x00000004
#define IS  0x00000008
#define NR  0x00000010
#define NS  0x00000020
#define ZR  0x00000040
#define ZS  0x00000080
#define VR  0x00000100
#define VS  0x00000200
#define CR  0x00000400
#define CS  0x00000800

#define CCq 0x00001000
#define VC  0x00002000
#define ZC  0x00004000
#define NC  0x00008000
#define IC  0x00010000
#define HC  0x00020000

#define CCa 0x10001000
#define CCb 0x20001000
#define CCm 0x30001000
#define CCx 0x40001000
#define CCt 0x50001000
#define VCa 0x10002000
#define VCb 0x20002000
#define VCm 0x30002000
#define VCx 0x40002000
#define VCt 0x50002000
#define ZCa 0x10004000
#define ZCb 0x20004000
#define ZCm 0x30004000
#define ZCx 0x40004000
#define ZCt 0x50004000
#define NCa 0x10008000
#define NCb 0x20008000
#define NCm 0x30008000
#define NCx 0x40008000
#define NCt 0x50008000
#define ICa 0x10010000
#define HCa 0x10020000
#define HCb 0x20020000
#define HCm 0x30020000
#define HCx 0x40020000
#define HCt 0x50020000

#define V6  0x00040000
#define V8  0x00080000
#define N9  0x00100000

#define MEMORIA 1
#define CODIGO  2
#define MICRO   3
#define MAX_BP 10

struct MEMO {
	int MemSize;
	char *Raw_mem;
};

struct MC6802 {
	unsigned short PC;  // Contador de programa
	unsigned short SP;  // Apuntador de Pila
	unsigned short IX;  // Registro indice
	unsigned char  A;   // Registro Acumulador A
	unsigned char  B;   // Registro Acumulador B
	unsigned char  CC;  // Registro de Codigo de condiciones
	unsigned short BUS_Direcciones;
	unsigned char  BUS_Datos;
};

struct BP {
	char usado;
	int offs;
};

void Reset();
void PortLink(int raton=0);

extern void Puertos();
extern  void ShowMouse(int mostrar);

extern struct MEMO Memoria;
extern struct MC6802 Micro;
extern struct BP BreakPoints[MAX_BP];

extern int Cambio;
extern int duper, duper2;
extern int Vista_memoria_Inicia;
extern int Vista_codigo_Inicia; 

extern int Vista_memoria;
extern unsigned short Vista_codigo;
extern int Vista_memoria_Alto;
extern int Vista_codigo_Alto;
extern long SpeedFactor;
extern int Ventana_Activa;
extern int EditaX, EditaY;
extern unsigned short Memoria_Offset;
extern char Memoria_LowHigh;
extern unsigned short CurrentPort;
extern char Puerto;
extern unsigned char DRA,DRB,DDRA,DDRB, CRA, CRB;

#if !defined(__COLORS)
#define __COLORS

enum COLORS {
	BLACK,          /* dark colors */
	BLUE,
	GREEN,
	CYAN,
	RED,
	MAGENTA,
	BROWN,
	LIGHTGRAY,
	DARKGRAY,       /* light colors */
	LIGHTBLUE,
	LIGHTGREEN,
	LIGHTCYAN,
	LIGHTRED,
	LIGHTMAGENTA,
	YELLOW,
	WHITE
};
#endif

void beep(int freq=440);

#define BLINK       128 /* blink bit */

#endif

