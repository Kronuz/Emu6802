char mnemonicos[256][9]= {"", "NOP",
                              "",
                              "",
                              "",
                              "",
                              "TAP",  //06
                              "TPA",
                              "INX",
                              "DEX",  //09
                              "CLV",  //0A
                              "SEV",
                              "CLC",  //0C
                              "SEC",
                              "CLI",  //0E
                              "SEI",
                              "SBA",
                              "CBA", //11
                              "",
                              "",
                              "",
                              "",
                              "TAB",  //16
                              "TBA",
                              "",
                              "DAA",  //19
                              "",
                              "ABA",
                              "",
                              "",
                              "",
                              "",
                              "BRA ",  //20
                              "",
                              "BHI ",  //22
                              "BLS ",
                              "BCC ",  //24
                              "BCS ",
                              "BNE ",  //26
                              "BEQ ",
                              "BVC ",
                              "BVS ",
                              "BPL ",  //2A
                              "BMI ",
                              "BGE ",  //2C
                              "BLT ",
                              "BGT ",  //2E
                              "BLE ",
                              "TSX",
                              "INS",  //31
                              "PUL A",
                              "PUL B",
                              "DES", //34
                              "TXS",
                              "PSH A",  //36
                              "PSH B",
                              "",
                              "RTS",  //39
                              "",
                              "RTI",  //3B
                              "",
                              "",
                              "WAI",
                              "SWI",  //3F
                              "NEG A",  //40
                              "",
                              "",
                              "COM A",  //43
                              "LSR A",  //44
                              "",
                              "ROR A",  //46
                              "ASR A",
                              "ASL A",  //48
                              "ROL A",
                              "DEC A",  //4A
                              "",
                              "INC A",  //4C
                              "TST A",
                              "",
                              "CLR A",  //4F
                              "NEG B",  //50
                              "",
                              "",
                              "COM B",  //53
                              "LSR B",  //54
                              "",
                              "ROR B",  //56
                              "ASR B",
                              "ASL B",  //58
                              "ROL B",
                              "DEC B",  //5A
                              "",
                              "INC B",  //5C
                              "TST B",
                              "",
                              "CLR B",  //5F
                              "NEG ",  //60
                              "",
                              "",
                              "COM ",  //63
                              "LSR ",
                              "",
                              "ROR ",  //66
                              "ASR ",
                              "ASL ",  //68
                              "ROL ",
                              "DEC ",  //6A
                              "",
                              "INC ",  //6C
                              "TST ",
                              "JMP ",
                              "CLR ",  //6F
                              "NEG ",  //70
                              "",
                              "",
                              "COM ",  //73
                              "LSR ",
                              "",
                              "ROR ",  //76
                              "ASR ",
                              "ASL ",  //78
                              "ROL ",
                              "DEC ",  //7A
                              "",
                              "INC ",  //7C
                              "TST ",
                              "JMP ",  //7E
                              "CLR ",
                              "SUB A, #",
                              "CMP A, #",  //81
                              "SBC A, #",
                              "",
                              "AND A, #",
                              "BIT A, #",  //85
                              "LDA A, #",
                              "",
                              "EOR A, #",  //88
                              "ADC A, #",
                              "ORA A, #",  //8A
                              "ADD A, #",
                              "CPX #",
                              "BSR ",  //8D
                              "LDS #",
                              "",
                              "SUB A, ",
                              "CMP A, ",  //91
                              "SBC A, ",
                              "",
                              "AND A, ",
                              "BIT A, ",  //95
                              "LDA A, ",
                              "STA A, ",
                              "EOR A, ",  //98
                              "ADC A, ",
                              "ORA A, ",  //9A
                              "ADD A, ",
                              "CPX ", //9C
                              "",
                              "LDS ",
                              "STS ",  //9F
                              "SUB A, ",
                              "CMP A, ",  //A1
                              "SBC A, ",
                              "",
                              "AND A, ",
                              "BIT A, ",  //A5
                              "LDA A, ",
                              "STA A, ",
                              "EOR A, ",  //A8
                              "ADC A, ",
                              "ORA A, ",  //AA
                              "ADD A, ",
                              "CPX ",  //AC
                              "JSR ",
                              "LDS ",  //AE
                              "STS ",
                              "SUB A, ",
                              "CMP A, ",  //B1
                              "SBC A, ",
                              "",
                              "AND A, ",
                              "BIT A, ",  //B5
                              "LDA A, ",
                              "STA A, ",
                              "EOR A, ",  //B8
                              "ADC A, ",
                              "ORA A, ",  //BA
                              "ADD A, ",
                              "CPX ",  //BC
                              "JSR ",
                              "LDS ",  //BE
                              "STS ",  //BF
                              "SUB B, #",
                              "CMP B, #",  //C1
                              "SBC B, #",
                              "",
                              "AND B, #",
                              "BIT B, #",  //C5
                              "LDA B, #",
                              "",
                              "EOR B, #",  //C8
                              "ADC B, #",
                              "ORA B, #",  //CA
                              "ADD B, #",
                              "",
                              "",
                              "LDX #",  //CE
                              "",
                              "SUB B, ",  //D0
                              "CMP B, ",  //D1
                              "SBC B, ",
                              "",
                              "AND B, ",
                              "BIT B, ",  //D5
                              "LDA B, ",
                              "STA B, ",
                              "EOR B, ",  //D8
                              "ADC B, ",
                              "ORA B, ",  //DA
                              "ADD B, ",
                              "",
                              "",
                              "LDX ",  //DE
                              "STX ",
                              "SUB B, ",
                              "CMP B, ",  //E1
                              "SBC B, ",
                              "",
                              "AND B, ",
                              "BIT B, ",  //E5
                              "LDA B, ",
                              "STA B, ",
                              "EOR B, ",  //E8
                              "ADC B, ",
                              "ORA B, ",  //EA
                              "ADD B, ",
                              "",
                              "",
                              "LDX ",  //EE
                              "STX ",
                              "SUB B, ",
                              "CMP B, ",  //F1
                              "SBC B, ",
                              "",
                              "AND B, ",
                              "BIT B, ",  //F5
                              "LDA B, ",
                              "STA B, ",
                              "EOR B, ",  //F8
                              "ADC B, ",
                              "ORA B, ",  //FA
                              "ADD B, ",
                              "",
                              "",
                              "LDX ",  //FE
                              "STX "
};


