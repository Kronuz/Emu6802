#include <dos.h>
#include <signal.h>

#include "dpmi.h"
#include "procesa.h"
#include "mc6802.h"

char bif;
int Muestra_Codigo_PC;
int MouseX=0, MouseY=0, MouseB=0;
int mostrando=FALSE;
int OldMouseX=0, OldMouseY=0, OldMouseB=0;
char COPYRIGHT[] = "Emu6802 v1.11á, Copyright^ 1999 German Mendez B. - Derechos reservados";
int PortNumber=1;
long Refresco=0x3000;
char buffer500[502];
int COL_FONDO=1;
char FUENTE_FNT[102]="SYSTEM.FNT";
char Splash_Screen[12]="SI";
unsigned short PIA_DRA=0x4000;
unsigned short PIA_CRA=0x4001;

unsigned short PIA_DRB=0x4002;
unsigned short PIA_CRB=0x4003;

int Numero_comas=FALSE;
char Numero_libre='0';
int MouseInstalled=0;
int Codigo_EditaX;
int Codigo_EditaY;
int Memoria_EditaX;
int Memoria_EditaY;

void flushkbd()
{
	*((unsigned short*)(0x41a))=*((unsigned short*)(0x41c));
}

int __kbhit()
{
	return (*((unsigned short*)(0x41a))==*((unsigned short*)(0x41c)))?0:1;
}

char __getch()
{
	REGS regs;
	regs.h.ah = 7;
	int386(0x21, &regs, &regs);
	return regs.h.al; 
}

void __ungetch(char c)
{
	unsigned short head=*((unsigned short*)(0x41a));
	unsigned short tail=*((unsigned short*)(0x41c));
	unsigned char *buff=(unsigned char *)(0x400);
	if(tail!=head-2) {
		*(buff+tail)=c;
		*(buff+tail+1)=0;
		tail+=2;
		if(tail>0x3d) tail=0x1e;
		*((unsigned short*)(0x41c))=tail;
	}
}

void gotoxy(int row, int col);
#pragma aux gotoxy =                \
	"xor    ebx,ebx"                \
	"mov    ah, 2"                  \
	"int    10h"                    \
	modify [eax ebx]                \
	parm [dl] [dh];

void LoadFont(char *fuente)
{
	int rseg=0;
	int sel=0;
	char head[4];
	FILE *arch=fopen(fuente,"rb");
	if(arch==0) {
		arch=fopen("SYSTEM.FNT","rb");
		if(arch==0) return;
		strcpy(FUENTE_FNT,"SYSTEM.FNT");
	}
	fread(head,1,4,arch);
	if(strncmp(head,"MC68",4)==0) {
		DPMI_allocRealSeg(0x1000,&sel,&rseg);
		if(sel==0||rseg==0) {
			fclose(arch);
			return;
		}
		fread((char *)(rseg<<4),1,256*16,arch);
		_RMREGS  regs;
		memset(&regs, 0, sizeof(regs));
		regs.eax = 0x1100;
		regs.ecx = 256;
		regs.edx = 0x0000;
		regs.ebx = 0x1000;
		regs.ebp = 0;
		regs.es  = rseg;
		DPMI_int86x_full(0x10, &regs);
		DPMI_freeRealSeg(sel);
	}
	fclose(arch);
}

void ShowMouse(int mostrar)
{
	if(MouseInstalled==0) return;
	if(mostrar==FALSE&&mostrando==FALSE) return;
	if(mostrar==TRUE&&mostrando==TRUE) return;
	mostrando=mostrar;
	mostrar=mostrar?1:2;
	union REGS regs;
	regs.w.ax=mostrar;
	int386(0x33,&regs,&regs);
}

void GetMouseState()
{
	if(MouseInstalled==0) return;
	union REGS regs;
	regs.w.ax=3;
	int386(0x33,&regs,&regs);
	OldMouseX=MouseX;
	OldMouseY=MouseY;
	OldMouseB=MouseB;
	MouseX=(regs.w.cx>>3)+1;
	MouseY=(regs.w.dx>>3)+1;
	MouseB=regs.w.bx;
}

void InitMouse()
{
	union REGS regs;
	regs.w.ax=0;
	MouseInstalled=int386(0x33,&regs,&regs);
	ShowMouse(TRUE);
}

void Escribe(int x, int y, char c, char att, int maxx=79)
{
	x--;
	y--;
	if(x>maxx) return;
	if(y>24) return;
	if(x<0) return;
	if(y<0) return;
	int off=y*80+x;
	unsigned short *screen;
	screen = (unsigned short *) 0xB8000;
	unsigned int full=att;
	full<<=8;
	full|=c;
	screen[off] = full;
}
void Escribe(int x, int y, char *c, char att, int maxx=79)
{
	while(*c) Escribe(x++,y,*c++,att, maxx);
}
char *str(unsigned long num, int base, int len, int mayusc=0, char *t01="01")
{
	char medio[100];
	static char string[100];
	char *ptr;
	ultoa(num,medio,base);
	int largo=len-strlen(medio);
	for(int i=0;i<largo;i++)
		string[i]=Numero_libre;
	string[largo]='\0';
	strcat(string,medio);
	if(Numero_comas==TRUE) {
		largo=strlen(string);
		ptr=medio;
		for(i=1;i<=largo;i++) {
			*ptr++=string[largo-i];
			if(string[largo-i-1]!=Numero_libre)
				if(i%3==0) *ptr++=',';
		}
		*ptr='\0';
		largo=strlen(medio);
		for(i=1;i<=largo;i++)
			string[i-1]=medio[largo-i];
		string[largo]='\0';
	}
	string[len]='\0';
	if(mayusc) {
		for(i=0;i<len;i++)  {
			if(string[i]>='a'&&string[i]<='z')
				string[i]=string[i]-32;
		}
	}
	ptr=string;
	while(*ptr) {
		if(*ptr=='0') *ptr=t01[0];
		else if(*ptr=='1') *ptr=t01[1];
		ptr++;
	}
	return string;
}

void Escribe(int x, int y, unsigned long num, char att, int base, int len, char *t01="01")
{
	Escribe(x,y,str(num,base,len,0,t01),att);
}
void Linea(int x1,int y,int x2,char att)
{
	for(int i=1;i<x2-x1;i++)
		Escribe(x1+i,y,'Ä',att);
	Escribe(x1,y,'Ã',att);
	Escribe(x2,y,'´',att);
}

void Cuadro(int x1,int y1,int x2,int y2,char att)
{
	int i;
	Escribe(x1,y1,'Ú',att);
	for(i=1;i<x2-x1;i++)
		Escribe(x1+i,y1,'Ä',att);
	Escribe(x2,y1,'¿',att);

	for(i=1;i<y2-y1;i++) {
		Escribe(x1,y1+i,'³',att);
		Escribe(x2,y1+i,'³',att);
	}

	Escribe(x1,y2,'À',att);
	for(i=1;i<x2-x1;i++)
		Escribe(x1+i,y2,'Ä',att);
	Escribe(x2,y2,'Ù',att);
}

char *Traduce(unsigned short lugar, int &incr)
{
	static char buff[50];
	char medio[25];
	char *PC=Memoria.Raw_mem+lugar;
	char OldOP=*PC;

	itoa(*PC,medio,16);
	int largo=2-strlen(medio);
	for(int i=0;i<largo;i++)
		buff[i]='0';
	buff[largo]=0;
	strcat(buff,medio);

	char bytes=instruccion[*PC];
	char *op=PC;
	for(int j=0;j<bytes;j++, incr++) {
		if(++PC>=Memoria.Raw_mem+Memoria.MemSize)
			strcat(buff,"--");
		else
			strcat(buff,str(*PC,16,2));
	}
	for(j=0;j<(3-incr);j++)
		strcat(buff,"  ");
	strcat(buff," ");
	if(mnemonicos[*op][0]==0) {
		strcat(buff,"???");
		return buff;
	}
	strcat(buff,mnemonicos[*op]);
	if(bytes) strcat(buff,"$");

	if( (OldOP>=0x20&&OldOP<=0x2f)  || OldOP==0x8d ||
		OldOP==0x6e || OldOP==0xad) {
			char plus=*++op;
			unsigned short donde=lugar+2;
			if( OldOP==0x6e || OldOP==0xad ) donde=Micro.IX;
			donde+=(signed char) plus;
			if(donde>Micro.PC) bif='';
			else bif='';
			strcat(buff,str(donde,16,4));
		}
	else {
		unsigned short donde;
		for(j=0;j<bytes;j++) {
			if(++op>=Memoria.Raw_mem+Memoria.MemSize)
				strcat(buff,"--");
			else strcat(buff,str(*op,16,2));
			if(j==0) donde=(*op)<<8;
			else donde|=*op;
		}
		if(donde>Micro.PC) bif='';
		else bif='';
	}

	if( (OldOP>=0x60&&OldOP<=0x6f) ||
		(OldOP>=0xA0&&OldOP<=0xAf) ||
		(OldOP>=0xE0&&OldOP<=0xEf) ) strcat(buff,",X");

	return buff;
}

void Muestra_Memoria() {
	char *PC=Memoria.Raw_mem+(Vista_memoria<<4);
	int iq, segundo=0, plus=0;
	for(int i=0;i<Vista_memoria_Alto;i++) {
		iq=0;
		unsigned int off=(Vista_memoria+i)<<4;
		off&=0xffff;
		if(off==0) PC=Memoria.Raw_mem;
		Escribe(17,Vista_memoria_Inicia+i,str(off,16,4), COL_VISTA_MEMORIA);
		for(int j=0;j<16;j++, PC++) {
			if(j==5||j==10) {
				Escribe(23+j*3+iq,Vista_memoria_Inicia+i,"- ", COL_VISTA_MEMORIA);
				iq+=2;
			}
			Escribe(23+j*3+iq,Vista_memoria_Inicia+i,str(*PC,16,2), COL_VISTA_MEMORIA);
		}
	}
}

void _memset(void *dest, int ch, int len);
#pragma aux _memset=\
	" rep stosw " \
	parm [edi][ax][ecx];

void Box(int x1, int y1, int x2, int y2, int att)
{
	int largo=x2-x1;
	unsigned short *screen=(unsigned short *)0xB8000;
	screen+=((y1*80)+x1);
	for(int i=y1;i<=y2;i++) {
		_memset(screen,(att<<8)|' ',largo);
		screen+=80;
	}
}

void clrscr(int att=7)
{
	unsigned short *screen=(unsigned short *)0xB8000;
	_memset(screen,(att<<8)|' ',2000);
}

int Centrar() {
	char *PC=Memoria.Raw_mem+Vista_codigo;
	unsigned short offset=Vista_codigo;
	int instlen;
	for(int i=0;i<Vista_codigo_Alto;i++, PC++) {
		if(offset==Micro.PC) return 0;
		instlen=instruccion[*PC];
		offset+=(instlen+1);
		PC+=instlen;
	}
	return 1;
}

void Centra() {
	int centra=0;
	if(Micro.PC > Vista_codigo+Vista_codigo_Alto-1+duper) {
		Vista_codigo=Micro.PC-Vista_codigo_Alto+(Vista_codigo_Alto>>1);
		centra=1;
	}
	else if(Micro.PC < Vista_codigo) {
		Vista_codigo=Micro.PC-Vista_codigo_Alto+(Vista_codigo_Alto>>1);
		centra=1;
	}
	if(Vista_codigo<0) Vista_codigo+=0xffff;
	if(Vista_codigo>=Memoria.MemSize) Vista_codigo=0xffff-Vista_codigo+Vista_codigo_Alto;
	if(centra==1) while(Centrar()) Vista_codigo++;
}

void Desensambla() {
	char *PC=Memoria.Raw_mem+Vista_codigo;
	int att, segundo=0;
	duper=0, duper2=0;
	for(int i=0;i<Vista_codigo_Alto;i++, PC++) {
		int incr=0;
		int offs=Vista_codigo+i+duper;
		if(Vista_codigo+i+duper>=Memoria.MemSize||segundo) {
			if(segundo==0) {
				segundo=1;
				PC=Memoria.Raw_mem;
			}
			offs=duper2;
		}
		int bpps=0;
		for(int bp=0;bp<MAX_BP;bp++)
			if(BreakPoints[bp].usado)
				if(BreakPoints[bp].offs==offs) {
					bpps=1;
				}
				if(Micro.PC==offs) att=COL_VISTA_CODIGO_PC;
				else if(i+Vista_codigo_Inicia-1==EditaY) att=COL_VISTA_CODIGO_SELECT;
				else if(bpps) att=COL_VISTA_CODIGO_BP;
				else att=COL_VISTA_CODIGO;
				Box(14,Vista_codigo_Inicia+i-1,79,Vista_codigo_Inicia+i-1, att);
				if(bpps) Escribe(16,Vista_codigo_Inicia+i,'!', (att&0xf0)+RED);
				Escribe(17,Vista_codigo_Inicia+i,str(offs,16,4), att);
				Escribe(22,Vista_codigo_Inicia+i,Traduce(PC-Memoria.Raw_mem,incr), att);  //CHECAR
				int salto=FALSE;
				char C=(Micro.CC&CC_Byte_Acarreo)?1:0;
				char N=(Micro.CC&CC_Negativo)?1:0;
				char Z=(Micro.CC&CC_Cero)?1:0;
				char V=(Micro.CC&CC_Sobreflujo)?1:0;

				switch(*PC) {
	  case 0x20: salto=TRUE; break;
	  case 0x24: if(C==0) salto=TRUE; break;
	  case 0x25: if(C==1) salto=TRUE; break;
	  case 0x27: if(Z==1) salto=TRUE; break;
	  case 0x2c: if((N^V)==0) salto=TRUE; break;
	  case 0x2e: if((Z|(N^V))==0) salto=TRUE; break;
	  case 0x22: if((C|Z)==0) salto=TRUE; break;
	  case 0x2f: if((Z|(N^V))==1) salto=TRUE; break;
	  case 0x23: if((C|Z)==1) salto=TRUE; break;
	  case 0x2d: if((N^V)==1) salto=TRUE; break;
	  case 0x2b: if(N==1) salto=TRUE; break;
	  case 0x26: if(Z==0) salto=TRUE; break;
	  case 0x28: if(V==0) salto=TRUE; break;
	  case 0x29: if(V==1) salto=TRUE; break;
	  case 0x2a: if(N==0) salto=TRUE; break;

	  case 0xad:
	  case 0xbd:
	  case 0x6e:
	  case 0x7e: salto=TRUE; break;
				}
				if(offs==Micro.PC&&salto==TRUE) Escribe(60,Vista_codigo_Inicia+i,bif,att);
				duper+=incr;
				if(segundo) duper2+=(incr+1);
				PC+=incr;
	}
}

inline void Corrige(char &Disp)
{
	if(Disp==179) Disp=1;
	else if(Disp==180) Disp=2;
	else if(Disp==191) Disp=3;
	else if(Disp==192) Disp=4;
	else if(Disp==193) Disp=5;
	else if(Disp==194) Disp=6;
	else if(Disp==195) Disp=7;
	else if(Disp==196) Disp=8;
	else if(Disp==197) Disp=9;
	else if(Disp==217) Disp=10;
	else if(Disp==218) Disp=11;
	else if(Disp==225) Disp=12;
	else if(Disp==221) Disp=13;
	else if(Disp==222) Disp=14;
	else if(Disp==223) Disp=15;
	else if(Disp==224) Disp=16;
	else if(Disp==226) Disp=17;
	else if(Disp==227) Disp=18;
	else if(Disp==228) Disp=19;
	else if(Disp==248) Disp=20;
	else if(Disp==249) Disp=21;
}

void Display()
{
	char Disp1=((*(Memoria.Raw_mem+0x2a))&0x7f)+128;
	char Disp2=((*(Memoria.Raw_mem+0x2b))&0x7f)+128;
	char Disp3=((*(Memoria.Raw_mem+0x2c))&0x7f)+128;
	char Disp4=((*(Memoria.Raw_mem+0x2d))&0x7f)+128;
	char Disp5=((*(Memoria.Raw_mem+0x2e))&0x7f)+128;
	char Disp6=((*(Memoria.Raw_mem+0x2f))&0x7f)+128;
	Corrige(Disp1);
	Corrige(Disp2);
	Corrige(Disp3);
	Corrige(Disp4);
	Corrige(Disp5);
	Corrige(Disp6);
	Escribe(4,16,Disp1,COL_DISP);
	Escribe(5,16,Disp2,COL_DISP);
	Escribe(6,16,Disp3,COL_DISP);
	Escribe(7,16,Disp4,COL_DISP);
	Escribe(8,16,Disp5,COL_DISP);
	Escribe(9,16,Disp6,COL_DISP);
}

void Puertos()
{
	int cc1,cc2,cd1,cd2;
	int cria=0, crib=0;
	if(CRA!=*(Memoria.Raw_mem+PIA_CRA)) cria=1;
	if(CRB!=*(Memoria.Raw_mem+PIA_CRB)) crib=1;
	CRA=*(Memoria.Raw_mem+PIA_CRA);
	CRB=*(Memoria.Raw_mem+PIA_CRB);

	if( CRA&0x04 ) {
		cc1=COL_VISTA_MICRO_FLAGS_ON;
		cd1=COL_VISTA_MICRO_FLAGS_OFF;
	}
	else {
		cc1=COL_VISTA_MICRO_FLAGS_OFF;
		cd1=COL_VISTA_MICRO_FLAGS_ON;
	}
	if( CRB&0x04 ) {
		cc2=COL_VISTA_MICRO_FLAGS_ON;
		cd2=COL_VISTA_MICRO_FLAGS_OFF;
	}
	else {
		cc2=COL_VISTA_MICRO_FLAGS_OFF;
		cd2=COL_VISTA_MICRO_FLAGS_ON;
	}
	if(cria==0) {
		if( CRA&0x04 ) {
			DRA&=~DDRA;
			DRA|=(*(Memoria.Raw_mem+PIA_DRA))&DDRA;
			*(Memoria.Raw_mem+PIA_DRA)=DRA;
		}
		else {
			DDRA=*(Memoria.Raw_mem+PIA_DRA);
		}
	}
	else {
		if( CRA&0x04 )
			*(Memoria.Raw_mem+PIA_DRA)=DRA;
		else
			*(Memoria.Raw_mem+PIA_DRA)=DDRA;
	}
	if(crib==0) {
		if( CRB&0x04 ) {
			DRB&=~DDRB;
			DRB|=(*(Memoria.Raw_mem+PIA_DRB))&DDRB;
			*(Memoria.Raw_mem+PIA_DRB)=DRB;
		}
		else {
			DDRB=*(Memoria.Raw_mem+PIA_DRB);
		}
	}
	else {
		if( CRB&0x04 )
			*(Memoria.Raw_mem+PIA_DRB)=DRB;
		else
			*(Memoria.Raw_mem+PIA_DRB)=DDRB;
	}

	Escribe(5,12,DDRA,cd1,2,8,"eS");
	Escribe(5,14,DDRB,cd2,2,8,"eS");
	Escribe(5,13,DRA,cc1,2,8);
	Escribe(5,15,DRB,cc2,2,8);
}
void Actualiza()
{
	Cambio=0;
	if(Ventana_Activa==MICRO) Escribe(3,1,"MC6802",COL_GLOBAL_ACTIVO);
	else Escribe(3,1,"MC6802",COL_GLOBAL_BORDE);
	if(Ventana_Activa==MEMORIA) Escribe(16,1,"MEMORIA",COL_GLOBAL_ACTIVO);
	else Escribe(16,1,"MEMORIA",COL_GLOBAL_BORDE);
	if(Ventana_Activa==CODIGO) Escribe(16,Vista_codigo_Inicia-1,"CODIGO",COL_GLOBAL_ACTIVO);
	else Escribe(16,Vista_codigo_Inicia-1,"CODIGO",COL_GLOBAL_BORDE);
	Escribe(5,2,Micro.A,COL_VISTA_MICRO_REGS,16,2);
	Escribe(10,2,Micro.B,COL_VISTA_MICRO_REGS,16,2);
	Escribe(5,3,Micro.PC,COL_VISTA_MICRO_REGS,16,4);
	Escribe(5,4,Micro.SP,COL_VISTA_MICRO_REGS,16,4);
	Escribe(5,5,Micro.IX,COL_VISTA_MICRO_REGS,16,4);
	Escribe(5,6,Micro.CC,COL_VISTA_MICRO_REGS,2,8);

	Escribe(2,7,"   __hinzvc",COL_VISTA_MICRO_FLAGS_OFF);
	if(Micro.CC&CC_Byte_Acarreo)   Escribe(12,7,"C",COL_VISTA_MICRO_FLAGS_ON);
	if(Micro.CC&CC_Sobreflujo)     Escribe(11,7,"V",COL_VISTA_MICRO_FLAGS_ON);
	if(Micro.CC&CC_Cero)           Escribe(10,7,"Z",COL_VISTA_MICRO_FLAGS_ON);
	if(Micro.CC&CC_Negativo)       Escribe(9, 7,"N",COL_VISTA_MICRO_FLAGS_ON);
	if(Micro.CC&CC_Interrupcion)   Escribe(8, 7,"I",COL_VISTA_MICRO_FLAGS_ON);
	if(Micro.CC&CC_Nibble_Acarreo) Escribe(7, 7,"H",COL_VISTA_MICRO_FLAGS_ON);
	if(Micro.CC&CC_Reserved1)      Escribe(6, 7,"-",COL_VISTA_MICRO_FLAGS_ON);
	if(Micro.CC&CC_Reserved2)      Escribe(5, 7,"-",COL_VISTA_MICRO_FLAGS_ON);

	if(Ventana_Activa==MEMORIA) {
		int pp=0;
		if(EditaX>38) pp+=2;
		if(EditaX>54) pp+=2;

		Memoria_Offset=(Vista_memoria*16)+(EditaY-1)*16+(EditaX-22-pp)/3;
		Memoria_LowHigh=(((EditaX-22-pp)-(EditaX-22-pp)/3)%2)?'L':'H';

		if(Memoria_Offset>=Memoria.MemSize) 
			Memoria_Offset=Memoria_Offset-Memoria.MemSize;
	}
	Micro.BUS_Direcciones=Micro.PC;
	Escribe(4,9,Micro.BUS_Direcciones,COL_VISTA_MICRO_REGS,16,4);
	Escribe(4,11,*((Memoria.Raw_mem)+(Micro.BUS_Direcciones)),COL_VISTA_MICRO,16,2);

	Escribe(78,1,Memoria_LowHigh,COL_GLOBAL_ACTIVO);
	Escribe(74,1,str(Memoria_Offset,16,4),COL_GLOBAL_ACTIVO);
	Desensambla();
	Display();
	Puertos();
	Muestra_Memoria();
}

void Dibuja()
{
	ShowMouse(FALSE);
	Cuadro(1,1,13,16,COL_GLOBAL_BORDE);
	Escribe(2,1,"[MC6802]",COL_GLOBAL_BORDE);
	Escribe(3,2,"A:",COL_VISTA_MICRO);
	Escribe(8,2,"B:",COL_VISTA_MICRO);
	Escribe(2,3,"PC:",COL_VISTA_MICRO);
	Escribe(2,4,"SP:",COL_VISTA_MICRO);
	Escribe(2,5,"IX:",COL_VISTA_MICRO);
	Escribe(2,6,"CC:",COL_VISTA_MICRO);
	Escribe(2,8,"BUS de dir¿",COL_VISTA_MICRO);
	Escribe(2,9,"À[    ]ÄÄÄÙ",COL_VISTA_MICRO);
	Escribe(2,10,"BUS datosÄ¿",COL_VISTA_MICRO);
	Escribe(2,11,"À[  ]ÄÄÄÄÄÙ",COL_VISTA_MICRO);
	Escribe(2,12,"Ú :",COL_VISTA_MICRO_FLAGS_OFF);
	Escribe(2,13,"À :",COL_VISTA_MICRO_FLAGS_OFF);
	Escribe(2,14,"Ú :",COL_VISTA_MICRO_FLAGS_OFF);
	Escribe(2,15,"À :",COL_VISTA_MICRO_FLAGS_OFF);
	if( (Puerto=='A'||Puerto=='*') &&CurrentPort!=0) {
		Escribe(2,12,"Ú",COL_DISP);
		Escribe(2,13,"À",COL_DISP);
	}
	if( (Puerto=='B'||Puerto=='*') &&CurrentPort!=0) {
		Escribe(2,14,"Ú",COL_DISP);
		Escribe(2,15,"À",COL_DISP);
	}
	Escribe(3,12,22,COL_VISTA_MICRO);
	Escribe(3,13,28,COL_VISTA_MICRO);
	Escribe(3,14,22,COL_VISTA_MICRO);
	Escribe(3,15,29,COL_VISTA_MICRO);
	Cuadro(1,16,13,23,COL_GLOBAL_BORDE);
	Escribe(1,16,'Ã',COL_GLOBAL_BORDE);
	Escribe(13,16,'´',COL_GLOBAL_BORDE);
	Cuadro(1,23,80,25,COL_GLOBAL_BORDE);
	Escribe(1,23,'Ã',COL_GLOBAL_BORDE);
	Escribe(13,23,'Á',COL_GLOBAL_BORDE);

	Escribe(2,16,"[        ]",COL_VISTA_MICRO);
	Escribe(3,16,"        ",COL_DISP);

	Cuadro(14,1,80,23,COL_GLOBAL_BORDE);
	Escribe(15,1,"[MEMORIA]",COL_GLOBAL_BORDE);
	Escribe(73,1,"[     ]",COL_GLOBAL_BORDE);
	Linea(14,Vista_codigo_Inicia-1,80,COL_GLOBAL_BORDE);
	Escribe(15,Vista_codigo_Inicia-1,"[CODIGO]",COL_GLOBAL_BORDE);

	Escribe(14,23,'Á',COL_GLOBAL_BORDE);
	Escribe(80,23,'´',COL_GLOBAL_BORDE);

	Escribe(5,25, "[                                                                      ]",COL_GLOBAL_BORDE);
	Escribe(6,25, COPYRIGHT,COL_GLOBAL_COPYRIGHT);

	Escribe(2,17,"F1    Ayuda",COL_GLOBAL_HELP);
	Escribe(2,18,"F5  Ejecuta",COL_GLOBAL_HELP);
	Escribe(2,19,"F6   Animar",COL_GLOBAL_HELP);
	Escribe(2,20,"O     Abrir",COL_GLOBAL_HELP);
	Escribe(2,21,"S   Guardar",COL_GLOBAL_HELP);
	Escribe(2,22,"Q     Salir",COL_GLOBAL_HELP);

	Actualiza();
	ShowMouse(TRUE);
}

void Togle_BP(int Offset)
{
	for(int bp=0;bp<MAX_BP;bp++)
		if(BreakPoints[bp].usado)
			if(BreakPoints[bp].offs==Offset) {
				BreakPoints[bp].usado=0;
				return;
			}

			for(bp=0;bp<MAX_BP;bp++)
				if(BreakPoints[bp].usado==0) break;
			if(bp==MAX_BP) beep();
			else {
				BreakPoints[bp].usado=1;
				BreakPoints[bp].offs=Offset;
			}
}

int bytesTo(int donde)
{
	int bytes=0;
	int inst, bytes2,r=0, q;
	char *PC=Memoria.Raw_mem+Vista_codigo;
	for(inst=0;inst<=donde;inst++) {
		bytes2=instruccion[*PC++];
		bytes++;
		if(PC>=Memoria.Raw_mem+Memoria.MemSize) {
			PC=Memoria.Raw_mem;
			bytes++;
			bytes2=0;
		}
		for(q=0;q<bytes2;q++) {
			PC++;
			bytes++;
			if(PC>=Memoria.Raw_mem+Memoria.MemSize) {
				PC=Memoria.Raw_mem;
				bytes++;
				break;
			}
		}
	}
	bytes+=Vista_codigo;
	if(bytes>=Memoria.MemSize) bytes=bytes-Memoria.MemSize-1;
	return bytes;
}

void Salir(int err)
{
	cout<<"\nERROR!!";
	exit(err);
}

char *GetKbd(int x, int y, char *init, int att, int largo, int chars)
{
	char m,n;
	int len=largo;
	int lugar=0;
	int initx=x;
	static char buffer[100];
	char *ptr=buffer;
	char empty='0';
	if(chars) empty=' ';
	gotoxy(x-1,y-1);
	for(int i=0;i<len;i++) {
		Escribe(x+i,y,empty,att);
		buffer[i]=empty;
	}
	buffer[len]=0;
	if(init) {
		strncpy(buffer,init,largo);
		Escribe(x,y,buffer,att);
	}
	ShowMouse(TRUE);
	while(1) {
		GetMouseState();
		if(OldMouseB!=MouseB) 
			if(MouseB&MOUSE_LEFT) {
				buffer[0]='\0';
				OldMouseB=0;
				MouseB=0;
				break;
			}
			if(__kbhit()) {
				m=__getch();
				if(m==0) n=__getch();
				if(m==13) break;
				else if(m==27) {
					buffer[0]='\0';
					break;
				}
				else if(m==8) {
					if(len==largo) beep();
					else {
						ShowMouse(FALSE);
						Escribe(--x,y,empty,att);
						ShowMouse(TRUE);
						gotoxy(x-1,y-1);
						*--ptr=empty;
						len++;
					}
				}
				else if(m>=32) {
					if(len==0) beep();
					else {
						if(m>='a'&&m<='f'&&chars==0) m-=32;
						if( (m>='A'&&m<='F') || (m>='0'&&m<='9') || chars) {
							ShowMouse(FALSE);
							Escribe(x++,y,m,att);
							ShowMouse(TRUE);
							gotoxy(x-1,y-1);
							*ptr++=m;
							len--;
						}
						else beep();
					}
				}
				else if(m==0) {
					if(n=='G') {  //inicio
						x-=(largo-len);
						gotoxy(x-1,y-1);
						len=largo;
						ptr=buffer;
					}
					else if(n=='O') {  //fin
						ptr=buffer+largo-1;
						for(len=1;len<=largo;len++,ptr--) if(*(ptr-1)!=empty) break;
						x=initx+largo-len;
						gotoxy(x-1,y-1);
					}
					else if(n=='S') {  //suprimir
						*ptr=empty;
						ShowMouse(FALSE);
						Escribe(x,y,empty,att);
						ShowMouse(TRUE);
					}
					else if(n=='K') {  //izquierda
						if(len<largo) {
							gotoxy((--x)-1,y-1);
							len++;
							ptr--;
						}
						else beep();
					}
					else if(n=='M') {  //derecha
						if(len>0) {
							gotoxy((++x)-1,y-1);
							len--;
							ptr++;
						}
						else beep();
					}
					else if(n=='H') {
						__ungetch(245);
						buffer[0]='\0';
						break;
					}
					else if(n=='P') {
						__ungetch(246);
						buffer[0]='\0';
						break;
					}
					else if(n=='C') {
						__ungetch(247);
						buffer[0]='\0';
						break;
					}
				}
			}
	}
	gotoxy(1,1);
	ShowMouse(FALSE);
	return buffer;
}

void Resize_Memoria(int n)
{
	ShowMouse(FALSE);
	Box(14,1,79,21,COL_GLOBAL_BORDE);
	Escribe(14,Vista_codigo_Inicia-1,'³',COL_GLOBAL_BORDE);
	Escribe(80,Vista_codigo_Inicia-1,'³',COL_GLOBAL_BORDE);

	Vista_memoria_Alto=n;
	Vista_codigo_Inicia=Vista_memoria_Alto+Vista_memoria_Inicia+1;
	Vista_codigo_Alto=23-Vista_codigo_Inicia;

	Linea(14,Vista_codigo_Inicia-1,80,COL_GLOBAL_BORDE);
	Escribe(15,Vista_codigo_Inicia-1,"[CODIGO]",COL_GLOBAL_BORDE);
	Escribe(16,Vista_codigo_Inicia-1,"CODIGO",COL_GLOBAL_ACTIVO);
	ShowMouse(TRUE);
}

void Resize_Codigo(int n)
{
	ShowMouse(FALSE);
	Box(14,1,79,21,COL_GLOBAL_BORDE);
	Escribe(14,Vista_codigo_Inicia-1,'³',COL_GLOBAL_BORDE);
	Escribe(80,Vista_codigo_Inicia-1,'³',COL_GLOBAL_BORDE);

	Vista_codigo_Alto=n;
	Vista_codigo_Inicia=23-Vista_codigo_Alto;
	Vista_memoria_Alto=Vista_codigo_Inicia-3;

	Linea(14,Vista_codigo_Inicia-1,80,COL_GLOBAL_BORDE);
	Escribe(15,Vista_codigo_Inicia-1,"[CODIGO]",COL_GLOBAL_BORDE);
	Escribe(16,Vista_codigo_Inicia-1,"CODIGO",COL_GLOBAL_ACTIVO);
	ShowMouse(TRUE);
}

unsigned short hex2int(char *buff, int sz=4)
{
	int value;
	unsigned short activo=0;
	sz--;
	for(int i=sz;i>=0;i--) {
		char m=*buff++;
		if(m>='A'&&m<='F')      value=m-55;
		else if(m>='0'&&m<='9') value=m-48;
		else beep();
		value<<=(i*4);
		activo|=value;
	}
	return activo;
}

int Muestra()  //Display
{
	unsigned short activo=0;
	ShowMouse(FALSE);
	Escribe(2,24,"Escriba la direccion deseada:",COL_GLOBAL_INPUT_MSG);
	Escribe(32+4,24,"h",COL_GLOBAL_INPUT);
	char *buff=GetKbd(32,24,str((Vista_memoria<<4),16,4,1),COL_GLOBAL_INPUT,4,0);  
	Box(1,23,79,23,COL_GLOBAL_BORDE);
	ShowMouse(TRUE);
	if(*buff==0) return -1;
	activo=hex2int(buff);
	if(Vista_memoria_Alto<1)
		Resize_Memoria(1);
	Vista_memoria=activo>>4;
	return activo;
}

void Edita()    //Edit
{
	int activo=Muestra();
	if(activo==-1) return;
	if(Ventana_Activa==CODIGO) {
		Codigo_EditaX=EditaX;
		Codigo_EditaY=EditaY;
	}
	Ventana_Activa=MEMORIA;
	Micro.BUS_Direcciones=Micro.PC;
	EditaY=1;
	int pp=0;

	EditaX=(activo&0xf)*3+22;

	if(EditaX>38) pp+=2;
	if(EditaX>54) pp+=2;

	if(EditaX>=36) EditaX+=2;
	if(EditaX>=53) EditaX+=2;
}

int Muestra_ASM()  //Unassemble
{
	unsigned short activo=0;
	ShowMouse(FALSE);
	Escribe(2,24,"Escriba la direccion deseada:",COL_GLOBAL_INPUT_MSG);
	Escribe(32+4,24,"h",COL_GLOBAL_INPUT);
	char *buff=GetKbd(32,24,str((Vista_memoria<<4),16,4,1),COL_GLOBAL_INPUT,4,0);
	Box(1,23,79,23,COL_GLOBAL_BORDE);
	ShowMouse(TRUE);
	if(*buff==0) return -1;
	activo=hex2int(buff);
	if(Vista_codigo_Alto<1)
		Resize_Codigo(1);
	Vista_codigo=activo;
	if(Ventana_Activa==CODIGO)
		EditaY=Vista_codigo_Inicia-1;
	return activo;
}

void Delay(int d)
{
	d=d/10;
	ShowMouse(TRUE);
	for(int q=0;q<d;q++) {
		delay(10);
		if(__kbhit()) break;
		GetMouseState();
		if(OldMouseB!=MouseB) {
			OldMouseB=0;
			MouseB=0;
			break;
		}
	}
	ShowMouse(FALSE);
}

void Guardar()  //Save
{
	int value;
	unsigned short activo=0;
	ShowMouse(FALSE);
	Escribe(2,24,"Guardar como:",COL_GLOBAL_INPUT_MSG);
	char *buff=GetKbd(16,24,0,COL_GLOBAL_INPUT,60,1);
	Box(1,23,79,23,COL_GLOBAL_BORDE);
	ShowMouse(TRUE);
	if(*buff==0) return;
	char *ptr=buff+60-1;
	while(*ptr==' ') *ptr--='\0';
	if(*ptr==0) return;
	FILE *arch = fopen(buff,"wb");
	ShowMouse(FALSE);
	if(arch==0) {
		beep();
		Box(1,23,79,23,COL_GLOBAL_INPUT_ERR);
		Escribe(2,24,"ERROR! no se puede guardar el archivo.",COL_GLOBAL_INPUT_ERR);
		Delay(2000);
		Box(1,23,79,23,COL_GLOBAL_BORDE);
		ShowMouse(TRUE);
		return;
	}
	Escribe(2,24,"Guardar desde:",COL_GLOBAL_INPUT_MSG);
	Escribe(17+4,24,"h",COL_GLOBAL_INPUT);
	buff=GetKbd(17,24,"0000",COL_GLOBAL_INPUT,4,0);
	Box(1,23,79,23,COL_GLOBAL_BORDE);
	ShowMouse(TRUE);
	if(*buff==0) {
		fclose(arch);
		return;
	}
	unsigned short inicia=hex2int(buff);

	ShowMouse(FALSE);
	Escribe(2,24,"Guardar hasta:",COL_GLOBAL_INPUT_MSG);
	Escribe(17+4,24,"h",COL_GLOBAL_INPUT);
	buff=GetKbd(17,24,"FFFF",COL_GLOBAL_INPUT,4,0);
	Box(1,23,79,23,COL_GLOBAL_BORDE);
	ShowMouse(TRUE);
	if(*buff==0) {
		fclose(arch);
		return;
	}
	unsigned short termina=hex2int(buff);

	int largo;
	if(termina<inicia) {
		largo=inicia;
		inicia=termina;
		termina=inicia;
	}
	largo=termina-inicia;
	largo++;
	buff=Memoria.Raw_mem+inicia;
	ShowMouse(FALSE);
	if(fwrite(buff,1,largo,arch)!=largo) {
		beep();
		Box(1,23,79,23,COL_GLOBAL_INPUT_ERR);
		Escribe(2,24,"ERROR! El archivo fue truncado.",COL_GLOBAL_INPUT_ERR);
		Delay(2000);
		Box(1,23,79,23,COL_GLOBAL_BORDE);
		fclose(arch);
		ShowMouse(TRUE);
		return;
	}  
	fclose(arch);
	beep(1500);
	Box(1,23,79,23,COL_GLOBAL_INPUT_OK);
	Escribe(2,24,"El archivo fue guardado con exito!",COL_GLOBAL_INPUT_OK);
	Delay(2000);
	Box(1,23,79,23,COL_GLOBAL_BORDE);
	ShowMouse(TRUE);
}

char toupper(char c)
{
	if(c>='a'&&c<='z') c-=32;
	return c;
}

char *toupper(char *buff)
{
	while(*buff) {
		*buff=toupper(*buff);
		buff++;
	}
	return buff;
}

char* unspace(char *s)
{
	char *ptr=s;
	char *tmp;
	while(*ptr) {
		if(*ptr==' ') {
			tmp=ptr;
			while(*tmp) {
				*tmp=*(tmp+1);
				tmp++;
			}
		}
		else ptr++;
	}
	return s;
}
char* undblspace(char *s)
{
	char *ptr=s;
	char *tmp;
	while(*ptr) {
		if(*ptr==' '&&*(ptr+1)==' ') {
			tmp=ptr;
			while(*tmp) {
				*tmp=*(tmp+1);
				tmp++;
			}
		}
		else ptr++;
	}
	return s;
}

unsigned long atol(char *s, int hexa)
{
	unsigned long n=0, nn;
	if(hexa==0) return atol(s);
	int ln;
	int l=strlen(s);
	if(l>8) ln=8;
	else ln=l;
	unsigned long msk=1;
	for(int u=1;u<=ln;u++) {
		char c=*(s+l-u);
		nn=c-'0';
		if(c>='A'&&c<='F') nn=c-'A'+10;
		n+=(nn*msk);
		msk<<=4;
	}
	return n;
}

#define EXT 0x0001
#define IDX 0x0002
#define INM 0x0004
#define DIR 0x0008
#define VA  0x0010
#define VB  0x0020
#define VN  0x0040
unsigned short Validado;

int valnum(char *inst, int n)
{
	int largo=strlen(inst);
	int lelo=0;
	if(*(inst+largo-2)==','&&*(inst+largo-1)=='X'&&largo>2) {
		Validado|=IDX;
		if(n==2) return 1;
		n=2;
		*(inst+largo-2)='\0';
		largo=strlen(inst);
	}
	if(largo>n) return 1;

	char *ptr=inst;
	while(*ptr) {
		lelo++;
		if( isdigit(*ptr)||(*ptr>='A'&&*ptr<='F') ) ptr++;
		else return 1;
	}
	if(lelo>2) Validado|=EXT;
	else Validado|=DIR;
	return 0;
}

int valida(char *inst)
{
	char *ptr;
	Validado=0;
	int largo,lll=0,num=0;
	for(int q=0;q<256;q++) {
		largo=strlen(mnemonicos[q]);
		if(strncmp(mnemonicos[q],inst,largo-1)==0) {
			if(largo>lll&&largo!=0) {
				lll=largo;
				num=q;
			}
		}
	}
	if(num==0) return 1;
	largo=strlen(inst);
	if(*(inst+4)=='A') Validado|=VA;
	else if(*(inst+4)=='B') Validado|=VB;
	if(largo>5) {
		if(*(inst+5)==',') {
			ptr=inst+6;
		}
		else {
			Validado|=VN;
			ptr=inst+4;
		}
		q=4;
		if(*(ptr)=='#') {
			if(strncmp(inst,"LDS ",4)&&
				strncmp(inst,"LDX ",4)&&
				strncmp(inst,"CPX ",4) ) q=2;
			Validado|=INM;
			if(largo==7) return 4;
			ptr++;
		}
		if(*ptr!='$') return 6;
		ptr++;
		unspace(ptr);
		if(valnum(ptr,q)) return 5;
	}
	else {
		if( (Validado&VA)==0&&(Validado&VB)==0 ) Validado|=VN;
	}
	return 0;
}

int chktipo(int q) {

	if(q>=0x70&&q<=0x7f)
		if(Validado&DIR) Validado|=EXT;

	if(Validado&IDX) {
		if(Validado&VN) if(q>=0x60&&q<=0x6f) return 1;
		if( (Validado&VA)||(Validado&VN) ) if(q>=0xa0&&q<=0xaf) return 1;
		if( (Validado&VB)||(Validado&VN) ) if(q>=0xe0&&q<=0xef) return 1;
		return 0;
	}
	if(Validado&INM) {
		if( (Validado&VA)||(Validado&VN) ) if(q>=0x80&&q<=0x8f) return 1;
		if( (Validado&VB)||(Validado&VN) ) if(q>=0xc0&&q<=0xcf) return 1;
		return 0;
	}
	if(Validado&EXT) {
		if(Validado&VN) if(q>=0x20&&q<=0x2f) return 1;
		if(Validado&VN) if(q>=0x70&&q<=0x7f) return 1;
		if( (Validado&VA)||(Validado&VN) ) if(q>=0xb0&&q<=0xbf) return 1;
		if( (Validado&VB)||(Validado&VN) ) if(q>=0xf0&&q<=0xff) return 1;
		return 0;
	}
	if(Validado&DIR) {
		if(Validado&VN) if(q>=0x20&&q<=0x2f) return 1;
		if( (Validado&VA)||(Validado&VN) ) if(q>=0x90&&q<=0x9f) return 1;
		if( (Validado&VB)||(Validado&VN) ) if(q>=0xd0&&q<=0xdf) return 1;
		return 0;
	}
	if(q>=0x60) return 0;
	return 1;
}

void Ensambla() {
	if(Ventana_Activa==CODIGO) {
		Codigo_EditaX=EditaX;
		Codigo_EditaY=EditaY;
	}
	else {
		Ventana_Activa=CODIGO;
		EditaX=Codigo_EditaX;
		EditaY=Codigo_EditaY;
	}

	if(Vista_codigo_Alto<1)
		Resize_Codigo(1);

	char *ptr;
	int lugaro=bytesTo(Codigo_EditaY-Vista_codigo_Inicia);

	ShowMouse(FALSE);
	Escribe(2,24,"Ensamblar desde:",COL_GLOBAL_INPUT_MSG);
	Escribe(19+4,24,"h",COL_GLOBAL_INPUT);
	char *buff=GetKbd(19,24,str(lugaro,16,4,1),COL_GLOBAL_INPUT,4,0);
	Box(1,23,79,23,COL_GLOBAL_BORDE);
	ShowMouse(TRUE);
	if(*buff==0) return;
	unsigned short inicia=hex2int(buff);
	int lugar=bytesTo(Vista_codigo_Alto-1);
	if(inicia<Vista_codigo||inicia>lugar||inicia!=lugaro) {
		Vista_codigo=inicia;
		Codigo_EditaY=Vista_codigo_Inicia-1;
		EditaY=Codigo_EditaY;
	}
	ShowMouse(FALSE);
	Actualiza();
	while(1) {
		ShowMouse(FALSE);
		Escribe(2,24,"Ensamblando ",COL_GLOBAL_INPUT_MSG);
		Escribe(14,24,inicia,COL_GLOBAL_INPUT_MSG,16,4);
		buff=GetKbd(19,24,0,COL_GLOBAL_INPUT,60,1);
		Box(1,23,79,23,COL_GLOBAL_BORDE);
		ShowMouse(TRUE);
		if(*buff==0) break;
		char *ptr=buff+60-1;
		while(*ptr==' ') *ptr--='\0';
		ptr=buff;
		while(*ptr==' ') *ptr++;
		if(*ptr==0) break;
		toupper(buff);
		if(strlen(buff)>5) unspace(buff+5);
		undblspace(buff);

		if(valida(ptr)) {
			beep(2000);
			continue;
		}
		if(Validado&IDX) Validado=(Validado&0xfff0)|IDX;
		if(Validado&INM) Validado=(Validado&0xfff0)|INM;
		if(Validado&EXT) Validado=(Validado&0xfff0)|EXT;
		if(Validado&DIR) Validado=(Validado&0xfff0)|DIR;

		int largo,lll=0,instlen=0,num=0;
		unsigned char full[3];
		char mnem[9];

		for(int q=0;q<256;q++) {
			largo=strlen(mnemonicos[q]);
			strcpy(mnem,mnemonicos[q]);
			if(largo>5) {
				unspace(mnem+5);
				largo=strlen(mnem);
			}
			if(largo==0) continue;
			if(strncmp(mnem,ptr,largo)==0) {
				/*          cout<<endl<<endl<<endl<<endl<<endl<<endl<<endl<<endl;
				cout<<endl<<endl<<endl<<endl<<endl<<endl<<endl<<endl;
				cout<<endl<<endl<<endl<<endl<<endl<<endl<<endl<<endl;
				cout<<endl<<endl<<endl<<endl<<endl<<endl<<endl<<endl;
				cout<<endl<<endl<<endl<<endl<<endl<<endl<<endl<<endl;
				cout<<endl<<endl<<endl<<endl<<endl<<endl<<endl<<endl;
				cout<<endl<<endl<<endl<<endl<<endl<<endl<<endl<<endl;
				cout<<mnem<<endl<<ptr<<endl<<hex<<q<<endl<<Validado;
				beep();
				getch();
				/**/
				if(chktipo(q)) {
					lll=largo;
					num=q;
				}
			}
		}
		instlen=instruccion[num];
		if(instlen==0)
			if(strlen(ptr)>lll) num=0;
		if(num==0) {
			beep(2000);
			continue;
		}
		if(num==0x8e||num==0xce||num==0x8c)
			if(Validado&INM) Validado|=EXT;
		if(num>=0x20&&num<=0x2f) Validado=(Validado&0xfff0)|DIR;
		if(num) {
			ptr+=lll;
			full[0]=num;
			if(Validado&0xf) {
				ptr++;
				unsigned short tmp=atol(ptr,1);
				unsigned short tmp2;
				if(num>=0x20&&num<=0x2f) {
					tmp2=abs( (int)tmp-(int)(inicia+2) );
					if(tmp2>0xff) {
						beep(2000);
						continue;
					}
					if((inicia+2)>tmp) tmp2=(~tmp2)+1;
					tmp=tmp2&0xff;
				}
				full[1]=tmp&0xff;
				if(Validado&EXT) {
					full[1]=tmp>>8;
					full[2]=tmp&0xff;
				}
			}
			for(lll=0;lll<=instlen;lll++, inicia++)
				*(Memoria.Raw_mem+inicia)=full[lll];
			////////////////////////////////////
			EditaX=Codigo_EditaX;
			EditaY=Codigo_EditaY;

			if(EditaY<21) EditaY++;
			else {
				int bytes_dest=bytesTo(Vista_codigo_Alto-1);
				int bytes=bytes_dest-1;
				while(bytes!=bytes_dest) {
					Vista_codigo++;
					if(Vista_codigo>=Memoria.MemSize) Vista_codigo=0;
					bytes=bytesTo(Vista_codigo_Alto-2);
				}
			}
			Actualiza();
			Codigo_EditaX=EditaX;
			Codigo_EditaY=EditaY;
			////////////////////////////////////
		}
		//    inicia+=instlen;
		//    inicia++;
	}

	Box(1,23,79,23,COL_GLOBAL_BORDE);
	ShowMouse(TRUE);
}

void Abrir()  //Open
{
	int value;
	unsigned short activo=0;
	ShowMouse(FALSE);
	Escribe(2,24,"Abrir archivo:",COL_GLOBAL_INPUT_MSG);
	char *buff=GetKbd(17,24,0,COL_GLOBAL_INPUT,60,1);
	Box(1,23,79,23,COL_GLOBAL_BORDE);
	ShowMouse(TRUE);
	if(*buff==0) return;
	char *ptr=buff+60-1;
	while(*ptr==' ') *ptr--='\0';
	if(*ptr==0) return;
	FILE *arch = fopen(buff,"rb");
	ShowMouse(FALSE);
	if(arch==0) {
		beep();
		Box(1,23,79,23,COL_GLOBAL_INPUT_ERR);
		Escribe(2,24,"ERROR! no se puede abrir el archivo.",COL_GLOBAL_INPUT_ERR);
		Delay(2000);
		Box(1,23,79,23,COL_GLOBAL_BORDE);
		ShowMouse(TRUE);
		return;
	}
	Escribe(2,24,"Abrir desde:",COL_GLOBAL_INPUT_MSG);
	Escribe(15+4,24,"h",COL_GLOBAL_INPUT);
	buff=GetKbd(15,24,"0000",COL_GLOBAL_INPUT,4,0);
	Box(1,23,79,23,COL_GLOBAL_BORDE);
	ShowMouse(TRUE);
	if(*buff==0) {
		fclose(arch);
		return;
	}
	unsigned short inicia=hex2int(buff);
	fseek(arch,0,SEEK_END);
	int size=ftell(arch)-1;
	fseek(arch,0,SEEK_SET);
	ShowMouse(FALSE);
	Escribe(2,24,"Abrir hasta:",COL_GLOBAL_INPUT_MSG);
	Escribe(15+4,24,"h",COL_GLOBAL_INPUT);
	buff=GetKbd(15,24,str(size,16,4,1),COL_GLOBAL_INPUT,4,0);
	Box(1,23,79,23,COL_GLOBAL_BORDE);
	ShowMouse(TRUE);
	if(*buff==0) {
		fclose(arch);
		return;
	}
	unsigned short termina=hex2int(buff);

	ShowMouse(FALSE);
	Escribe(2,24,"Escribir en:",COL_GLOBAL_INPUT_MSG);
	Escribe(15+4,24,"h",COL_GLOBAL_INPUT);
	buff=GetKbd(15,24,"0000",COL_GLOBAL_INPUT,4,0);
	Box(1,23,79,23,COL_GLOBAL_BORDE);
	ShowMouse(TRUE);
	if(*buff==0) {
		fclose(arch);
		return;
	}
	unsigned short escribe=hex2int(buff);

	int largo;
	if(termina<inicia) {
		largo=inicia;
		inicia=termina;
		termina=inicia;
	}
	largo=termina-inicia;
	largo++;
	buff=Memoria.Raw_mem+escribe;
	fseek(arch,inicia,SEEK_SET);
	int largos=largo+escribe;
	int largoa=largo;
	int largob=0;
	char *buffa=buff;
	char *buffb=buff;
	if(largos>Memoria.MemSize) {
		buffb=Memoria.Raw_mem;
		largoa=Memoria.MemSize-escribe;
		largob=largo-largoa;
	}
	ShowMouse(FALSE);
	if(fread(buffa,1,largoa,arch)!=largoa) {
		beep();
		Box(1,23,79,23,COL_GLOBAL_INPUT_ERR);
		Escribe(2,24,"ERROR! No fue leido todo el archivo.",COL_GLOBAL_INPUT_ERR);
		Delay(2000);
		Box(1,23,79,23,COL_GLOBAL_BORDE);
		fclose(arch);
		ShowMouse(TRUE);
		return;
	}
	if(fread(buffb,1,largob,arch)!=largob) {
		beep();
		Box(1,23,79,23,COL_GLOBAL_INPUT_ERR);
		Escribe(2,24,"ERROR! No fue leido todo el archivo.",COL_GLOBAL_INPUT_ERR);
		Delay(2000);
		Box(1,23,79,23,COL_GLOBAL_BORDE);
		fclose(arch);
		ShowMouse(TRUE);
		return;
	}  
	fclose(arch);
	Actualiza();
	beep(1500);
	Box(1,23,79,23,COL_GLOBAL_INPUT_OK);
	Escribe(2,24,"El archivo fue cargado con exito!",COL_GLOBAL_INPUT_OK);
	Delay(2000);
	Box(1,23,79,23,COL_GLOBAL_BORDE);
	ShowMouse(TRUE);
}

void Llenar()
{
	char *buff;
	ShowMouse(FALSE);
	Escribe(2,24,"Llenar desde:",COL_GLOBAL_INPUT_MSG);
	Escribe(16+4,24,"h",COL_GLOBAL_INPUT);
	buff=GetKbd(16,24,"0000",COL_GLOBAL_INPUT,4,0);
	Box(1,23,79,23,COL_GLOBAL_BORDE);
	ShowMouse(TRUE);
	if(*buff==0) return;
	unsigned short inicia=hex2int(buff);

	ShowMouse(FALSE);
	Escribe(2,24,"Llenar hasta:",COL_GLOBAL_INPUT_MSG);
	Escribe(16+4,24,"h",COL_GLOBAL_INPUT);
	buff=GetKbd(16,24,"FFFF",COL_GLOBAL_INPUT,4,0);
	Box(1,23,79,23,COL_GLOBAL_BORDE);
	ShowMouse(TRUE);
	if(*buff==0) return;
	unsigned short termina=hex2int(buff);

	ShowMouse(FALSE);
	Escribe(2,24,"Llenar con:",COL_GLOBAL_INPUT_MSG);
	Escribe(14+2,24,"h",COL_GLOBAL_INPUT);
	buff=GetKbd(14,24,"00",COL_GLOBAL_INPUT,2,0);
	Box(1,23,79,23,COL_GLOBAL_BORDE);
	ShowMouse(TRUE);
	if(*buff==0) return;
	char caracter=hex2int(buff,2);
	int largo;
	if(termina<inicia) {
		largo=inicia;
		inicia=termina;
		termina=inicia;
	}
	largo=termina-inicia;
	largo++;
	buff=Memoria.Raw_mem+inicia;
	int largos=largo+inicia;
	int largoa=largo;
	int largob=0;
	char *buffa=buff;
	char *buffb=buff;
	if(largos>Memoria.MemSize) {
		buffb=Memoria.Raw_mem;
		largoa=Memoria.MemSize-inicia;
		largob=largo-largoa;
	}
	memset(buffa,caracter,largoa);
	memset(buffb,caracter,largob);
	Actualiza();
	beep(1500);
	ShowMouse(FALSE);
	Box(1,23,79,23,COL_GLOBAL_INPUT_OK);
	Escribe(2,24,"La memoria fue llenada!",COL_GLOBAL_INPUT_OK);
	Delay(2000);
	Box(1,23,79,23,COL_GLOBAL_BORDE);
	ShowMouse(TRUE);
}
void Buscar()
{
	int value;
	unsigned short activo=0;
	ShowMouse(FALSE);
	Escribe(2,24,"Buscar instruccion:",COL_GLOBAL_INPUT_MSG);
	char *buff=GetKbd(22,24,0,COL_GLOBAL_INPUT,50,1);
	Box(1,23,79,23,COL_GLOBAL_BORDE);
	ShowMouse(TRUE);
	if(*buff==0) return;
	char *ptr=buff+50-1;
	while(*ptr==' '&&ptr>buff) *ptr--='\0';
	ptr=buff;
	while(*ptr++==' ') buff++;
	if(*buff==0) return;
	toupper(buff);
	ShowMouse(FALSE);
	int x=2, y=24, First=1;
	int largo=strlen(buff),mnemlen;
	char mnem[10]="";
	for(int iq=0;iq<256;iq++) {
		if(!strncmp(buff,mnemonicos[iq],largo)) {
			if(strncmp(mnem,mnemonicos[iq],mnemlen)) First=1;
			if(First==1) {
				First=0;
				strcpy(mnem,mnemonicos[iq]);
				ptr=mnem+strlen(mnemonicos[iq])-1;
				while((*ptr==' '||*ptr==','||*ptr=='#')&&ptr>mnem) *ptr--='\0';
				Escribe(x,y,mnem,COL_GLOBAL_BUSCAR_INFO,78);
				mnemlen=strlen(mnem);
				x+=mnemlen;
				Escribe(x++,y,':',COL_GLOBAL_BUSCAR_INFO,78);
			}
			Escribe(x,y,str(iq,16,2,1),COL_GLOBAL_BUSCAR_RES,78);
			Escribe(x+2,y,'h',COL_GLOBAL_BUSCAR_RES,78);
			x+=3;
			if(iq>=0x00&&iq<=0x1f) { Escribe(x,y,"(Inherente)",COL_GLOBAL_BUSCAR_HLP,78); x+=12; }
			if(iq>=0x20&&iq<=0x2f) { Escribe(x,y,"(Relativo)",COL_GLOBAL_BUSCAR_HLP,78); x+=11; }
			if(iq>=0x30&&iq<=0x5f) { Escribe(x,y,"(Inherente)",COL_GLOBAL_BUSCAR_HLP,78); x+=12; }
			if(iq>=0x60&&iq<=0x6f) { Escribe(x,y,"(Indexado)",COL_GLOBAL_BUSCAR_HLP,78); x+=11; }
			if(iq>=0x70&&iq<=0x7f) { Escribe(x,y,"(Extendido)",COL_GLOBAL_BUSCAR_HLP,78); x+=12; }
			if(iq>=0x80&&iq<=0x8f) { Escribe(x,y,"(Inmediato)",COL_GLOBAL_BUSCAR_HLP,78); x+=12; }
			if(iq>=0x90&&iq<=0x9f) { Escribe(x,y,"(Directo)",COL_GLOBAL_BUSCAR_HLP,78); x+=10; }
			if(iq>=0xa0&&iq<=0xaf) { Escribe(x,y,"(Indexado)",COL_GLOBAL_BUSCAR_HLP,78); x+=11; }
			if(iq>=0xb0&&iq<=0xbf) { Escribe(x,y,"(Extendido)",COL_GLOBAL_BUSCAR_HLP,78); x+=12; }
			if(iq>=0xc0&&iq<=0xcf) { Escribe(x,y,"(Inmediato)",COL_GLOBAL_BUSCAR_HLP,78); x+=12; }
			if(iq>=0xd0&&iq<=0xdf) { Escribe(x,y,"(Directo)",COL_GLOBAL_BUSCAR_HLP,78); x+=10; }
			if(iq>=0xe0&&iq<=0xef) { Escribe(x,y,"(Indexado)",COL_GLOBAL_BUSCAR_HLP,78); x+=11; }
			if(iq>=0xf0&&iq<=0xff) { Escribe(x,y,"(Extendido)",COL_GLOBAL_BUSCAR_HLP,78); x+=12; }
		}
	}
	Delay(20000);
	Box(1,23,79,23,COL_GLOBAL_BORDE);
	ShowMouse(TRUE);
}

void Registros(int registro=0)  //Regs
{
	char buffer[10];
	char *buff;
	int reg=0;
	int Valor, Size;
	if(registro==0) {
		int value;
		unsigned short activo=0;
		Escribe(2,24,"Que registro desea modificar:",COL_GLOBAL_INPUT_MSG);
		buff=GetKbd(32,24,0,COL_GLOBAL_INPUT,10,1);
		Box(1,23,79,23,COL_GLOBAL_BORDE);
		if(*buff==0) return;
		char *ptr=buff+10-1;
		while(*ptr==' ') *ptr--='\0';
		ptr=buff;
		while(*ptr++==' ') buff++;
		if(*ptr==0) return;
	}
	else {
		switch(registro) {
	  case 1: strcpy(buffer,"A");   break;
	  case 2: strcpy(buffer,"B");   break;
	  case 3: strcpy(buffer,"PC");  break;
	  case 4: strcpy(buffer,"SP");  break;
	  case 5: strcpy(buffer,"IX");  break;
	  case 6: strcpy(buffer,"CC");  break;
	  case 7: strcpy(buffer,"BUS");  break;
		}
		buff=buffer;
		reg=registro;
	}
	toupper(buff);
	if(!strcmp(buff,"A") )     { reg=1; Valor=Micro.A;  Size=2; }
	else if(!strcmp(buff,"B") )     { reg=2; Valor=Micro.B;  Size=2; }
	else if(!strcmp(buff,"PC"))     { reg=3; Valor=Micro.PC; Size=4; }
	else if(!strcmp(buff,"SP"))     { reg=4; Valor=Micro.SP; Size=4; }
	else if(!strcmp(buff,"IX"))     { reg=5; Valor=Micro.IX; Size=4; }
	else if(!strcmp(buff,"CC"))     { reg=6; Valor=Micro.CC; Size=2; }
	else if(!strcmp(buff,"BUS"))    { reg=7; Valor=Micro.BUS_Direcciones; Size=4; }
	else if(!strcmp(buff,"DRA"))    { reg=8; Valor=DRA;  Size=2; }
	else if(!strcmp(buff,"DDRA"))   { reg=9; Valor=DDRA; Size=2; }
	else if(!strcmp(buff,"CRA"))    { reg=10;Valor=CRA;  Size=2; }
	else if(!strcmp(buff,"DRB"))    { reg=11;Valor=DRB;  Size=2; }
	else if(!strcmp(buff,"DDRB"))   { reg=12;Valor=DDRB; Size=2; }
	else if(!strcmp(buff,"CRB"))    { reg=13;Valor=CRB;  Size=2; }
	else if(!strcmp(buff,"LIMPIA")) {
		memset(&Micro,0,sizeof(MC6802));
		Micro.CC=0xc0;
		return;
	}
	if(reg==0) {
		beep();
		Box(1,23,79,23,COL_GLOBAL_INPUT_ERR);
		Escribe(2,24,"ERROR! Ese registro no existe. (pruebe A, B, PC, SP, IX, CC)",COL_GLOBAL_INPUT_ERR);
		Delay(2000);
		Box(1,23,79,23,COL_GLOBAL_BORDE);
		ShowMouse(TRUE);
		return;
	}

	char VALS[20];
	strcpy(VALS,"Nuevo valor [");
	strcat(VALS,buff);
	strcat(VALS,"]: ");
	int VALS_len=strlen(VALS);
	Escribe(2,24,VALS,COL_GLOBAL_INPUT_MSG);
	Escribe(2+Size+VALS_len,24,"h",COL_GLOBAL_INPUT);
	buff=GetKbd(2+VALS_len,24,str(Valor,16,Size,1),COL_GLOBAL_INPUT,Size,0);
	Box(1,23,79,23,COL_GLOBAL_BORDE);
	if(*buff==0) return;
	Valor=hex2int(buff, Size);
	switch(reg) {
	case 1: Micro.A  = Valor; break;
	case 2: Micro.B  = Valor; break;
	case 3: Micro.PC = Valor;
		Vista_codigo=Micro.PC;
		break;
	case 4: Micro.SP = Valor; break;
	case 5: Micro.IX = Valor; break;
	case 6: Micro.CC = Valor; break;
	case 7: Micro.BUS_Direcciones = Valor;
		Memoria_Offset=Valor;
		Vista_memoria=Valor>>4;
		break;
	case 8: DRA  = Valor; break;
	case 9: DDRA = Valor; break;
	case 10:CRA  = Valor; break;
	case 11:DRB  = Valor; break;
	case 12:DDRB = Valor; break;
	case 13:CRB  = Valor; break;
	}
	PortLink();
	if( *(Memoria.Raw_mem+PIA_CRA)&0x04 )
		*(Memoria.Raw_mem+PIA_DRA)=DRA;
	else
		*(Memoria.Raw_mem+PIA_DRA)=DDRA;

	if( *(Memoria.Raw_mem+PIA_CRB)&0x04 )
		*(Memoria.Raw_mem+PIA_DRB)=DRB;
	else
		*(Memoria.Raw_mem+PIA_DRB)=DDRB;

	*(Memoria.Raw_mem+PIA_CRA)=CRA;
	*(Memoria.Raw_mem+PIA_CRB)=CRB;
}

void Splash(int quiet=0)
{
	ShowMouse(FALSE);
	char *screen=(char*)0xb8000;
	char *buffer=(char*)malloc(4000);
	if(buffer==NULL) return;
	gotoxy(1,1);
	memcpy(buffer,screen,4000);
	for(int nm=1;nm<4000;nm+=2)
		*(screen+nm)=DARKGRAY;
	Escribe(2,2,' ',0);
	gotoxy(1,1);
	Box(11,5,68,19, COL_HELP_TXT);
	Cuadro(11,5,69,21, COL_HELP_TXT);
	Escribe(39,21, "[Email:german_mb@hotmail.com]", COL_HELP_TXT);
	Escribe(13,6,  "      Emu6802 v1.11 áeta por German Mendez Bravo", COL_HELP_ITM);
	Escribe(13,7,  "        Simulador-Interprete y Ensamblador del", COL_HELP_ITM);
	Escribe(13,8,  "          Microprocesador MC6802 de Motorola", COL_HELP_ITM);
	Escribe(13,10, "     Se autoriza el uso de este producto a:", COL_HELP_NAMES);
	Escribe(13,11, "        Instituto Tecnologico de Morelia", COL_HELP_TXT);
	Escribe(13,13, " ^1992-1999 German Mendez Bravo, Morelia, Mexico 1999", COL_HELP_COPYRIGHT2);
	Escribe(13,14, "Todos los derechos reservados.  Este producto esta pro-", COL_HELP_COPYRIGHT2);
	Escribe(13,15, "tegido por leyes de derechos de autor y  otros tratados", COL_HELP_COPYRIGHT2);
	Escribe(13,16, "internacionales.  La reproduccion, distribucion o modi-", COL_HELP_COPYRIGHT2);
	Escribe(13,17, "ficacion ilicitas de este programa o de cualquier parte", COL_HELP_COPYRIGHT2);
	Escribe(13,18, "del mismo, esta penada por la ley con severas sanciones", COL_HELP_COPYRIGHT2);
	Escribe(13,19, "civiles y penales,  y sera objeto de todas las acciones", COL_HELP_COPYRIGHT2);
	Escribe(13,20, "judiciales que correspondan.", COL_HELP_COPYRIGHT2);
	ShowMouse(TRUE);
	
	if(quiet==0) {
		beep();
	}
	
	Delay(16000);

	ShowMouse(FALSE);
	memcpy(screen,buffer,4000);
	ShowMouse(TRUE);
	gotoxy(EditaX,EditaY);
	free(buffer);
}

void Ayuda()
{
	ShowMouse(FALSE);
	char *screen=(char*)0xb8000;
	char *buffer=(char*)malloc(4000);
	if(buffer==NULL) return;
	gotoxy(1,1);
	memcpy(buffer,screen,4000);
	for(int nm=1;nm<4000;nm+=2)
		*(screen+nm)=DARKGRAY;
	Escribe(2,2,' ',0);
	FILE *arch = fopen("MC6802.HLP","rb");
	Box(4,2,76,21,COL_HELP_BORDE);
	Cuadro(4,2,77,23,COL_HELP_BORDE);
	Escribe(5,2, "[                                                                      ]",COL_HELP_BORDE);
	Escribe(19,23, "[Sugerencias y comentarios a Email:german_mb@hotmail.com]",COL_HELP_BORDE);
	Escribe(6,2, COPYRIGHT, COL_HELP_COPYRIGHT);
	Escribe(15,3, "       INSTITUTO TECNOLOGICO DE MORELIA",COL_HELP_ITM);
	Escribe(15,4, "    Ingenieria en Sistemas Computacionales",COL_HELP_TXT);
	Escribe(15,5, "Quinto Semestre   Arquitectura de Computadoras I",COL_HELP_TXT);
	Escribe(5,6, "       Profesor: Servando Gonzalez Hernandez.",COL_HELP_NAMES);
	Escribe(5,7, " Programado por: German Mendez Bravo  No.Control:97120621",COL_HELP_NAMES);
	Escribe(4,8,"ÃÄÄÄ[                 ]ÄÄÄ[                                           ]ÄÄ´",COL_HELP_BORDE);
	Escribe(9,8, "PANTALLA DE AYUDA",COL_HELP_TXT);
	Escribe(31,8, "EMULADOR DE MICROPROCESADORES MC6800-MC6802",COL_HELP_TXT);
	ShowMouse(TRUE);
	while(MouseB) GetMouseState();
	ShowMouse(TRUE);
	int init=0;
	char buff[80];
	char m,n, Redraw=1, Alto=0;
	while(1) {
		GetMouseState();
		if(OldMouseB!=MouseB) break;
		if(__kbhit()) {
			m=__getch();
			if(m==0) n=__getch();
			if(m==27) break;
			if(m==0) {
				if(n=='H') if(init>0)  { init--; Redraw=1; }
				if(n=='P') if(Alto==0) { init++; Redraw=1; }
				if(n==';') {
					Splash(1);
					flushkbd();
					ShowMouse(TRUE);
					gotoxy(1,1);
				}
			}
		}
		if(Redraw) {
			Redraw=0;
			if(arch) {
				Box(4,8,76,21,COL_HELP_TXT);
				fseek(arch,0,SEEK_SET);
				for(int y=0;y<init;y++)
					fgets(buff,73,arch);
				ShowMouse(FALSE);
				for(y=0;y<14;y++) {
					if(fgets(buff,73,arch)==0) Alto=1;
					else {
						Alto=0;
						if(buff[0]==10) {
							if(fgets(buff,73,arch)==0) Alto=1;
							else Alto=0;
						}
					}
					if(Alto==0) {
						if(buff[strlen(buff)-1]==10) buff[strlen(buff)-1]='\0';
						if(buff[strlen(buff)-1]==13) buff[strlen(buff)-1]='\0';
						Escribe(5,y+9,buff,COL_HELP_TXT);
					}
				}
				if(init>0)  Escribe(77,9,'',COL_HELP_BORDE_DESP);
				else        Escribe(77,9,'³',COL_HELP_BORDE);

				if(Alto!=0) {
					Escribe(77,22,'³',COL_HELP_BORDE);
					Escribe(5, 22,"-EOF-",COL_HELP_TXT);
				}
				else Escribe(77,22,'',COL_HELP_BORDE_DESP);
				ShowMouse(TRUE);
			}  //end if(arch)
		}  //end if(Redraw)
	}  //end while
	ShowMouse(FALSE);
	memcpy(screen,buffer,4000);
	ShowMouse(TRUE);
	gotoxy(EditaX,EditaY);
	free(buffer);
	fclose(arch);
}

void mode3()
{
	REGS regs;
	regs.w.ax=0x0003;
	int386(0x10,&regs,&regs);
}

int copyfile(char *src, char *dest)
{
	int l;
	FILE *s=fopen(src,"rb");
	if(s==0) return 1;
	FILE *d=fopen(dest,"wb");
	if(d==0) {
		fclose(s);
		return 1;
	}
	do {
		l=fread(buffer500,1,500,s);
		fwrite(buffer500,1,l,d);
	} while(l>0);
	fclose(s);
	fclose(d);
	return 0;
}

void SaveLoadState(int save)
{
	unsigned short Done=0xffff;
	long num=0;
	char *tmp;
	char *tmp2;
	int Zona=0, hexa;
	FILE *arch;
	FILE *dest;
	if(save==TRUE) {
		if(copyfile("MC6802.INI","MC6802.OLD")) {
			arch=fopen("MC6802.OLD","wt");
			if(arch) fclose(arch);
		}
		arch=fopen("MC6802.OLD","rt");
		dest=fopen("MC6802.INI","wt");
		if(dest==0) {
			fclose(arch);
			return;
		}
		while(fgets(buffer500,500,arch)) {
			tmp=buffer500;
			while(*tmp==' ') tmp++;
			if(*tmp==';') {
				fputs(buffer500,dest);
				continue;
			}
			tmp=unspace(buffer500);
			if(strncmp(tmp,"[DISPLAY]",9)==0)  Zona=1;
			else if(strncmp(tmp,"[PIA]",5)==0) Zona=2;
			else if(strncmp(tmp,"[OPCIONES]",10)==0) Zona=3;
			if(Zona==1) {
				if(strncmp(tmp,"SPLASH=",7)==0) {
					strcpy(buffer500,"  SPLASH = ");
					strcat(buffer500,Splash_Screen);
					strcat(buffer500,"\n");
					Done&=~_CFG_SPLASH;
				}
				else if(strncmp(tmp,"COLOR=",6)==0) {
					strcpy(buffer500,"  COLOR = ");
					ultoa(COL_FONDO,buffer500+10,10);
					strcat(buffer500,"\n");
					Done&=~_CFG_COLOR;
				}
				else if(strncmp(tmp,"FUENTE=",7)==0) {
					strcpy(buffer500,"  FUENTE = ");
					strcat(buffer500,FUENTE_FNT);
					strcat(buffer500,"\n");
					Done&=~_CFG_FUENTE;
				}
			}
			else if(Zona==2) {
				if(strncmp(tmp,"PC_PUERTOBASE=LPT",17)==0) {
					strcpy(buffer500,"  PC_PUERTOBASE = LPT");
					ultoa(PortNumber,buffer500+21,10);
					strcat(buffer500,"\n");
					Done&=~_CFG_PORT;
				}
				else if(strncmp(tmp,"PC_PUERTOBASE=",14)==0) {
					strcpy(buffer500,"  PC_PUERTOBASE = ");
					ultoa(CurrentPort,buffer500+18,16);
					toupper(buffer500);
					strcat(buffer500,"h\n");
					Done&=~_CFG_PORT;
				}
				else if(strncmp(tmp,"PIA_PUERTOS=",12)==0) {
					if(Puerto=='A') strcpy(buffer500,"  PIA_PUERTOS = A\n");
					else if(Puerto=='B') strcpy(buffer500,"  PIA_PUERTOS = B\n");
					else if(Puerto=='*') strcpy(buffer500,"  PIA_PUERTOS = *\n");
					else strcpy(buffer500,"  PIA_PUERTOS = 0\n");
					Done&=~_CFG_PIAPORT;
				}
				else if(strncmp(tmp,"DRA=",4)==0) {
					strcpy(buffer500,"  DRA  = ");
					ultoa(PIA_DRA,buffer500+9,16);
					toupper(buffer500);
					strcat(buffer500,"h\n");
					Done&=~_CFG_DRA;
				}
				else if(strncmp(tmp,"DRB=",4)==0) {
					strcpy(buffer500,"  DRB  = ");
					ultoa(PIA_DRB,buffer500+9,16);
					toupper(buffer500);
					strcat(buffer500,"h\n");
					Done&=~_CFG_DRB;
				}
				else if(strncmp(tmp,"CRA=",4)==0) {
					strcpy(buffer500,"  CRA  = ");
					ultoa(PIA_CRA,buffer500+9,16);
					toupper(buffer500);
					strcat(buffer500,"h\n");
					Done&=~_CFG_CRA;
				}
				else if(strncmp(tmp,"CRB=",4)==0) {
					strcpy(buffer500,"  CRB  = ");
					ultoa(PIA_CRB,buffer500+9,16);
					toupper(buffer500);
					strcat(buffer500,"h\n");
					Done&=~_CFG_CRB;
				}
			}
			else if(Zona==3) {
				if(strncmp(tmp,"VELOCIDAD=",10)==0) {
					strcpy(buffer500,"  VELOCIDAD  = ");
					ultoa(SpeedFactor,buffer500+15,16);
					toupper(buffer500);
					strcat(buffer500,"h\n");
					Done&=~_CFG_SPEED;
				}
				if(strncmp(tmp,"REFRESCO=",9)==0) {
					strcpy(buffer500,"  REFRESCO  = ");
					ultoa(Refresco,buffer500+14,16);
					toupper(buffer500);
					strcat(buffer500,"h\n");
					Done&=~_CFG_REFRESH;
				}
			}
			fputs(buffer500,dest);
		}
		if(Done&_CFG_FUENTE) {
			if(Zona!=1) fputs("[DISPLAY]\n",dest);
			Zona=1;
			strcpy(buffer500,"  FUENTE = ");
			strcat(buffer500,FUENTE_FNT);
			strcat(buffer500,"\n");
			fputs(buffer500,dest);
		}
		if(Done&_CFG_SPLASH) {
			if(Zona!=1) fputs("[DISPLAY]\n",dest);
			Zona=1;
			strcpy(buffer500,"  SPLASH = ");
			strcat(buffer500,Splash_Screen);
			strcat(buffer500,"\n");
			fputs(buffer500,dest);
		}
		if(Done&_CFG_COLOR) {
			if(Zona!=1) fputs("[DISPLAY]\n",dest);
			Zona=1;
			strcpy(buffer500,"  COLOR = ");
			ultoa(COL_FONDO,buffer500+10,10);
			strcat(buffer500,"\n");
			fputs(buffer500,dest);
		}
		if(Done&_CFG_PIAPORT) {
			if(Zona!=2) fputs("[PIA]\n",dest);
			Zona=2;
			if(Puerto=='A') fputs("  PIA_PUERTOS = A\n",dest);
			else if(Puerto=='B') fputs("  PIA_PUERTOS = B\n",dest);
			else if(Puerto=='*') fputs("  PIA_PUERTOS = *\n",dest);
			else fputs("  PIA_PUERTOS = 0\n",dest);
		}
		if(Done&_CFG_PORT) {
			if(Zona!=2) fputs("[PIA]\n",dest);
			Zona=2;
			strcpy(buffer500,"  PC_PUERTOBASE = LPT");
			ultoa(PortNumber,buffer500+21,10);
			strcat(buffer500,"\n");
			fputs(buffer500,dest);
		}
		if(Done&_CFG_DRA) {
			if(Zona!=2) fputs("[PIA]\n",dest);
			Zona=2;
			strcpy(buffer500,"  DRA  = ");
			ultoa(PIA_DRA,buffer500+9,16);
			toupper(buffer500);
			strcat(buffer500,"h\n");
			fputs(buffer500,dest);
		}
		if(Done&_CFG_DRB) {
			if(Zona!=2) fputs("[PIA]\n",dest);
			Zona=2;
			strcpy(buffer500,"  DRB  = ");
			ultoa(PIA_DRB,buffer500+9,16);
			toupper(buffer500);
			strcat(buffer500,"h\n");
			fputs(buffer500,dest);
		}
		if(Done&_CFG_CRA) {
			if(Zona!=2) fputs("[PIA]\n",dest);
			Zona=2;
			strcpy(buffer500,"  CRA  = ");
			ultoa(PIA_CRA,buffer500+9,16);
			toupper(buffer500);
			strcat(buffer500,"h\n");
			fputs(buffer500,dest);
		}
		if(Done&_CFG_CRB) {
			if(Zona!=2) fputs("[PIA]\n",dest);
			Zona=2;
			strcpy(buffer500,"  CRB  = ");
			ultoa(PIA_CRB,buffer500+9,16);
			toupper(buffer500);
			strcat(buffer500,"h\n");
			fputs(buffer500,dest);
		}
		if(Done&_CFG_SPEED) {
			if(Zona!=3) fputs("[OPCIONES]\n",dest);
			Zona=3;
			strcpy(buffer500,"  VELOCIDAD  = ");
			ultoa(SpeedFactor,buffer500+15,16);
			toupper(buffer500);
			strcat(buffer500,"h\n");
			fputs(buffer500,dest);
		}
		if(Done&_CFG_REFRESH) {
			if(Zona!=3) fputs("[OPCIONES]\n",dest);
			Zona=3;
			strcpy(buffer500,"  REFRESCO  = ");
			ultoa(Refresco,buffer500+14,16);
			toupper(buffer500);
			strcat(buffer500,"h\n");
			fputs(buffer500,dest);
		}
		fclose(arch);
		fclose(dest);
	}
	else {
		arch=fopen("MC6802.INI","rt");
		if(arch==0) return;
		while(fgets(buffer500,500,arch)) {
			tmp=unspace(buffer500);
			toupper(buffer500);
			if(strncmp(tmp,"[DISPLAY]",9)==0) Zona=1;
			else if(strncmp(tmp,"[PIA]",5)==0) Zona=2;
			else if(strncmp(tmp,"[OPCIONES]",10)==0) Zona=3;
			if(Zona==1) {
				if(strncmp(tmp,"SPLASH=",7)==0) {
					tmp+=7;
					if(*tmp) {
						strncpy(Splash_Screen,tmp,10);
						Splash_Screen[strlen(Splash_Screen)-1]='\0';
					}
				}
				if(strncmp(tmp,"COLOR=",6)==0) {
					tmp+=6;
					tmp2=tmp;
					while(*tmp2&&isdigit(*tmp2)) tmp2++;
					*tmp2='\0';
					num=atol(tmp);
					if(num>=0&&num<=7) COL_FONDO=num;
				}
				if(strncmp(tmp,"FUENTE=",7)==0) {
					tmp+=7;
					if(*tmp) {
						strncpy(FUENTE_FNT,tmp,100);
						FUENTE_FNT[strlen(FUENTE_FNT)-1]='\0';
					}
				}
			}  //end if(Zona==1)
			else if(Zona==2) {
				if(strncmp(tmp,"PC_PUERTOBASE=LPT",17)==0) {
					tmp+=17;          tmp2=tmp;
					toupper(tmp);
					hexa=0;
					while(*tmp2&&isdigit(*tmp2)) tmp2++;
					*tmp2='\0';          num=atol(tmp);  if(num>4) num=0;
					PortNumber=num;
					if(PortNumber==0)
						CurrentPort=0;
					else
						CurrentPort=*( ((unsigned short*)0x408)+(PortNumber-1) );
				}
				else if(strncmp(tmp,"PC_PUERTOBASE=",14)==0) {
					tmp+=14;          tmp2=tmp;
					toupper(tmp);
					hexa=0;
					while(*tmp2&&(isdigit(*tmp2)||(*tmp2>='A'&&*tmp2<='F'))) {
						if(*tmp2>='A'&&*tmp2<='F') hexa=1;
						tmp2++;
					}
					if(*tmp2=='H') hexa=1;
					*tmp2='\0';          num=atol(tmp,hexa);
					PortNumber=0;
					CurrentPort=num;
				}
				if(strncmp(tmp,"PIA_PUERTOS=A",13)==0) Puerto='A';
				if(strncmp(tmp,"PIA_PUERTOS=B",13)==0) Puerto='B';
				if(strncmp(tmp,"PIA_PUERTOS=*",13)==0) Puerto='*';
				if(strncmp(tmp,"PIA_PUERTOS=0",13)==0) Puerto='0';
				if(strncmp(tmp,"DRA=",4)==0) {
					tmp+=4;          tmp2=tmp;
					toupper(tmp);
					hexa=0;
					while(*tmp2&&(isdigit(*tmp2)||(*tmp2>='A'&&*tmp2<='F'))) {
						if(*tmp2>='A'&&*tmp2<='F') hexa=1;
						tmp2++;
					}
					if(*tmp2=='H') hexa=1;
					*tmp2='\0';          num=atol(tmp,hexa);          PIA_DRA=num;
				}
				if(strncmp(tmp,"DRB=",4)==0) {
					tmp+=4;          tmp2=tmp;
					toupper(tmp);
					hexa=0;
					while(*tmp2&&(isdigit(*tmp2)||(*tmp2>='A'&&*tmp2<='F'))) {
						if(*tmp2>='A'&&*tmp2<='F') hexa=1;
						tmp2++;
					}
					if(*tmp2=='H') hexa=1;
					*tmp2='\0';          num=atol(tmp,hexa);          PIA_DRB=num;
				}
				if(strncmp(tmp,"CRA=",4)==0) {
					tmp+=4;          tmp2=tmp;
					toupper(tmp);
					hexa=0;
					while(*tmp2&&(isdigit(*tmp2)||(*tmp2>='A'&&*tmp2<='F'))) {
						if(*tmp2>='A'&&*tmp2<='F') hexa=1;
						tmp2++;
					}
					if(*tmp2=='H') hexa=1;
					*tmp2='\0';          num=atol(tmp,hexa);          PIA_CRA=num;
				}
				if(strncmp(tmp,"CRB=",4)==0) {
					tmp+=4;          tmp2=tmp;
					toupper(tmp);
					hexa=0;
					while(*tmp2&&(isdigit(*tmp2)||(*tmp2>='A'&&*tmp2<='F'))) {
						if(*tmp2>='A'&&*tmp2<='F') hexa=1;
						tmp2++;
					}
					if(*tmp2=='H') hexa=1;
					*tmp2='\0';          num=atol(tmp,hexa);          PIA_CRB=num;
				}
			}  //end else if(Zona==2)
			else if(Zona==3) {
				if(strncmp(tmp,"VELOCIDAD=",10)==0) {
					tmp+=10;          tmp2=tmp;
					toupper(tmp);
					hexa=0;
					while(*tmp2&&(isdigit(*tmp2)||(*tmp2>='A'&&*tmp2<='F'))) {
						if(*tmp2>='A'&&*tmp2<='F') hexa=1;
						tmp2++;
					}
					if(*tmp2=='H') hexa=1;
					*tmp2='\0';          num=atol(tmp,hexa);          SpeedFactor=num;
				}
				else if(strncmp(tmp,"REFRESCO=",9)==0) {
					tmp+=9;          tmp2=tmp;
					toupper(tmp);
					hexa=0;
					while(*tmp2&&(isdigit(*tmp2)||(*tmp2>='A'&&*tmp2<='F'))) {
						if(*tmp2>='A'&&*tmp2<='F') hexa=1;
						tmp2++;
					}
					if(*tmp2=='H') hexa=1;
					*tmp2='\0';          num=atol(tmp,hexa);          Refresco=num;
				}
			}
		}
		fclose(arch);
	}
}

void __interrupt __far int24()
{
	extern void ups();
#pragma aux ups= "mov al,0";
	ups();
}
#include <iostream>

void main()
{
	CurrentPort=*( (unsigned short*)0x408 );
	_dos_setvect(0x24,int24);  //Elimina los errores de hardware
	signal(SIGBREAK,SIG_IGN);  //elimina Ctrl+Brk
	signal(SIGINT,SIG_IGN);    //Elimina Ctrl+C


	int Encendido=1, Moviendo=FALSE;
	time_t Btn_inicio;
	int Boton=0;
	char m,n;
	int Animar=0, NoEdit;
	clrscr();
	SaveLoadState(LOAD);
	LoadFont(FUENTE_FNT);
	InitMouse();
	for(int nn=0;nn<256;nn++)
		if(mnemonicos[nn][0]==0) instruccion[nn]=0;

	Memoria.MemSize=0x10000;
	Memoria.Raw_mem=(char *)malloc(Memoria.MemSize);
	if(Memoria.Raw_mem==0) Salir(1);
	memset(Memoria.Raw_mem,0,512);
	srand(time(NULL));
	for(int i=0;i<Memoria.MemSize;i++) {
		*(Memoria.Raw_mem+i)=rand()%256;
	}
	*(Memoria.Raw_mem+0x2a)=0x78;
	*(Memoria.Raw_mem+0x2b)=0x79;
	*(Memoria.Raw_mem+0x2c)=0x39;
	*(Memoria.Raw_mem+0x2d)=0x40;
	*(Memoria.Raw_mem+0x2e)=0x6f;
	*(Memoria.Raw_mem+0x2f)=0x6f;

	*(Memoria.Raw_mem+PIA_CRA)=0x04;
	*(Memoria.Raw_mem+PIA_CRB)=0x04;
	DRA=*(Memoria.Raw_mem+PIA_DRA);
	DRB=*(Memoria.Raw_mem+PIA_DRB);
	DDRA=*(Memoria.Raw_mem+PIA_DRA+10);
	DDRB=*(Memoria.Raw_mem+PIA_DRB+10);

	clrscr(COL_GLOBAL_CLR);
	memset(&Micro,0,sizeof(MC6802));
	Micro.CC=0xc0;
	Micro.SP=0xE000;
	Dibuja();

	flushkbd();
	if(strcmp(Splash_Screen,"NO")) Splash();
	while(Encendido) {
		PortLink(1);
		GetMouseState();
		ShowMouse(TRUE);
		if(OldMouseB!=MouseB) {
			if(MouseB&MOUSE_LEFT)
				if(MouseX>1&&MouseX<13&&MouseY>16&&MouseY<23) {
					int R;
					for(int yy=0;yy<10;yy++)
						if(MouseY-17==yy) { R=yy; break; }
						ShowMouse(FALSE);
						if(Boton) {
							Escribe(2,17,"F1    Ayuda",COL_GLOBAL_HELP);
							Escribe(2,18,"F5  Ejecuta",COL_GLOBAL_HELP);
							Escribe(2,19,"F6   Animar",COL_GLOBAL_HELP);
							Escribe(2,20,"O     Abrir",COL_GLOBAL_HELP);
							Escribe(2,21,"S   Guardar",COL_GLOBAL_HELP);
							Escribe(2,22,"Q     Salir",COL_GLOBAL_HELP);
						}
						if(R>=0&&R<=8) {
							Btn_inicio=time(NULL);  
							Boton=1;
						}
						switch(R) {
			case 0: Escribe(2,17,"F1    Ayuda",  COL_GLOBAL_HELP_ON);
				Ayuda();
				break;
			case 1: __ungetch(240);
				Escribe(2,18,"F5  Ejecuta",COL_GLOBAL_HELP_ON);
				break;
			case 2: __ungetch(241); 
				Escribe(2,19,"F6   Animar", COL_GLOBAL_HELP_ON);
				break;
			case 3: __ungetch('O'); 
				Escribe(2,20,"O     Abrir",  COL_GLOBAL_HELP_ON);
				break;
			case 4: __ungetch('S'); 
				Escribe(2,21,"S   Guardar",COL_GLOBAL_HELP_ON);
				break;
			case 5: __ungetch('Q');
				Escribe(2,22,"Q     Salir", COL_GLOBAL_HELP_ON);
				break;
						}
						ShowMouse(TRUE);
				}
				else if(MouseX<=13&&MouseY<16) {
					if(Ventana_Activa==CODIGO) {
						Codigo_EditaX=EditaX;
						Codigo_EditaY=EditaY;
					}
					else if(Ventana_Activa==MEMORIA) {
						Memoria_EditaX=EditaX;
						Memoria_EditaY=EditaY;
					}
					Ventana_Activa=MICRO;
					EditaX=1, EditaY=1;
					gotoxy(1,1);
					Cambio=1;
					int R=0;
					for(int yy=0;yy<12;yy++)
						if(MouseY==yy) { R=yy; break; }
						R--;
						if(R>1) R++;
						if(R==1&&MouseX>7) R=2;
						if(MouseX==1||MouseX==13) R=0;
						if(R>=1&&R<=6) Registros(R);
						if(R==9) {
							if(MouseX>3&&MouseX<8) Registros(7);
						}
						else if(R==7) {
							for(int xx=5;xx<=13;xx++)
								if(MouseX==xx) break;
							int nuevo;
							switch(xx) {
		  case 5: nuevo=CC_Reserved2;      break;
		  case 6: nuevo=CC_Reserved1;      break;
		  case 7: nuevo=CC_Nibble_Acarreo; break;
		  case 8: nuevo=CC_Interrupcion;   break;
		  case 9: nuevo=CC_Negativo;       break;
		  case 10:nuevo=CC_Cero;           break;
		  case 11:nuevo=CC_Sobreflujo;     break;
		  case 12:nuevo=CC_Byte_Acarreo;   break;
							}
							Micro.CC^=nuevo;
						}
						else {
							if(MouseX>1&&MouseX<3&&MouseY>=12&&MouseY<16&&CurrentPort!=0) {
								if(MouseY<=13) {
									if(Puerto=='*') Puerto='B';
									else if(Puerto=='B') Puerto='*';
									else if(Puerto=='A') Puerto='0';
									else Puerto='A';
								}
								else {
									if(Puerto=='*') Puerto='A';
									else if(Puerto=='B') Puerto='0';
									else if(Puerto=='A') Puerto='*';
									else Puerto='B';
								}
								PortLink();
								Dibuja();
							}
							if(MouseX>4&&MouseX<13&&MouseY>=12&&MouseY<16) {
								MouseX-=5;
								MouseY-=12;
								unsigned char MSK=128;
								int tmp;
								MSK>>=MouseX;
								if(MouseY==0) {
									tmp=~DDRA;
									DDRA&=~MSK;
									DDRA|=(tmp&MSK);
									if( (*(Memoria.Raw_mem+PIA_CRA)&0x04)==0 )
										*(Memoria.Raw_mem+PIA_DRA)=DDRA;
								}
								else if(MouseY==1) {
									tmp=~DRA;
									DRA&=~MSK;
									DRA|=(tmp&MSK);
									PortLink();
									if( (*(Memoria.Raw_mem+PIA_CRA)&0x04) )
										*(Memoria.Raw_mem+PIA_DRA)=DRA;
								}
								else if(MouseY==2) {
									tmp=~DDRB;
									DDRB&=~MSK;
									DDRB|=(tmp&MSK);
									if( (*(Memoria.Raw_mem+PIA_CRB)&0x04)==0 )
										*(Memoria.Raw_mem+PIA_DRB)=DDRB;
								}
								else if(MouseY==3) {
									tmp=~DRB;
									DRB&=~MSK;
									DRB|=(tmp&MSK);
									PortLink();
									if( (*(Memoria.Raw_mem+PIA_CRB)&0x04) )
										*(Memoria.Raw_mem+PIA_DRB)=DRB;
								}
								//	      Actualiza();
							}
						}
				}
				else if(MouseX>=14&&MouseY==Vista_codigo_Inicia-1) Moviendo=TRUE;
				else if(MouseX>=15&&MouseX<=79) {
					if(MouseY>=Vista_memoria_Inicia&&MouseY<Vista_codigo_Inicia) {
						int pp=0;
						if(Ventana_Activa==CODIGO) {
							Codigo_EditaX=EditaX;
							Codigo_EditaY=EditaY;
						}
						EditaX=MouseX-1;
						EditaY=MouseY-1;
						if(EditaX>38) pp+=2;
						if(EditaX>54) pp+=2;

						if((EditaX-21-pp)%3==0) EditaX++;
						if(EditaX>72) EditaX=72;
						if(EditaX<22) EditaX=22;

						if(EditaX>=36&&EditaX<=38) EditaX=39;
						if(EditaX>=53&&EditaX<=55) EditaX=56;
						Ventana_Activa=MEMORIA;
						gotoxy(EditaX,EditaY);
						Cambio=1;
					}
					if(MouseY>=Vista_codigo_Inicia&&MouseY<Vista_codigo_Inicia+Vista_codigo_Alto) {
						if(Ventana_Activa==MEMORIA) {
							Memoria_EditaX=EditaX;
							Memoria_EditaY=EditaY;
						}
						EditaY=MouseY-1;
						EditaX=15;
						Ventana_Activa=CODIGO;
						gotoxy(EditaX,EditaY);
						Cambio=1;
					}
				}
				else Moviendo=FALSE;
		}
		if((MouseB&MOUSE_LEFT)==0) {
			Moviendo=FALSE;
		}
		if((MouseB&MOUSE_LEFT)&&Moviendo==TRUE) {
			if(OldMouseY!=MouseY) {
				gotoxy(1,1);
				int OldY=Vista_codigo_Inicia-1;
				int oldx=MouseX;
				int oldy=MouseY;
				if(MouseY>22) MouseY=22;
				if(MouseY<2)  MouseY=2;

				Vista_codigo_Inicia=MouseY+1;
				Vista_memoria_Alto=Vista_codigo_Inicia-Vista_memoria_Inicia-1;
				Vista_codigo_Alto=20-Vista_memoria_Alto;

				if(OldY!=MouseY) {
					ShowMouse(FALSE);
					Box(14,1,79,21,COL_GLOBAL_BORDE);
					Linea(14,Vista_codigo_Inicia-1,80,COL_GLOBAL_BORDE);
					Escribe(15,Vista_codigo_Inicia-1,"[CODIGO]",COL_GLOBAL_BORDE);
					Escribe(16,Vista_codigo_Inicia-1,"CODIGO",COL_GLOBAL_ACTIVO);
					Escribe(14,OldY,'³',COL_GLOBAL_BORDE);
					Escribe(80,OldY,'³',COL_GLOBAL_BORDE);
					ShowMouse(TRUE);
					MouseX=oldx;
					MouseY=oldy;
					Cambio=1; 
				}
				if(Ventana_Activa==MEMORIA) { 
					EditaY=1; EditaX=22; 
					if(Vista_memoria_Alto<1) { EditaY=1; EditaX=1; }
				}
				else if(Ventana_Activa==CODIGO) { 
					EditaY=Vista_codigo_Inicia-1; EditaX=15; 
					if(Vista_codigo_Alto<1) { EditaY=1; EditaX=1; }
				}

			}
			while(__kbhit()) __getch();
		}
		else {
			gotoxy(EditaX,EditaY);
			if(__kbhit()) {
				Cambio=1;
				m=__getch();
				if(m==0) n=__getch();
				NoEdit=TRUE;
				if(Ventana_Activa==MEMORIA) {
					NoEdit=FALSE;
					char activo, value;
					if(m>='a'&&m<='f') m-=32;
					if( (m>='A'&&m<='F') || (m>='0'&&m<='9') ) {
						if(m>='A'&&m<='F')      value=m-55;
						else if(m>='0'&&m<='9') value=m-48;
						activo=*(Memoria.Raw_mem+Memoria_Offset);
						if(Memoria_LowHigh=='H') {
							value<<=4;
							activo&=0x0f;
						}
						else activo&=0xf0;
						activo|=value;
						*(Memoria.Raw_mem+Memoria_Offset)=activo;
						m=0;
						n='M';
					}
					else if(m==0   && n=='-') Encendido=0;
					else if(m=='Q' || m=='q') Encendido=0;
					else if(m=='S' || m=='s') Guardar();
					else if(m=='O' || m=='o') Abrir();
					else if(m=='R' || m=='r') Registros();
					else if(m=='U' || m=='u') Muestra_ASM();
					else if(m==240) { m=0; n='?'; }  //
					else if(m==241) { m=0; n='@'; }
					else if(m==242) { m=0; n='C'; }
					else if(m==243) { m=0; n='D'; }
					else if(m==244) { m=0; n='<'; }  //
					else if(m==245) { m=0; n='H'; }  // arriba
					else if(m==246) { m=0; n='P'; }  // abajo

					else if(m==0) NoEdit=TRUE;
					else if(m==8) Reset();
					else if(m>=32) beep();
					else if(m=='`'||(m==0&&n=='>')) {
						COL_FONDO++;
						COL_FONDO&=7;
						ShowMouse(FALSE);
						clrscr(COL_GLOBAL_CLR);
						Dibuja();
					}
					//	Memoria_Offset=0;
					//        char Memoria_LowHigh='H';
				}
				if(NoEdit==TRUE) {
					if(m=='Q'||m=='q') Encendido=0;
					else if(m==0&&n=='-') Encendido=0;
					else if(m=='B'||m=='b') Buscar();
					else if(m=='E'||m=='e') Edita();
					else if(m=='D'||m=='d') Muestra();
					else if(m=='U'||m=='u') Muestra_ASM();
					else if(m=='M'||m=='m') Muestra();
					else if(m=='S'||m=='s') Guardar();
					else if(m=='G'||m=='g') Guardar();
					else if(m=='A'||m=='a') Ensambla(); //abrir
					else if(m=='`'||(m==0&&n=='>')) {
						COL_FONDO++;
						COL_FONDO&=7;
						ShowMouse(FALSE);
						clrscr(COL_GLOBAL_CLR);
						Dibuja();
					}
					else if(m=='O'||m=='o') Abrir();
					else if(m=='L'||m=='l') Abrir();
					else if(m==8) Reset();
					else if(m=='R'||m=='r') Registros();
					else if(m=='F'||m=='f') { m=0; n='='; }
					else if(m==240) { m=0; n='?'; }
					else if(m==241) { m=0; n='@'; }
					else if(m==242) { m=0; n='C'; }
					else if(m==243) { m=0; n='D'; }
					else if(m==244) { m=0; n='<'; }
					else if(m==245) { m=0; n='H'; }  // arriba
					else if(m==246) { m=0; n='P'; }  // abajo
					else if(m==247) { m=0; n='C'; }  // F9
					ShowMouse(TRUE);
				}
				if(m==9) {
					if(Ventana_Activa==CODIGO) {
						Codigo_EditaX=EditaX;
						Codigo_EditaY=EditaY;
						Ventana_Activa=MEMORIA;
						EditaX=Memoria_EditaX;
						EditaY=Memoria_EditaY;
						if(EditaY==0||EditaX==0) {
							EditaY=1;
							EditaX=(Memoria_Offset&0xf)*3+22;
							if(EditaX>=36) EditaX+=2;
							if(EditaX>=53) EditaX+=2;
						}
					}
					else {
						if(Ventana_Activa==MEMORIA) {
							Memoria_EditaX=EditaX;
							Memoria_EditaY=EditaY;
						}
						Ventana_Activa=CODIGO;
						EditaX=Codigo_EditaX;
						EditaY=Codigo_EditaY;
					}
				} else if(m==13) {
					if(Ventana_Activa==MEMORIA) {
						Memoria_EditaX=EditaX;
						Memoria_EditaY=EditaY;
						if(Vista_codigo_Alto<1)
							Resize_Codigo(1);
						EditaX=15;
						EditaY=Vista_codigo_Inicia-1;
						Ventana_Activa=CODIGO;
					}
				} else if(m==27) {
					if(Ventana_Activa==MEMORIA) {
						Memoria_EditaX=EditaX;
						Memoria_EditaY=EditaY;
						if(Vista_codigo_Alto<1)
							Resize_Codigo(1);
						EditaX=15;
						EditaY=Vista_codigo_Inicia-1;
						Ventana_Activa=CODIGO;
					}
				}
				else if(m==0) {
					if(Ventana_Activa==MEMORIA&&Vista_memoria_Alto<1) n=0;
					if(Ventana_Activa==CODIGO &&Vista_codigo_Alto<1)  n=0;
					if(n=='K') {  //izquierda
						if(Ventana_Activa==MEMORIA) {
							int pp=0;
							if(EditaX>38) pp+=2;
							if(EditaX>54) pp+=2;

							if(EditaX==22) { EditaX=72; n='H'; }
							else {
								EditaX--;
								if((EditaX-21-pp)%3==0) EditaX--;
								if(EditaX<22) EditaX=22;

								if(EditaX==37) EditaX=35;
								if(EditaX==54) EditaX=52;

								gotoxy(EditaX,EditaY);
							}
						}
					}
					else if(n=='M') {  //derecha
						if(Ventana_Activa==MEMORIA) {
							int pp=0;
							if(EditaX>35) pp+=2;
							if(EditaX>52) pp+=2;
							if(EditaX==72) { EditaX=22; n='P'; }
							else {
								EditaX++;
								if((EditaX-21-pp)%3==0) EditaX++;
								if(EditaX>72) EditaX=72;

								if(EditaX==37) EditaX=39;
								if(EditaX==54) EditaX=56;
								gotoxy(EditaX,EditaY);
							}
						}
					}
					if(n=='H') {  //arriba
						if(Ventana_Activa==CODIGO) {
							if(EditaY>=Vista_codigo_Inicia) EditaY--;
							else {
								Vista_codigo--;
								if(Vista_codigo<0) Vista_codigo=0xffff;
							}
							gotoxy(EditaX,EditaY);
						}
						else if(Ventana_Activa==MEMORIA) {
							EditaY--;
							if(EditaY<Vista_memoria_Inicia-1) {
								Vista_memoria-=(Vista_memoria_Inicia-EditaY-1);
								if(Vista_memoria<0) Vista_memoria=0xfff;
								EditaY=Vista_memoria_Inicia-1;
							}
							else gotoxy(EditaX,EditaY);
						}
					}
					else if(n=='P') {  //abajo
						if(Ventana_Activa==CODIGO) {
							if(EditaY<21) EditaY++;
							else {
								int bytes_dest=bytesTo(Vista_codigo_Alto-1);
								int bytes=bytes_dest-1;
								while(bytes!=bytes_dest) {
									Vista_codigo++;
									if(Vista_codigo>=Memoria.MemSize) Vista_codigo=0;
									bytes=bytesTo(Vista_codigo_Alto-2);
								}
							}
						}
						else if(Ventana_Activa==MEMORIA) {
							EditaY++;
							if(EditaY>=Vista_memoria_Inicia+Vista_memoria_Alto-1) {
								Vista_memoria++;
								if(Vista_memoria>=(Memoria.MemSize>>4)) Vista_memoria=Vista_memoria-(Memoria.MemSize>>4);
								EditaY=Vista_memoria_Inicia+Vista_memoria_Alto-2;
							}
							else  gotoxy(EditaX,EditaY);
						}
					}
					else if(n=='I') {  //PgUp
						if(Ventana_Activa==CODIGO) {
							int bytes=bytesTo(Vista_codigo_Alto-1)-Vista_codigo;
							if(bytes<0) bytes+=0xffff;
							Vista_codigo-=bytes;
							if(Vista_codigo<0) Vista_codigo+=0xffff;
						}
						else if(Ventana_Activa==MEMORIA) {
							Vista_memoria-=(Vista_memoria_Alto-1);
							if(Vista_memoria<0) Vista_memoria=0xfff+Vista_memoria+1;
						}
					}
					else if(n=='Q') {  //PgDwn
						if(Ventana_Activa==CODIGO) {
							int bytes=bytesTo(Vista_codigo_Alto-2)-Vista_codigo;
							if(bytes<0) bytes+=0xffff;
							Vista_codigo+=bytes;
							if(Vista_codigo>=Memoria.MemSize) Vista_codigo-=0xffff;
						}
						else if(Ventana_Activa==MEMORIA) {
							Vista_memoria+=(Vista_memoria_Alto-1);
							if(Vista_memoria>=(Memoria.MemSize>>4)) Vista_memoria=Vista_memoria-0xfff-1;
						}
					}
					else if(n=='C') {  //F9
						int bytes=bytesTo(EditaY-Vista_codigo_Inicia);
						Togle_BP(bytes);
					}
					else if(n=='G') {  //inicio
						if(Ventana_Activa==CODIGO) {
							Vista_codigo=0;
							EditaY=Vista_codigo_Inicia-1;
						}
						else if(Ventana_Activa==MEMORIA) {
							EditaX=22;
							gotoxy(EditaX,EditaY);
						}
					}
					else if(n=='O') {  //fin
						if(Ventana_Activa==CODIGO)  {
							int bytes=0;
							Vista_codigo=Memoria.MemSize-1;
							while(bytes<Memoria.MemSize-3) {
								Vista_codigo--;
								bytes=bytesTo(Vista_codigo_Alto-2);
							}
							EditaY=Vista_codigo_Alto+Vista_codigo_Inicia-2;
						}
						else if(Ventana_Activa==MEMORIA) {
							EditaX=71;
							gotoxy(EditaX,EditaY);
						}
					}
					else if(n=='D') {  //F10
						Procesa();
						Centra();
					}
					else if(n==';')  //F1
						Ayuda();
					else if(n=='<')  //F2
						Vista_codigo=Micro.PC;
					else if(n=='=')  //F3
						Llenar();
					else if(n=='@') {  //F6
						Animar=50;
						n='?';
					}
					if(n=='?') {  //F5
						int Blow=FALSE;
						int ejecuta=1;
						long p1=0;
						long p2=0;
						unsigned long p3=0;
						unsigned long p3old;
						int ttt;
						time_t inicio, final;
						char anim[16][15]={
							"äù         ",
								"äùø        ",
								"ã  ø       ",
								"â   ù      ",
								"à    ù     ",
								"ß     ø    ",
								"Þ      ø   ",
								"Ý       ù  ",
								"Ý        ù ",
								"Ý         ø",
								"Þ        ø",
								"ß      ù  ",
								"à     ù    ",
								"â   ø      ",
								"ã ø        ",
								"äù         ",
						};
						Numero_comas=TRUE;
						Numero_libre='\0'; ///NLBRE
						long toprom[16];
						for(int l=0;l<16;l++) toprom[l]=0;
						int prom;
						int rrr=0, rrrr=0;
						char o=128, p;
						while(__kbhit()) __getch();
						ShowMouse(FALSE);
						////////////////////////////////////////////////////////////////////////////////////
						Numero_comas=TRUE;
						Numero_libre=0;  ///NLBRE
						Escribe(35,24,str(p3,10,15),COL_GLOBAL_INPUT_MSG);
						Numero_libre='0';
						Numero_comas=FALSE;
						Escribe(2,24,"Ejecutando el programa",COL_GLOBAL_INPUT);
						Escribe(50,24,"[ESC]=detener",COL_GLOBAL_INPUT);
						if(!Animar) Escribe(64,24,"????Kips ",COL_GLOBAL_INPUT);
						inicio=time(NULL);
						while(ejecuta) {
							/////////////////////
							if(p1++>Refresco||Animar) { //10000
								p3+=p1;
								p1=0;
								p2++;
								p2&=0xf;
								if(!Animar) {
									final=time(NULL);
									if(ttt=difftime(final,inicio)) {
										//                  toprom[rrr++]=((p3/ttt))/1000;
										toprom[rrr++]=((p3/ttt))>>10; //>>10
										rrr&=0xf;
										prom=0;
										for(l=0;l<16;l++) prom+=toprom[l];
										prom>>=4; /**/
										Escribe(64,24,prom,COL_GLOBAL_INPUT,10,4);
									}
								}
								else Escribe(24,24,anim[p2],COL_GLOBAL_INPUT_ANI);
								Display();
								if(p2==9) {
									Numero_comas=TRUE;
									Numero_libre=0; ///NLBRE
									Escribe(35,24,str(p3,10,15),COL_GLOBAL_INPUT_MSG);
									Numero_libre='0';
									Numero_comas=FALSE;
								}
							}
							/////////////////////
							Procesa();
							for(int bp=0;bp<MAX_BP;bp++)
								if(BreakPoints[bp].usado)
									if(BreakPoints[bp].offs==Micro.PC) ejecuta=0;

							if(Animar) {
								Centra();
								Actualiza();
								delay(Animar);
							}
							if(__kbhit()) {
								m=__getch();
								if(m==8) Reset();
								else if(m==27) ejecuta=0;
							}
						}
						////////////////////////////////////////////////////////////////////////////////////
						ShowMouse(TRUE); //TERMINA
						Numero_comas=FALSE;
						Numero_libre='0';
						Animar=0;
						Cambio=TRUE;
						Vista_codigo=Micro.PC;
						Box(1,23,79,23,COL_GLOBAL_BORDE);
						if(Blow==TRUE) {
							if(Micro.PC > Vista_codigo+Vista_codigo_Alto-1+duper)
								Vista_codigo=Micro.PC-Vista_codigo_Alto+(Vista_codigo_Alto>>1)+1;
							else if(Micro.PC < Vista_codigo)
								Vista_codigo=Micro.PC-Vista_codigo_Alto+(Vista_codigo_Alto>>1)+1;

							if(Vista_codigo<0) Vista_codigo+=0xffff;
							if(Vista_codigo>=Memoria.MemSize) Vista_codigo=0xffff-Vista_codigo+Vista_codigo_Alto;
						}
					}  // end F5
				}
			} //end if(kbhi());
		} // end else
		if(Boton==1) {
			time_t ahora;
			ahora=time(NULL);
			if(difftime(ahora,Btn_inicio)>1) {
				Boton=0;
				ShowMouse(FALSE);
				Escribe(2,17,"F1    Ayuda",COL_GLOBAL_HELP);
				Escribe(2,18,"F5  Ejecuta",COL_GLOBAL_HELP);
				Escribe(2,19,"F6   Animar",COL_GLOBAL_HELP);
				Escribe(2,20,"O     Abrir",COL_GLOBAL_HELP);
				Escribe(2,21,"S   Guardar",COL_GLOBAL_HELP);
				Escribe(2,22,"Q     Salir",COL_GLOBAL_HELP);
				ShowMouse(TRUE);
			}
		}  
		if(Cambio) {
			ShowMouse(FALSE);
			Actualiza();
			ShowMouse(TRUE);
		}
	}
	delay(200);
	SaveLoadState(SAVE);
	free(Memoria.Raw_mem);
	ShowMouse(FALSE);
	gotoxy(1,1);
	mode3();
	flushkbd();
}
