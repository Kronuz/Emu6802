#ifndef __MC6802_H
#define __MC6802_H

#define MOUSE_LEFT  1
#define MOUSE_RIGHT 2

#define SAVE 1
#define LOAD 0
#define COL_FONDO_AYUDA            LIGHTGRAY

#define COL_VISTA_CODIGO_SELECT    (LIGHTGRAY<<4)|BLACK
#define COL_VISTA_CODIGO_PC        (GREEN<<4)|WHITE
#define COL_VISTA_CODIGO_BP        (RED<<4)|WHITE
#define COL_DISP                   (COL_FONDO<<4)|LIGHTRED

#define COL_VISTA_MEMORIA          (COL_FONDO<<4)|LIGHTGRAY
#define COL_VISTA_CODIGO           (COL_FONDO<<4)|LIGHTGRAY
#define COL_VISTA_MICRO_FLAGS_OFF  (COL_FONDO<<4)|LIGHTGRAY
#define COL_VISTA_MICRO_FLAGS_ON   (COL_FONDO<<4)|WHITE
#define COL_VISTA_MICRO_REGS       (COL_FONDO<<4)|YELLOW
#define COL_VISTA_MICRO            (COL_FONDO<<4)|WHITE

#define COL_GLOBAL_ACTIVO          (COL_FONDO<<4)|WHITE
#define COL_GLOBAL_BORDE           (COL_FONDO<<4)|LIGHTCYAN
#define COL_GLOBAL_HELP            (COL_FONDO<<4)|CYAN
#define COL_GLOBAL_HELP_ON         (COL_FONDO<<4)|YELLOW

#define COL_GLOBAL_INPUT_MSG       (COL_FONDO<<4)|LIGHTCYAN
#define COL_GLOBAL_INPUT           (COL_FONDO<<4)|WHITE
#define COL_GLOBAL_INPUT_ERR       (RED<<4)|WHITE
#define COL_GLOBAL_INPUT_OK        (GREEN<<4)|WHITE
#define COL_GLOBAL_INPUT_ANI       (COL_FONDO<<4)|LIGHTRED

#define COL_GLOBAL_BUSCAR_INFO     (COL_FONDO<<4)|YELLOW
#define COL_GLOBAL_BUSCAR_RES      (COL_FONDO<<4)|WHITE
#define COL_GLOBAL_BUSCAR_HLP      (COL_FONDO<<4)|LIGHTCYAN
#define COL_GLOBAL_COPYRIGHT       (COL_FONDO<<4)|GREEN

#define COL_HELP_BORDE             (COL_FONDO_AYUDA<<4)|WHITE
#define COL_HELP_COPYRIGHT         (COL_FONDO_AYUDA<<4)|RED
#define COL_HELP_COPYRIGHT2        (COL_FONDO_AYUDA<<4)|BLACK
#define COL_HELP_ITM               (COL_FONDO_AYUDA<<4)|BLUE
#define COL_HELP_TXT               (COL_FONDO_AYUDA<<4)|BLACK
#define COL_HELP_NAMES             (COL_FONDO_AYUDA<<4)|DARKGRAY
#define COL_HELP_BORDE_DESP        (COL_FONDO_AYUDA<<4)|RED

#define COL_GLOBAL_CLR             (COL_FONDO<<4)|COL_FONDO

#define _CFG_COLOR    0x0001
#define _CFG_DRA      0x0002
#define _CFG_DRB      0x0004
#define _CFG_DDRA     0x0008
#define _CFG_DDRB     0x0010
#define _CFG_CRA      0x0020
#define _CFG_CRB      0x0040
#define _CFG_PORT     0x0080
#define _CFG_PIAPORT  0x0100
#define _CFG_FUENTE   0x0200
#define _CFG_SPLASH   0x0400
#define _CFG_SPEED    0x0800
#define _CFG_REFRESH  0x1000

#endif