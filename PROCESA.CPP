#include "procesa.h"
#pragma inline
unsigned char DRA,DRB,DDRA,DDRB, CRA, CRB;
unsigned short CurrentPort;
char Puerto='*';

void beep(int freq) {
	sound(freq);
	delay(100);
	nosound();
}

inline void sendByteA(unsigned char b)
{
	outp(CurrentPort,b);  //+1
}
inline unsigned char readByteA()
{
	return inp(CurrentPort);  //+1
}
inline void sendByteB(unsigned char b)
{
	outp(CurrentPort+2,b);  //+1
}
inline unsigned char readByteB()
{
	return inp(CurrentPort+2);  //+1
}
void PortLink(int raton)
{
	if(CurrentPort==0||Puerto=='0') return;
	unsigned char c, befa=0, afta=0, befb=0, aftb=0;
	if(Puerto=='A'||Puerto=='*') {
		c=readByteA();
		befa=DRA;		// quien entra y quien sale
		c&=~DDRA;		// quien entra
		DRA&=DDRA;		// quien sale
		DRA|=c;			// mezcla (E/S)
		c=DRA&DDRA;		// quien sale
		afta=DRA;
		sendByteA(c);
//		printf(">> %X: %x\n",CurrentPort,c);
	}
	if(Puerto=='B'||Puerto=='*') {
		c=readByteB();
		befb=DRB;
		c&=~DDRB;
		DRB&=DDRB;
		DRB|=c;
		c=DRB&DDRB;
		aftb=DRB;
		sendByteB(c);
	}
	if(befa!=afta||befb!=aftb) { // hubo cambios?
		if(raton) ShowMouse(FALSE);
		Puertos();		// pintamos el estado de los puertos
		if(raton) ShowMouse(TRUE);
	}
}

BP BreakPoints[MAX_BP];
MEMO Memoria;
MC6802 Micro;
int Cambio=0;
long SpeedFactor=0;
int duper, duper2;
int Vista_memoria_Inicia=2;  //2
int Vista_codigo_Inicia=8;  //13

int Vista_memoria=0;
unsigned short Vista_codigo=0;
int Vista_memoria_Alto=Vista_codigo_Inicia-Vista_memoria_Inicia-1;
int Vista_codigo_Alto=20-Vista_memoria_Alto;

int Ventana_Activa=CODIGO;
int EditaX=15, EditaY=Vista_codigo_Inicia-1;
unsigned short Memoria_Offset=0;
char Memoria_LowHigh='H';
void Procesa()
{
	PortLink();
	char *PC = (Memoria.Raw_mem+Micro.PC);
	unsigned short operando=0;
	int bytes=instruccion[*PC];
	if(bytes>=1) operando=*(PC+1);
	if(bytes==2) {
		operando<<=8;
		operando|=*(PC+2);
	}
	unsigned char op=*PC;
	char *mem_operando = (Memoria.Raw_mem+operando);
	unsigned short operas=Micro.IX+(signed char)(operando&0xff);
	char *mem_operando_IX = (Memoria.Raw_mem+operas);

	int A=Micro.A;
	int B=Micro.B;
	int tst=0, tt=0;
	int acarrea, tmp;
	char C=(Micro.CC&CC_Byte_Acarreo)?1:0;
	char N=(Micro.CC&CC_Negativo)?1:0;
	char Z=(Micro.CC&CC_Cero)?1:0;
	char V=(Micro.CC&CC_Sobreflujo)?1:0;
	long esp;
	unsigned short donde;
	unsigned long AfterDark=0;
	int VCF=FALSE;

	///////////////////////////////////////////////////////////////////////////
	// Simulacion de la velocidad /////////////////////////////////////////////
	if(SpeedFactor) {
		long SpeedFactor2=SpeedFactor<<1;
		long SpeedFactor3=SpeedFactor2+SpeedFactor;
		long SpeedFactor4=SpeedFactor<<2;
		long SpeedFactor5=SpeedFactor4+SpeedFactor;
		long SpeedFactor6=SpeedFactor4+SpeedFactor2;
		long SpeedFactor8=SpeedFactor<<3;
		for(esp=0; esp<SpeedFactor2; esp++);
		if(op>=0x20&&op<=0x2f) for(esp=0; esp<SpeedFactor2; esp++);
		else if( (op>=0x90&&op<=0x9f)||
			(op>=0xd0&&op<=0xdf) )
			for(esp=0; esp<SpeedFactor; esp++);
		else if( (op>=0xa0&&op<=0xaf)||
			(op>=0xe0&&op<=0xef) )
			for(esp=0; esp<SpeedFactor3; esp++);
		else if(op>=0x60&&op<=0x6f) {
			if(op!=0x6e) for(esp=0; esp<SpeedFactor5; esp++);
			else for(esp=0; esp<SpeedFactor2; esp++);
		}
		else if(op>=0x70&&op<=0x7f) {
			if(op!=0x7e) for(esp=0; esp<SpeedFactor4; esp++);
			else for(esp=0; esp<SpeedFactor2; esp++);
		}
		else if( (op>=0xb0&&op<=0xbf)||
			(op>=0xf0&&op<=0xff) )
			for(esp=0; esp<SpeedFactor4; esp++);
		else if(op>=0x30&&op<=0x3f) for(esp=0; esp<SpeedFactor2; esp++);

		if((op&0xf==7)&&op>=0x90) for(esp=0; esp<SpeedFactor; esp++);


		if(op==0x8d) for(esp=0; esp<SpeedFactor6; esp++);
		else if(op==0xad||op==0xbd) for(esp=0; esp<SpeedFactor3; esp++);
		else if(op==0x3b) for(esp=0; esp<SpeedFactor6; esp++);
		else if(op==0x39) for(esp=0; esp<SpeedFactor; esp++);
		else if(op==0x3f) for(esp=0; esp<SpeedFactor8; esp++);
		else if(op==0x3e) for(esp=0; esp<SpeedFactor5; esp++);
		else if(op==0x8c||op==0xce||op==0x8e||
			op==0x9c||op==0xde||op==0x9e||
			op==0xbc||op==0xfe||op==0xbe||
			op==0xac||op==0xee||op==0xae) for(esp=0; esp<SpeedFactor; esp++);
		else if(op==0xdf||op==0x9f||
			op==0xef||op==0xaf||
			op==0xff||op==0xbf) for(esp=0; esp<SpeedFactor2; esp++);
	}
	///////////////////////////////////////////////////////////////////////////

	if(op<=0x3f) {
		if(op<=0x1f) {
			if(op==0x00) {
			} else if(op==0x06) { Micro.CC=A;
			} else if(op==0x07) { A=Micro.CC;
			} else if(op==0x08) { Micro.IX++; tst=Micro.IX; AfterDark|=ZCt;   //INX
			} else if(op==0x09) { Micro.IX--; tst=Micro.IX; AfterDark|=ZCt;   //DEX
			} else if(op==0x0a) { AfterDark|=VR;                //CLI
			} else if(op==0x0b) { AfterDark|=VS;
			} else if(op==0x0c) { AfterDark|=CR;                //CLC
			} else if(op==0x0d) { AfterDark|=CS;
			} else if(op==0x0e) { AfterDark|=IR;                //CLI
			} else if(op==0x0f) { AfterDark|=IS;
			} else if(op==0x10) {
				tt=( ( (~B)&0xff ) + 1 );
				if((A&0x80)&&(tt&0x80)) VCF=TRUE;
				A += tt;  //SBA
				A=(A&0xff)|((~A)&0x100); ///TST SUB
				AfterDark|=NCa|ZCa|VCa|CCa;
			} else if(op==0x11) { if((A&0x80)&&(B&0x80)) VCF=TRUE;
			tst=A-B;                      AfterDark|=NCt|ZCt|VCt|CCt;  //CBA
			} else if(op==0x16) { B=A; AfterDark|=NCb|ZCb|VR;
			} else if(op==0x17) { A=B; AfterDark|=NCa|ZCa|VR;
			} else if(op==0x19) {
				int h,l;
				h=((A>>4)&0xf);
				l=(A&0xf);
				if(l>9) {
					l-=10;
					h++;
				}
				if(h>9) {
					h-=10;
					AfterDark|=CS;
				}
				A=h;
				A<<=4;
				A|=l;
				AfterDark|=NCa|ZCa|VCa;  //FALTA SUBREFLUJO
			} else if(op==0x1b) { if((A&0x80)&&(B&0x80)) VCF=TRUE;
			A+=B;                       AfterDark|=HCa|NCa|ZCa|VCa|CCa;  //ABA
			}
			/////////////////////////////////////////////////////////////////////////////
		} else if(op<=0x2f) {
			if(op==0x20) { Micro.PC+=(signed char)(operando&0xff);                 //BRA
			} else if(op==0x22) { if((C|Z)==0) Micro.PC+=(signed char)(operando&0xff);  //BHI
			} else if(op==0x23) { if((C|Z)==1) Micro.PC+=(signed char)(operando&0xff);      //BLS
			} else if(op==0x24) { if(C==0) Micro.PC+=(signed char)(operando&0xff);    //BCC
			} else if(op==0x25) { if(C==1) Micro.PC+=(signed char)(operando&0xff);    //BCS
			} else if(op==0x26) { if(Z==0) Micro.PC+=(signed char)(operando&0xff);        //BNE
			} else if(op==0x27) { if(Z==1) Micro.PC+=(signed char)(operando&0xff);    //BEQ
			} else if(op==0x28) { if(V==0) Micro.PC+=(signed char)(operando&0xff);        //BVC
			} else if(op==0x29) { if(V==1) Micro.PC+=(signed char)(operando&0xff);        //BVS
			} else if(op==0x2a) { if(N==0) Micro.PC+=(signed char)(operando&0xff);        //BPL
			} else if(op==0x2b) { if(N==1) Micro.PC+=(signed char)(operando&0xff);        //BMI
			} else if(op==0x2C) { if((N^V)==0) Micro.PC+=(signed char)(operando&0xff);  //BGE
			} else if(op==0x2d) { if((N^V)==1) Micro.PC+=(signed char)(operando&0xff);      //BLT
			} else if(op==0x2E) { if((Z|(N^V))==0) Micro.PC+=(signed char)(operando&0xff);  //BGT
			} else if(op==0x2f) { if((Z|(N^V))==1) Micro.PC+=(signed char)(operando&0xff);  //BLE
			}
			/////////////////////////////////////////////////////////////////////////////
		} else if(op<=0x3f) {
			if(op==0x30) { Micro.IX=Micro.SP+1;
			} else if(op==0x31) { Micro.SP++;                                 //INS
			} else if(op==0x32) { Micro.SP++;
			A=*(Memoria.Raw_mem+Micro.SP);
			} else if(op==0x33) { Micro.SP++;
			B=*(Memoria.Raw_mem+Micro.SP);
			} else if(op==0x34) { Micro.SP--;                                 //DES
			} else if(op==0x35) { Micro.SP=Micro.IX-1;
			} else if(op==0x36) { *(Memoria.Raw_mem+Micro.SP)=Micro.A;
			Micro.SP--;
			} else if(op==0x37) { *(Memoria.Raw_mem+Micro.SP)=Micro.B;
			Micro.SP--;
			} else if(op==0x39) {
				Micro.SP++;
				Micro.PC=*(Memoria.Raw_mem+Micro.SP);
				Micro.PC<<=8;
				Micro.SP++;
				Micro.PC|=*(Memoria.Raw_mem+Micro.SP);
				Micro.PC--;
			} else if(op==0x3b) {
				Micro.SP++;
				Micro.CC=*(Memoria.Raw_mem+Micro.SP);
				Micro.SP++;
				B=*(Memoria.Raw_mem+Micro.SP);
				Micro.SP++;
				A=*(Memoria.Raw_mem+Micro.SP);
				Micro.SP++;
				Micro.IX=*(Memoria.Raw_mem+Micro.SP);
				Micro.IX<<=8;
				Micro.SP++;
				Micro.IX|=*(Memoria.Raw_mem+Micro.SP);
				Micro.SP++;
				Micro.PC=*(Memoria.Raw_mem+Micro.SP);
				Micro.PC<<=8;
				Micro.SP++;
				Micro.PC|=*(Memoria.Raw_mem+Micro.SP);
				Micro.PC--;
			} else if(op==0x3e) {
				donde=Micro.PC+1;
				*(Memoria.Raw_mem+Micro.SP)=donde&0xff;
				Micro.SP--;
				*(Memoria.Raw_mem+Micro.SP)=donde>>8;
				Micro.SP--;
				*(Memoria.Raw_mem+Micro.SP)=Micro.IX&0xff;
				Micro.SP--;
				*(Memoria.Raw_mem+Micro.SP)=Micro.IX>>8;
				Micro.SP--;
				*(Memoria.Raw_mem+Micro.SP)=Micro.A;
				Micro.SP--;
				*(Memoria.Raw_mem+Micro.SP)=Micro.B;
				Micro.SP--;
				*(Memoria.Raw_mem+Micro.SP)=Micro.CC;
				Micro.SP--;
			} else if(op==0x3f) {
				donde=Micro.PC+1;
				*(Memoria.Raw_mem+Micro.SP)=donde&0xff;
				Micro.SP--;
				*(Memoria.Raw_mem+Micro.SP)=donde>>8;
				Micro.SP--;
				*(Memoria.Raw_mem+Micro.SP)=Micro.IX&0xff;
				Micro.SP--;
				*(Memoria.Raw_mem+Micro.SP)=Micro.IX>>8;
				Micro.SP--;
				*(Memoria.Raw_mem+Micro.SP)=Micro.A;
				Micro.SP--;
				*(Memoria.Raw_mem+Micro.SP)=Micro.B;
				Micro.SP--;
				*(Memoria.Raw_mem+Micro.SP)=Micro.CC;
				Micro.SP--;
				Micro.CC|=CC_Interrupcion;
				Micro.PC=*(Memoria.Raw_mem+0xfffa);
				Micro.PC<<=8;
				Micro.PC|=*(Memoria.Raw_mem+0xfffb);
				Micro.PC--;
			}
			/////////////////////////////////////////////////////////////////////////////
		}
	} else if(op<=0x7f) {
		if(op<=0x4f) {
			if(op==0x40) { A=((~A)&0xff)+1;
			if((A&0xff)==0x80) AfterDark|=VS;
			else AfterDark|=VR;
			if(A&0xff) AfterDark|=CS;
			else AfterDark|=CR;
			AfterDark|=NCa|ZCa;
			} else if(op==0x43) { A=~A;                                 AfterDark|=NCa|ZCa|VR|CS;
			} else if(op==0x44) { if(A&1) AfterDark|=CS;
			else AfterDark|=CR;
			A>>=1;                   AfterDark|=NCa|ZCa|V6;
			} else if(op==0x46) { tmp=C?0x80:0;
			if(A&1) AfterDark|=CS;
			else AfterDark|=CR;
			A>>=1;
			A|=tmp;
			AfterDark|=NCa|ZCa|V6;
			} else if(op==0x47) { tmp=A&0x80;
			if(A&1) AfterDark|=CS;
			else AfterDark|=CR;
			A>>=1;
			A|=tmp;                     AfterDark|=NCa|ZCa|V6;
			} else if(op==0x48) { A<<=1;                      AfterDark|=NCa|ZCa|V6|CCa;
			} else if(op==0x49) { A<<=1;
			A|=C;
			AfterDark|=NCa|ZCa|V6|CCa;
			} else if(op==0x4a) { if((A&0xff)==0x80) AfterDark|=VS;
			else AfterDark|=VR;
			A--;
			AfterDark|=NCa|ZCa;
			} else if(op==0x4c) { if((A&0xff)==0x7f) AfterDark|=VS;
			else AfterDark|=VR;
			A++;
			AfterDark|=NCa|ZCa;
			} else if(op==0x4D) { AfterDark|=NCa|ZCa|VR|CR;
			} else if(op==0x4f) { A=0;                          AfterDark|=NR|ZS|VR|CR;  //CLR A
			}
			/////////////////////////////////////////////////////////////////////////////
		} else if(op<=0x5f) {
			if(op==0x50) { B=((~B)&0xff)+1;
			if((B&0xff)==0x80) AfterDark|=VS;
			else AfterDark|=VR;
			if(B&0xff) AfterDark|=CS;
			else AfterDark|=CR;
			AfterDark|=NCb|ZCb;
			} else if(op==0x53) { B=~B;                                 AfterDark|=NCb|ZCb|VR|CS;
			} else if(op==0x54) { if(B&1) AfterDark|=CS;
			else AfterDark|=CR;
			B>>=1;                   AfterDark|=NCb|ZCb|V6;
			} else if(op==0x56) { tmp=C?0x80:0;
			if(B&1) AfterDark|=CS;
			else AfterDark|=CR;
			B>>=1;
			B|=tmp;
			AfterDark|=NCb|ZCb|V6;
			} else if(op==0x57) { tmp=B&0x80;
			if(B&1) AfterDark|=CS;
			else AfterDark|=CR;
			B>>=1;
			B|=tmp;                     AfterDark|=NCb|ZCb|V6;
			} else if(op==0x58) { B<<=1;                      AfterDark|=NCb|ZCb|V6|CCb;
			} else if(op==0x59) { B<<=1;
			B|=C;
			AfterDark|=NCb|ZCb|V6|CCb;
			} else if(op==0x5a) { if((B&0xff)==0x80) AfterDark|=VS;
			else AfterDark|=VR;
			B--;
			AfterDark|=NCb|ZCb;
			} else if(op==0x5c) { if((B&0xff)==0x7f) AfterDark|=VS;
			else AfterDark|=VR;
			B++;
			AfterDark|=NCb|ZCb;
			} else if(op==0x5D) { AfterDark|=NCb|ZCb|VR|CR;
			} else if(op==0x5f) { B=0;                          AfterDark|=NR|ZS|VR|CR;  //CLR B
			}
			/////////////////////////////////////////////////////////////////////////////
		} else if(op<=0x6f) {
			if(op==0x60) { tst=(*mem_operando_IX);
			tst=((~tst)&0xff)+1;
			if((tst&0xff)==0x80) AfterDark|=VS;
			else AfterDark|=VR;
			if(tst&0xff) AfterDark|=CS;
			else AfterDark|=CR;
			(*mem_operando_IX)=tst;
			AfterDark|=NCt|ZCt;
			} else if(op==0x63) { *mem_operando_IX=~(*mem_operando_IX); AfterDark|=NCx|ZCx|VR|CS; //COM
			} else if(op==0x64) { if((*mem_operando_IX)&1) AfterDark|=CS;  //LSR
			else AfterDark|=CR;
			(*mem_operando_IX)>>=1;  AfterDark|=NCx|ZCx|V6;
			} else if(op==0x66) { tmp=C?0x80:0;
			tst=*mem_operando_IX;
			if(tst&1) AfterDark|=CS;
			else AfterDark|=CR;
			tst>>=1;
			tst|=tmp;
			(*mem_operando_IX)=tst;
			AfterDark|=NCt|ZCt|V6;
			} else if(op==0x67) { tmp=(*mem_operando_IX)&0x80;                         //ASR
			if((*mem_operando_IX)&1) AfterDark|=CS;
			else AfterDark|=CR;
			(*mem_operando_IX)>>=1;
			(*mem_operando_IX)|=tmp;    AfterDark|=NCx|ZCx|V6;
			} else if(op==0x68) { tst=(*mem_operando_IX)<<1; (*mem_operando_IX)=tst; AfterDark|=NCt|ZCt|V6|CCt;  //ASL
			} else if(op==0x69) { tst=*mem_operando_IX;
			tst<<=1;
			tst|=C;
			(*mem_operando_IX)=tst;
			AfterDark|=NCt|ZCt|V6|CCt;
			} else if(op==0x6a) { if(((*mem_operando_IX)&0xff)==0x80) AfterDark|=VS;
			else AfterDark|=VR;
			(*mem_operando_IX)--;
			AfterDark|=NCx|ZCx;
			} else if(op==0x6c) { if(((*mem_operando_IX)&0xff)==0x7f) AfterDark|=VS;
			else AfterDark|=VR;
			(*mem_operando_IX)++;
			AfterDark|=NCx|ZCx;
			} else if(op==0x6D) { tst=*mem_operando_IX; AfterDark|=NCt|ZCt|VR|CR;
			} else if(op==0x6e) { Micro.PC=operas-2;
			} else if(op==0x6f) { *mem_operando_IX=0;           AfterDark|=NR|ZS|VR|CR;  //CLR
			}
			/////////////////////////////////////////////////////////////////////////////
		} else if(op<=0x7f) {
			if(op==0x70) { tst=(*mem_operando);
			tst=((~tst)&0xff)+1;
			if((tst&0xff)==0x80) AfterDark|=VS;
			else AfterDark|=VR;
			if(tst&0xff) AfterDark|=CS;
			else AfterDark|=CR;
			(*mem_operando)=tst;
			AfterDark|=NCt|ZCt;
			} else if(op==0x73) { *mem_operando=~(*mem_operando);       AfterDark|=NCm|ZCm|VR|CS;
			} else if(op==0x74) { if((*mem_operando)&1) AfterDark|=CS;
			else AfterDark|=CR;
			(*mem_operando)>>=1;     AfterDark|=NCm|ZCm|V6;
			} else if(op==0x76) { tmp=C?0x80:0;
			tst=*mem_operando;
			if(tst&1) AfterDark|=CS;
			else AfterDark|=CR;
			tst>>=1;
			tst|=tmp;
			(*mem_operando)=tst;
			AfterDark|=NCt|ZCt|V6;
			} else if(op==0x77) { tmp=(*mem_operando)&0x80;
			if((*mem_operando)&1) AfterDark|=CS;
			else AfterDark|=CR;
			(*mem_operando)>>=1;
			(*mem_operando)|=tmp;       AfterDark|=NCm|ZCm|V6;
			} else if(op==0x78) { tst=(*mem_operando)<<1; (*mem_operando)=tst; AfterDark|=NCt|ZCt|V6|CCt;
			} else if(op==0x79) { tst=*mem_operando;
			tst<<=1;
			tst|=C;
			(*mem_operando)=tst;
			AfterDark|=NCt|ZCt|V6|CCt;
			} else if(op==0x7a) { if(((*mem_operando)&0xff)==0x80) AfterDark|=VS;
			else AfterDark|=VR;
			(*mem_operando)--;
			AfterDark|=NCm|ZCm;
			} else if(op==0x7c) { if(((*mem_operando)&0xff)==0x7f) AfterDark|=VS;
			else AfterDark|=VR;
			(*mem_operando)++;
			AfterDark|=NCm|ZCm;
			} else if(op==0x7D) { tst=*mem_operando;    AfterDark|=NCt|ZCt|VR|CR;
			} else if(op==0x7e) { Micro.PC=operando-3;
			} else if(op==0x7f) { *mem_operando=0;              AfterDark|=NR|ZS|VR|CR;
			}
			/////////////////////////////////////////////////////////////////////////////
		}
	} else {
		if(op<=0x8f) {
			if(op==0x80) {
				tt=( ( (~operando)&0xff ) + 1 );
				if((A&0x80)&&(tt&0x80)) VCF=TRUE;
				A += tt;
				A=(A&0xff)|((~A)&0x100); ///TST SUB
				AfterDark|=NCa|ZCa|VCa|CCa;
			} else if(op==0x81) { if((A&0x80)&&(operando&0x80)) VCF=TRUE;
			tst=A-operando;               AfterDark|=NCt|ZCt|VCt|CCt;  //CMP A
			} else if(op==0x82) {
				tt=( ( (~(operando+C))&0xff ) + 1 );
				if((A&0x80)&&(tt&0x80)) VCF=TRUE;
				A += tt;
				A=(A&0xff)|((~A)&0x100); ///TST SUB
				AfterDark|=NCa|ZCa|VCa|CCa;
			} else if(op==0x84) { A&=operando;                AfterDark|=NCa|ZCa|VR;  //AND B
			} else if(op==0x85) { tst=A&operando;               AfterDark|=NCt|ZCt|VR;  //BIT A
			} else if(op==0x86) { A=operando;         AfterDark|=NCa|ZCa|VR; //LDA A
			} else if(op==0x88) { A^=operando;                AfterDark|=NCa|ZCa|VR;  //EOR A
			} else if(op==0x89) { if((A&0x80)&&(operando&0x80)) VCF=TRUE;
			A+=operando+C;              AfterDark|=HCa|NCa|ZCa|VCa|CCa;  //ADC A
			} else if(op==0x8a) { A|=operando;                AfterDark|=NCa|ZCa|VR;  //OR A
			} else if(op==0x8b) { if((A&0x80)&&(operando&0x80)) VCF=TRUE;
			A+=operando;                AfterDark|=HCa|NCa|ZCa|VCa|CCa;  //ADD A
			} else if(op==0x8c) { tst=Micro.IX-operando;               AfterDark|=N9|ZCt|V8;
			} else if(op==0x8d) { //BSR
				donde=Micro.PC+2;
				*(Memoria.Raw_mem+Micro.SP)=(donde&0xff);
				Micro.SP--;
				*(Memoria.Raw_mem+Micro.SP)=(donde>>8);
				Micro.SP--;
				Micro.PC+=(signed char)(operando&0xff);
			} else if(op==0x8e) { Micro.SP=operando;
			tst=Micro.SP;
			AfterDark|=N9|ZCt|VR;
			}
			/////////////////////////////////////////////////////////////////////////////
		} else if(op<=0x9f) {
			if(op==0x90) {
				tmp=*mem_operando;
				tt=( ( (~tmp)&0xff ) + 1 );
				if((A&0x80)&&(tt&0x80)) VCF=TRUE;
				A += tt;
				A=(A&0xff)|((~A)&0x100); ///TST SUB
				AfterDark|=NCa|ZCa|VCa|CCa;
			} else if(op==0x91) { if((A&0x80)&&((*mem_operando)&0x80)) VCF=TRUE;
			tst=A-*mem_operando;          AfterDark|=NCt|ZCt|VCt|CCt;
			} else if(op==0x92) {
				tmp=*mem_operando;
				tt=( ( (~(tmp+C))&0xff ) + 1 );
				if((A&0x80)&&(tt&0x80)) VCF=TRUE;
				A += tt;
				A=(A&0xff)|((~A)&0x100); ///TST SUB
				AfterDark|=NCa|ZCa|VCa|CCa;
			} else if(op==0x94) { A&=*mem_operando;           AfterDark|=NCa|ZCa|VR;
			} else if(op==0x95) { tst=A&*mem_operando;          AfterDark|=NCt|ZCt|VR;
			} else if(op==0x96) { A=*mem_operando;    AfterDark|=NCa|ZCa|VR;
			} else if(op==0x97) { *mem_operando=Micro.A;    AfterDark|=NCa|ZCa|VR;
			} else if(op==0x98) { A^=*mem_operando;           AfterDark|=NCa|ZCa|VR;
			} else if(op==0x99) { if((A&0x80)&&((*mem_operando)&0x80)) VCF=TRUE;
			A+=*mem_operando+C;         AfterDark|=HCa|NCa|ZCa|VCa|CCa;
			} else if(op==0x9a) { A|=*mem_operando;           AfterDark|=NCa|ZCa|VR;
			} else if(op==0x9b) { if((A&0x80)&&((*mem_operando)&0x80)) VCF=TRUE;
			A+=*mem_operando;           AfterDark|=HCa|NCa|ZCa|VCa|CCa;
			} else if(op==0x9c) {
				tmp=*mem_operando;
				tmp<<=8;
				tmp|=*(mem_operando+1);
				tst=Micro.IX-tmp;
				AfterDark|=N9|ZCt|V8;
			} else if(op==0x9e) { tst=*mem_operando;
			tst<<=8;
			tst|=*(mem_operando+1);
			Micro.SP=tst;
			AfterDark|=N9|ZCt|VR;
			} else if(op==0x9f) { *mem_operando=Micro.SP>>8;
			*(mem_operando+1)=Micro.SP&0xff;
			tst=Micro.SP;
			AfterDark|=N9|ZCt|VR;
			}
			/////////////////////////////////////////////////////////////////////////////
		} else if(op<=0xaf) {
			if(op==0xa0) {
				tmp=*mem_operando_IX;
				tt=( ( (~tmp)&0xff ) + 1 );
				if((A&0x80)&&(tt&0x80)) VCF=TRUE;
				A += tt;
				A=(A&0xff)|((~A)&0x100); ///TST SUB
				AfterDark|=NCa|ZCa|VCa|CCa;
			} else if(op==0xa1) { if((A&0x80)&&((*mem_operando_IX)&0x80)) VCF=TRUE;
			tst=A-*mem_operando_IX;       AfterDark|=NCt|ZCt|VCt|CCt;
			} else if(op==0xa2) {
				tmp=*mem_operando_IX;
				tt=( ( (~(tmp+C))&0xff ) + 1 );
				if((A&0x80)&&(tt&0x80)) VCF=TRUE;
				A += tt;
				A=(A&0xff)|((~A)&0x100); ///TST SUB
				AfterDark|=NCa|ZCa|VCa|CCa;
			} else if(op==0xa4) { A&=*mem_operando_IX;        AfterDark|=NCa|ZCa|VR;
			} else if(op==0xa5) { tst=A&*mem_operando_IX;       AfterDark|=NCt|ZCt|VR;
			} else if(op==0xa6) { A=*mem_operando_IX; AfterDark|=NCa|ZCa|VR;
			} else if(op==0xa7) { *mem_operando_IX=Micro.A; AfterDark|=NCa|ZCa|VR;
			} else if(op==0xa8) { A^=*mem_operando_IX;        AfterDark|=NCa|ZCa|VR;
			} else if(op==0xa9) { if((A&0x80)&&((*mem_operando_IX)&0x80)) VCF=TRUE;
			A+=*mem_operando_IX+C;      AfterDark|=HCa|NCa|ZCa|VCa|CCa;
			} else if(op==0xaa) { A|=*mem_operando_IX;        AfterDark|=NCa|ZCa|VR;
			} else if(op==0xab) { if((A&0x80)&&((*mem_operando_IX)&0x80)) VCF=TRUE;
			A+=*mem_operando_IX;        AfterDark|=HCa|NCa|ZCa|VCa|CCa;
			} else if(op==0xac) {
				tmp=*mem_operando_IX;
				tmp<<=8;
				tmp|=*(mem_operando_IX+1);
				tst=Micro.IX-tmp;
				AfterDark|=N9|ZCt|V8;
			} else if(op==0xad) {
				donde=Micro.PC+2;
				*(Memoria.Raw_mem+Micro.SP)=donde&0xff;
				Micro.SP--;
				*(Memoria.Raw_mem+Micro.SP)=donde>>8;
				Micro.SP--;
				Micro.PC=operas-2;
			} else if(op==0xae) { tst=*mem_operando_IX;
			tst<<=8;
			tst|=*(mem_operando_IX+1);
			Micro.SP=tst;
			AfterDark|=N9|ZCt|VR;
			} else if(op==0xaf) { *mem_operando_IX=Micro.SP>>8;
			*(mem_operando_IX+1)=Micro.SP&0xff;
			tst=Micro.SP;
			AfterDark|=N9|ZCt|VR;
			}
			/////////////////////////////////////////////////////////////////////////////
		} else if(op<=0xbf) {
			if(op==0xb0) {
				tmp=*mem_operando;
				tt=( ( (~tmp)&0xff ) + 1 );
				if((A&0x80)&&(tt&0x80)) VCF=TRUE;
				A += tt;
				A=(A&0xff)|((~A)&0x100); ///TST SUB
				AfterDark|=NCa|ZCa|VCa|CCa;
			} else if(op==0xb1) { if((A&0x80)&&((*mem_operando)&0x80)) VCF=TRUE;
			tst=A-*mem_operando;          AfterDark|=NCt|ZCt|VCt|CCt;
			} else if(op==0xb2) {
				tmp=*mem_operando;
				tt=( ( (~(tmp+C))&0xff ) + 1 );
				if((A&0x80)&&(tt&0x80)) VCF=TRUE;
				A += tt;
				A=(A&0xff)|((~A)&0x100); ///TST SUB
				AfterDark|=NCa|ZCa|VCa|CCa;
			} else if(op==0xb4) { A&=*mem_operando;           AfterDark|=NCa|ZCa|VR;
			} else if(op==0xb5) { tst=A&*mem_operando;          AfterDark|=NCt|ZCt|VR;
			} else if(op==0xb6) { A=*mem_operando;    AfterDark|=NCa|ZCa|VR;
			} else if(op==0xb7) { *mem_operando=Micro.A;    AfterDark|=NCa|ZCa|VR;
			} else if(op==0xb8) { A^=*mem_operando;           AfterDark|=NCa|ZCa|VR;
			} else if(op==0xb9) { if((A&0x80)&&((*mem_operando)&0x80)) VCF=TRUE;
			A+=*mem_operando+C;         AfterDark|=HCa|NCa|ZCa|VCa|CCa;
			} else if(op==0xba) { A|=*mem_operando;           AfterDark|=NCa|ZCa|VR;
			} else if(op==0xbb) { if((A&0x80)&&((*mem_operando)&0x80)) VCF=TRUE;
			A+=*mem_operando;           AfterDark|=HCa|NCa|ZCa|VCa|CCa;
			} else if(op==0xbc) {
				tmp=*mem_operando;
				tmp<<=8;
				tmp|=*(mem_operando+1);
				tst=Micro.IX-tmp;
				AfterDark|=N9|ZCt|V8;
			} else if(op==0xbd) {
				donde=Micro.PC+3;
				*(Memoria.Raw_mem+Micro.SP)=donde&0xff;
				Micro.SP--;
				*(Memoria.Raw_mem+Micro.SP)=donde>>8;
				Micro.SP--;
				Micro.PC=operando-3;
			} else if(op==0xbe) { tst=*mem_operando;
			tst<<=8;
			tst|=*(mem_operando+1);
			Micro.SP=tst;
			AfterDark|=N9|ZCt|VR;
			} else if(op==0xbf) { *mem_operando=Micro.SP>>8;
			*(mem_operando+1)=Micro.SP&0xff;
			tst=Micro.SP;
			AfterDark|=N9|ZCt|VR;
			}
			/////////////////////////////////////////////////////////////////////////////
		} else if(op<=0xcf) {
			if(op==0xc0) {
				tt=( ( (~operando)&0xff ) + 1 );
				if((B&0x80)&&(tt&0x80)) VCF=TRUE;
				B += tt;
				B=(B&0xff)|((~B)&0x100); ///TST SUB
				AfterDark|=NCb|ZCb|VCb|CCb;
			} else if(op==0xc1) { if((B&0x80)&&(operando&0x80)) VCF=TRUE;
			tst=B-operando;               AfterDark|=NCt|ZCt|VCt|CCt;  //CMP B
			} else if(op==0xc2) {
				tt=( ( (~(operando+C))&0xff ) + 1 );
				if((B&0x80)&&(tt&0x80)) VCF=TRUE;
				B += tt;
				B=(B&0xff)|((~B)&0x100); ///TST SUB
				AfterDark|=NCa|ZCa|VCa|CCa;
			} else if(op==0xc4) { B&=operando;                AfterDark|=NCb|ZCb|VR;  //AND B
			} else if(op==0xc5) { tst=B&operando;               AfterDark|=NCt|ZCt|VR;  //BIT B
			} else if(op==0xc6) { B=operando;         AfterDark|=NCb|ZCb|VR; //LDA B
			} else if(op==0xc8) { B^=operando;                AfterDark|=NCb|ZCb|VR;  //EOR B
			} else if(op==0xc9) { if((B&0x80)&&(operando&0x80)) VCF=TRUE;
			B+=operando+C;              AfterDark|=HCb|NCb|ZCb|VCb|CCb;  //ADC B
			} else if(op==0xca) { B|=operando;                AfterDark|=NCb|ZCb|VR;  //OR B
			} else if(op==0xcb) { if((B&0x80)&&(operando&0x80)) VCF=TRUE;
			B+=operando;                AfterDark|=HCb|NCb|ZCb|VCb|CCb;  //ADD B
			} else if(op==0xce) { Micro.IX=operando;
			tst=Micro.IX;
			AfterDark|=N9|ZCt|VR;
			}
			/////////////////////////////////////////////////////////////////////////////
		} else if(op<=0xdf) {
			if(op==0xd0) {
				tmp=*mem_operando;
				tt=( ( (~tmp)&0xff ) + 1 );
				if((B&0x80)&&(tt&0x80)) VCF=TRUE;
				B += tt;
				B=(B&0xff)|((~B)&0x100); ///TST SUB
				AfterDark|=NCb|ZCb|VCb|CCb;
			} else if(op==0xd1) { if((B&0x80)&&((*mem_operando)&0x80)) VCF=TRUE;
			tst=B-*mem_operando;          AfterDark|=NCt|ZCt|VCt|CCt;
			} else if(op==0xd2) {
				tmp=*mem_operando;
				tt=( ( (~(tmp+C))&0xff ) + 1 );
				if((B&0x80)&&(tt&0x80)) VCF=TRUE;
				B += tt;
				B=(B&0xff)|((~B)&0x100); ///TST SUB
				AfterDark|=NCa|ZCa|VCa|CCa;
			} else if(op==0xd4) { B&=*mem_operando;           AfterDark|=NCb|ZCb|VR;
			} else if(op==0xd5) { tst=B&*mem_operando;          AfterDark|=NCt|ZCt|VR;
			} else if(op==0xd6) { B=*mem_operando;    AfterDark|=NCb|ZCb|VR;
			} else if(op==0xd7) { *mem_operando=Micro.B;    AfterDark|=NCb|ZCb|VR;
			} else if(op==0xd8) { B^=*mem_operando;           AfterDark|=NCb|ZCb|VR;
			} else if(op==0xd9) { if((B&0x80)&&((*mem_operando)&0x80)) VCF=TRUE;
			B+=*mem_operando+C;         AfterDark|=HCb|NCb|ZCb|VCb|CCb;
			} else if(op==0xda) { B|=*mem_operando;           AfterDark|=NCb|ZCb|VR;
			} else if(op==0xdb) { if((B&0x80)&&((*mem_operando)&0x80)) VCF=TRUE;
			B+=*mem_operando;           AfterDark|=HCb|NCb|ZCb|VCb|CCb;
			} else if(op==0xde) { tst=*mem_operando;
			tst<<=8;
			tst|=*(mem_operando+1);
			Micro.IX=tst;
			AfterDark|=N9|ZCt|VR;
			} else if(op==0xdf) { *mem_operando=Micro.IX>>8;
			*(mem_operando+1)=Micro.IX&0xff;
			tst=Micro.IX;
			AfterDark|=N9|ZCt|VR;
			}
			/////////////////////////////////////////////////////////////////////////////
		} else if(op<=0xef) {
			if(op==0xe0) {
				tmp=*mem_operando_IX;
				tt=( ( (~tmp)&0xff ) + 1 );
				if((B&0x80)&&(tt&0x80)) VCF=TRUE;
				B += tt;
				B=(B&0xff)|((~B)&0x100); ///TST SUB
				AfterDark|=NCb|ZCb|VCb|CCb;
			} else if(op==0xe1) { if((B&0x80)&&((*mem_operando_IX)&0x80)) VCF=TRUE;
			tst=B-*mem_operando_IX;       AfterDark|=NCt|ZCt|VCt|CCt;
			} else if(op==0xe2) {
				tmp=*mem_operando_IX;
				tt=( ( (~(tmp+C))&0xff ) + 1 );
				if((B&0x80)&&(tt&0x80)) VCF=TRUE;
				B += tt;
				B=(B&0xff)|((~B)&0x100); ///TST SUB
				AfterDark|=NCa|ZCa|VCa|CCa;
			} else if(op==0xe4) { B&=*mem_operando_IX;        AfterDark|=NCb|ZCb|VR;
			} else if(op==0xe5) { tst=B&*mem_operando_IX;       AfterDark|=NCt|ZCt|VR;
			} else if(op==0xe6) { B=*mem_operando_IX; AfterDark|=NCb|ZCb|VR;
			} else if(op==0xe7) { *mem_operando_IX=Micro.B; AfterDark|=NCb|ZCb|VR;
			} else if(op==0xe8) { B^=*mem_operando_IX;        AfterDark|=NCb|ZCb|VR;
			} else if(op==0xe9) { if((B&0x80)&&((*mem_operando_IX)&0x80)) VCF=TRUE;
			B+=*mem_operando_IX+C;      AfterDark|=HCb|NCb|ZCb|VCb|CCb;
			} else if(op==0xea) { B|=*mem_operando_IX;        AfterDark|=NCb|ZCb|VR;
			} else if(op==0xeb) { if((B&0x80)&&((*mem_operando_IX)&0x80)) VCF=TRUE;
			B+=*mem_operando_IX;        AfterDark|=HCb|NCb|ZCb|VCb|CCb;
			} else if(op==0xee) { tst=*mem_operando_IX;
			tst<<=8;
			tst|=*(mem_operando_IX+1);
			Micro.IX=tst;
			AfterDark|=N9|ZCt|VR;
			} else if(op==0xef) { *mem_operando_IX=Micro.IX>>8;
			*(mem_operando_IX+1)=Micro.IX&0xff;
			tst=Micro.IX;
			AfterDark|=N9|ZCt|VR;
			}
			/////////////////////////////////////////////////////////////////////////////
		} else if(op<=0xff) {
			if(op==0xf0) {
				tmp=*mem_operando;
				tt=( ( (~tmp)&0xff ) + 1 );
				if((B&0x80)&&(tt&0x80)) VCF=TRUE;
				B += tt;
				B=(B&0xff)|((~B)&0x100); ///TST SUB
				AfterDark|=NCb|ZCb|VCb|CCb;
			} else if(op==0xf1) { if((B&0x80)&&((*mem_operando)&0x80)) VCF=TRUE;
			tst=B-*mem_operando;          AfterDark|=NCt|ZCt|VCt|CCt;
			} else if(op==0xf2) {
				tmp=*mem_operando;
				tt=( ( (~(tmp+C))&0xff ) + 1 );
				if((B&0x80)&&(tt&0x80)) VCF=TRUE;
				B += tt;
				B=(B&0xff)|((~B)&0x100); ///TST SUB
				AfterDark|=NCa|ZCa|VCa|CCa;
			} else if(op==0xf4) { B&=*mem_operando;           AfterDark|=NCb|ZCb|VR;
			} else if(op==0xf5) { tst=B&*mem_operando;          AfterDark|=NCt|ZCt|VR;
			} else if(op==0xf6) { B=*mem_operando;    AfterDark|=NCb|ZCb|VR;
			} else if(op==0xf7) { *mem_operando=Micro.B;    AfterDark|=NCb|ZCb|VR;
			} else if(op==0xf8) { B^=*mem_operando;           AfterDark|=NCb|ZCb|VR;
			} else if(op==0xf9) { if((B&0x80)&&((*mem_operando)&0x80)) VCF=TRUE;
			B+=*mem_operando+C;         AfterDark|=HCb|NCb|ZCb|VCb|CCb;
			} else if(op==0xfa) { B|=*mem_operando;           AfterDark|=NCb|ZCb|VR;
			} else if(op==0xfb) { if((B&0x80)&&((*mem_operando)&0x80)) VCF=TRUE;
			B+=*mem_operando;           AfterDark|=HCb|NCb|ZCb|VCb|CCb;
			} else if(op==0xfe) { tst=*mem_operando;
			tst<<=8;
			tst|=*(mem_operando+1);
			Micro.IX=tst;
			AfterDark|=N9|ZCt|VR;
			} else if(op==0xff) { *mem_operando=Micro.IX>>8;
			*(mem_operando+1)=Micro.IX&0xff;
			tst=Micro.IX;
			AfterDark|=N9|ZCt|VR;
			}
		}  // end ifs for speed
	}  //end ifs del superspeed de 4 en 4
	/////////////////////////////////////////////////////////////////////////////
	Micro.A=A&0xff;
	Micro.B=B&0xff;

	unsigned long Fnc=AfterDark&0x0fffffff;
	unsigned char SubFnc=AfterDark>>28;

	if(Fnc&CCq) {
		if(SubFnc==1) {
			if(A&0x100) Fnc|=CS;
			else Fnc|=CR;
		}
		else if(SubFnc==2) {
			if(B&0x100) Fnc|=CS;
			else Fnc|=CR;
		}
		else if(SubFnc==3) {
			if(*mem_operando&0x100) Fnc|=CS;
			else Fnc|=CR;
		}
		else if(SubFnc==4) {
			if(*mem_operando_IX&0x100) Fnc|=CS;
			else Fnc|=CR;
		}
		else if(SubFnc==5) {
			if(tst&0x100) Fnc|=CS;
			else Fnc|=CR;
		}
	}
	if((Fnc&VC)&&VCF) {
		if(SubFnc==1) {
			if((A&0x80)==0) Fnc|=VS;
			else Fnc|=VR;
		}
		else if(SubFnc==2) {
			if((B&0x80)==0) Fnc|=VS;
			else Fnc|=VR;
		}
		else if(SubFnc==5) {
			if((tmp&0x80)==0) Fnc|=VS;
			else Fnc|=VR;
		}
		//FALTA
	}
	if(Fnc&ZC) {
		if(SubFnc==1) {
			if((A&0xff)==0) Fnc|=ZS;
			else Fnc|=ZR;
		}
		else if(SubFnc==2) {
			if((B&0xff)==0) Fnc|=ZS;
			else Fnc|=ZR;
		}
		else if(SubFnc==3) {
			if(*mem_operando==0) Fnc|=ZS;
			else Fnc|=ZR;
		}
		else if(SubFnc==4) {
			if(*mem_operando_IX==0) Fnc|=ZS;
			else Fnc|=ZR;
		}
		else if(SubFnc==5) {
			if((tst&0xff)==0) Fnc|=ZS;
			else Fnc|=ZR;
		}
	}
	if(Fnc&NC) {
		if(SubFnc==1) {
			if(A&0x80) Fnc|=NS;
			else Fnc|=NR;
		}
		else if(SubFnc==2) {
			if(B&0x80) Fnc|=NS;
			else Fnc|=NR;
		}
		else if(SubFnc==3) {
			if(*mem_operando&0x80) Fnc|=NS;
			else Fnc|=NR;
		}
		else if(SubFnc==4) {
			if(*mem_operando_IX&0x80) Fnc|=NS;
			else Fnc|=NR;
		}
		else if(SubFnc==5) {
			if(tst&0x80) Fnc|=NS;
			else Fnc|=NR;
		}
	}
	if(Fnc&HC) {
		if(SubFnc==1) {
			if(A&0x10) Fnc|=HS;
			else Fnc|=HR;
		}
		else if(SubFnc==2) {
			if(B&0x10) Fnc|=HS;
			else Fnc|=HR;
		}
		else if(SubFnc==3) {
			if(*mem_operando&0x10) Fnc|=HS;
			else Fnc|=HR;
		}
		else if(SubFnc==4) {
			if(*mem_operando_IX&0x10) Fnc|=HS;
			else Fnc|=HR;
		}
		else if(SubFnc==5) {
			if(tst&0x10) Fnc|=HS;
			else Fnc|=HR;
		}
	}
	if(Fnc&N9) {
		if(tst&0x8000) Fnc|=NS;
		else Fnc|=NR;
	}
	if(Fnc&HR) Micro.CC&=~CC_Nibble_Acarreo;
	if(Fnc&HS) Micro.CC|=CC_Nibble_Acarreo;
	if(Fnc&IR) Micro.CC&=~CC_Interrupcion;
	if(Fnc&IS) Micro.CC|=CC_Interrupcion;
	if(Fnc&NR) Micro.CC&=~CC_Negativo;
	if(Fnc&NS) Micro.CC|=CC_Negativo;
	if(Fnc&ZR) Micro.CC&=~CC_Cero;
	if(Fnc&ZS) Micro.CC|=CC_Cero;
	if(Fnc&VR) Micro.CC&=~CC_Sobreflujo;
	if(Fnc&VS) Micro.CC|=CC_Sobreflujo;
	if(Fnc&CR) Micro.CC&=~CC_Byte_Acarreo;
	if(Fnc&CS) Micro.CC|=CC_Byte_Acarreo;

	if(Fnc&V8) {
		//FALTA
	}
	if(Fnc&V6) {
		C=(Micro.CC&CC_Byte_Acarreo)?1:0;
		N=(Micro.CC&CC_Negativo)?1:0;
		if(N^C) Micro.CC|=CC_Sobreflujo;
		else Micro.CC&=~CC_Sobreflujo;
	}
	Micro.PC+=(instruccion[op]+1);
}

void Reset()
{
	//  beep(2000);
	*(Memoria.Raw_mem+Micro.SP)=Micro.PC&0xff;
	Micro.SP--;
	*(Memoria.Raw_mem+Micro.SP)=Micro.PC>>8;
	Micro.SP--;
	*(Memoria.Raw_mem+Micro.SP)=Micro.IX&0xff;
	Micro.SP--;
	*(Memoria.Raw_mem+Micro.SP)=Micro.IX>>8;
	Micro.SP--;
	*(Memoria.Raw_mem+Micro.SP)=Micro.A;
	Micro.SP--;
	*(Memoria.Raw_mem+Micro.SP)=Micro.B;
	Micro.SP--;
	*(Memoria.Raw_mem+Micro.SP)=Micro.CC;
	Micro.SP--;
	Micro.CC|=CC_Interrupcion;

	Micro.PC=*(Memoria.Raw_mem+0xfffe);
	Micro.PC<<=8;
	Micro.PC|=*(Memoria.Raw_mem+0xffff);

	Vista_codigo=Micro.PC;
}
