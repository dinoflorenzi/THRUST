*=====================================================================
* THRUST - PC128 Olivetti Prodest / MO6 - tappa M4b (cannoni nemici, scudo, vite)
* Nave, pod, raggio traente, cavo
* lwasm --decb --6809 -o thrust_m5_all.bin thrust_m5_bank.asm
* python split_m4a.py thrust_m5_all.bin   -> thrust_main.bin, thrust_b6.bin
* lwasm --decb --6809 -o thrust_b5.bin thrust_m5_b5.asm   (livelli)
* Banco 6 = logica, banco 5 = livelli: caricarli prima di EXEC.
* Bordo fisso ROSSO = banco 6 mancante o di un'altra assemblata;
* bordo fisso VERDE = banco 5 mancante.
*
* Joystick 0 : sinistra/destra ruota, su spinge (la fisica parte alla
*              prima spinta). Giu' tenuto vicino al pod: raggio traente;
*              allontanarsi finche' il cavo si tende aggancia il pod.
*              Fuoco: spara. Cannoni e serbatoi si distruggono.
*              Con DEBUG=1: giu'+fuoco per 2 s = livello seguente
* HUD        : livello | ridisegni nell'ultimo secondo | quadri del
*              ridisegno peggiore in quel secondo | IRQ spurie
*=====================================================================

* --- registri -------------------------------------------------------
PRA     EQU     $A7C0
JOYDIR  EQU     $A7CC           PIA giochi porta A         [DA VERIFICARE]
JOYBTN  EQU     $A7CD           bit6 = fuoco joy 0         [DA VERIFICARE]
JOYCRA  EQU     $A7CE           [DA VERIFICARE]
JOYCRB  EQU     $A7CF           [DA VERIFICARE]
PALDAT  EQU     $A7DA           [DA VERIFICARE]
PALIDX  EQU     $A7DB           [DA VERIFICARE]
VMODE   EQU     $A7DC
VPAGE   EQU     $A7DD           b7-6 pagina, b3-0 bordo    [DA VERIFICARE]
RAMBANK EQU     $A7E5           banco in $6000-$9FFF

* --- piani video nella finestra dati --------------------------------
* A = pixel 0-1 di ogni gruppo di 4, B = pixel 2-3.
* Se in alto a sinistra la barra inizia VERDE invece che ROSSA,
* scambiare i due valori.
PLANEA  EQU     $8000           [DA VERIFICARE]
PLANEB  EQU     $6000           [DA VERIFICARE]
PAGE0   EQU     2               pagine video usate
PAGE1   EQU     3
BANKLEV EQU     5               banco dei livelli
BANKLOG EQU     6               banco della logica
BANKW   EQU     $6000           inizio della finestra
B5_N    EQU     BANKW+2         intestazione del banco 5
B5_TAB  EQU     BANKW+4
B5_GRAV EQU     BANKW+6
B5_POD  EQU     BANKW+8
B5_OBJ  EQU     BANKW+10
B5_RST  EQU     BANKW+12

* --- geometria ------------------------------------------------------
COLS    EQU     80              1 colonna = 2 pixel = 1 byte
ROWS    EQU     92              1 riga = 2 linee (disegnata la prima)
TOPLINE EQU     16              linee HUD
MAPTOP  EQU     256             prima riga mondo in tabella
MAPH    EQU     1536            righe in tabella
LEFTW   EQU     $2200           MAPH byte
RIGHTW  EQU     $2800           MAPH byte
WXMAX   EQU     256-COLS
WYMAX   EQU     MAPTOP+MAPH-ROWS
ROCK    EQU     $11             colore 1 sui due pixel
TICKHZ  EQU     32              velocita' del gioco (tick/s, max 50)
ROTDIV  EQU     2               tick per ogni passo di rotazione
DOORHIT EQU     163             tick di apertura dopo un colpo all'interruttore
GUNBOOST EQU    0               somma alla probabilita' di sparo (prove)
INITLIVES EQU   3               vite di riserva all'inizio
DEBUG   EQU     0               1 = giu'+fuoco cambia livello
GODMODE EQU     0               1 = nessun urto
SHOWCPU EQU     0               1 = bordo verde durante il disegno
STX0    EQU     108             posizione di partenza della nave
STY0    EQU     401
CAMXL   EQU     28              riquadro (colonne) entro cui sta la nave
CAMXH   EQU     52
CAMYL   EQU     30              riquadro (righe)
CAMYH   EQU     58
DEADT   EQU     40              durata dell'urto in tick
STARTPOD EQU    0               1 = si parte sopra il pod (prove)
THRUSTK EQU     128             spinta in 256esimi (255 = come in M3)
TETHER  EQU     24              lunghezza del cavo (righe)
TORQUE  EQU     4               quanto la spinta fa ruotare il cavo
DAMPSH  EQU     6               smorzamento: w -= w/2^DAMPSH
LINECOL EQU     $33             colore del cavo
NPTS    EQU     15              punti del cavo
LMAX    EQU     48              punti massimi in lista (cavo + raggio)
BEAMCOL EQU     $44             colore del raggio traente
MAXTICK EQU     3               tick massimi recuperati per ridisegno

* --- pagina diretta -------------------------------------------------
        ORG     $3000
        SETDP   $30
VARS
WX      RMB     1
WY      RMB     2
FRAMES  RMB     1               quadri dall'ultimo scambio
LASTFR  RMB     1
TACC    RMB     1               accumulatore 32 Hz
TICKS   RMB     1               tick logici da eseguire
BACK    RMB     1               0/1 = buffer in disegno
LEVEL   RMB     1
FIREOLD RMB     1
COLA    RMB     1               nuovi limiti della riga
COLB    RMB     1
ROW     RMB     1
LINEOFS RMB     2               offset video della riga
SHPTR   RMB     2
SPAN_S  RMB     1
SPAN_E  RMB     1
FILLV   RMB     1
CNT     RMB     1
YW      RMB     2               riga mondo nel decoder
CPTR    RMB     2
IPTR    RMB     2
RUN     RMB     2
XACC    RMB     1
IDX     RMB     1
DST     RMB     2
NOSYNC  RMB     1
LASTTK  RMB     1               ultimo TICK elaborato
PX      RMB     3               nave: X 8.16
PY      RMB     4               nave: Y 16.16
VX      RMB     3               velocita' 8.16 con segno
VY      RMB     3
PODST   RMB     1               0 sul piedistallo, 1 raggio, 2 agganciato
BEAMON  RMB     1               raggio traente attivo in questo tick
BEAMD   RMB     1               distanza nave-serbatoio
BEAMF   RMB     1               sfarfallio
BMN     RMB     1
BMK     RMB     1
BMC     RMB     2
BML     RMB     2
BMT     RMB     2
TH      RMB     2               angolo del cavo 8.8 (32 passi)
OM      RMB     2               velocita' angolare 8.8
TMP     RMB     3
SHX     RMB     1               posizione della nave
SHY     RMB     2
PODX    RMB     1               centro del pod
PODY    RMB     2
STANDX  RMB     1               piedistallo (angolo in alto a sinistra)
STANDY  RMB     2
XLO     RMB     1               limiti del punto integrato
XHI     RMB     1
YLO     RMB     2
YHI     RMB     2
THX     RMB     2               spinta del tick
THY     RMB     2
SPX     RMB     2               sprite: colonna, riga (con segno)
SPY     RMB     2
SPW     RMB     1
SPH     RMB     1
SPD     RMB     2
C0      RMB     1
C1      RMB     1
R0      RMB     1
R1      RMB     1
ECOL    RMB     1
EW      RMB     1
EH      RMB     1
NREC    RMB     1
LPTR    RMB     2
CHX     RMB     2               collisione
CHY     RMB     2
LX      RMB     2               cavo
LY      RMB     2
DX      RMB     2
DY      RMB     2
BEST    RMB     2
BIDX    RMB     1
ANGLE   RMB     1
ROTCNT  RMB     1
JOY     RMB     1               b0 su b1 giu b2 sx b3 dx b6 fuoco
TCOUNT  RMB     1
ARMED   RMB     1               0 = nave ferma in attesa
DEAD    RMB     1               >0 = urto in corso
GRAV    RMB     1
SCOL    RMB     1
SROW    RMB     1
EPTR    RMB     2
CCOL    RMB     1
KCNT    RMB     1
BCAM    RMB     6               (WX,WY) del terreno nei due buffer
SECT    RMB     1               quadri nel secondo in corso
NFL     RMB     1               ridisegni nel secondo in corso
CURMAX  RMB     1
FPS     RMB     1
MAXF    RMB     1
HUDC    RMB     10              valori HUD scritti nei due buffer
VARSEND

        ORG     $3200
START   ORCC    #$50
        LDS     #$3200
        LDA     #$30
        TFR     A,DP
        LDX     #VARS
CLRV    CLR     ,X+
        CMPX    #VARSEND
        BLO     CLRV

        LBSR    INITHW
        CLR     >SPUR
        LBSR    CHKBANK
        LBSR    INSTALLIRQ
        LBSR    SNDINIT
        ANDCC   #$EF            abilita IRQ (FIRQ resta mascherata)
        LBSR    TITLE
        LBSR    INITGAME
        LBSR    NEWLEVEL

MAIN    LBSR    DOTICKS
        LBSR    SELBACK
        IFNE    SHOWCPU
        LDA     #$03
        LBSR    SETBORD
        ENDC
        LBSR    PERASE
        LBSR    OBJPRE
        LBSR    ERASE
        LBSR    OBJERA
        LBSR    TERRAIN
        LBSR    OBJDRAW
        LBSR    SCENE
        LBSR    PDRAW
        LBSR    HUD
        CLRA
        LDB     DEAD
        BITB    #$04
        BEQ     MA1
        LDA     #$02            lampeggio rosso durante l'urto
MA1     LBSR    SETBORD
        LBSR    FLIP
        BRA     MAIN

*---------------------------------------------------------------------
* hardware
*---------------------------------------------------------------------
INITHW  LDA     #$7B
        STA     VMODE
* joystick: porte in ingresso (porta B: bit 0-5 restano uscite DAC)
        LDA     JOYCRA
        ANDA    #$FB
        STA     JOYCRA
        CLR     JOYDIR          DDRA = ingressi
        ORA     #$04
        STA     JOYCRA
        LDA     JOYCRB
        ANDA    #$FB
        STA     JOYCRB
        LDA     #$3F
        STA     JOYBTN          DDRB
        LDA     JOYCRB
        ORA     #$04
        STA     JOYCRB
* palette
        LDX     #PALTAB
        CLRB
PAL1    STB     PALIDX
        LDA     ,X+
        STA     PALDAT
        LDA     ,X+
        STA     PALDAT
        ADDB    #2
        CMPB    #10
        BLO     PAL1
        RTS
* byte 1 = verde/rosso, byte 2 = blu
PALTAB  FCB     $00,$00         0 nero
        FCB     $5F,$02         1 roccia (cambia col livello)
        FCB     $0F,$00         2 rosso
        FCB     $F0,$00         3 verde
        FCB     $FF,$0F         4 bianco
* colore roccia per livello
ROCKPAL FCB     $0C,$00,$C0,$00,$CC,$00,$C8,$0C
        FCB     $5F,$00,$0A,$0A

*---------------------------------------------------------------------
* controllo dei banchi caricati
*---------------------------------------------------------------------
CHKBANK LDA     #BANKLEV
        STA     RAMBANK
        LDD     >BANKW
        CMPD    #$5435          'T5'
        BNE     NOB5
        LDA     >B5_N
        STA     >NLEV
        LDA     #BANKLOG
        STA     RAMBANK
        LDD     >BANKW
        CMPD    #$5436          'T6'
        BNE     NOB6
        LDD     >BANKW+2
        CMPD    #PROGEND
        BNE     NOB6
        LDD     >BANKW+4
        CMPD    #PWALL
        BNE     NOB6
        RTS
NOB5    LDA     #$03            verde
        BRA     NOBANK
NOB6    LDA     #$02            rosso
NOBANK  STA     VPAGE
        BRA     *

*---------------------------------------------------------------------
* nuovo livello: colore, decodifica, camera, pulizia dei due buffer
*---------------------------------------------------------------------
NEWLEVEL
        LDA     #BANKLEV        livelli visibili fino a CLRPAGE
        STA     RAMBANK
        LDB     LEVEL
        ANDB    #$07
        CMPB    #6
        BLO     NL1
        SUBB    #6
NL1     ASLB
        LDX     #ROCKPAL
        ABX
        LDA     #2              indice 1 * 2
        STA     PALIDX
        LDD     ,X
        TST     >INVIS          terreno invisibile: roccia in nero
        BEQ     NL1B
        LDD     #0
NL1B    STA     PALDAT
        STB     PALDAT

        LBSR    DECODE
        LDB     LEVEL
        LDX     >B5_GRAV
        LDA     B,X
        STA     GRAV
        LDB     LEVEL
        LDA     #3
        MUL
        LDX     >B5_POD
        ABX
        LDA     ,X
        STA     STANDX
        LDD     1,X
        STD     STANDY
        CLR     >RSIDX
        CLR     >RSPOD
        LBSR    OBJINIT
        LBSR    C4LEVEL
        LBSR    RESPAWN
        CLR     >LIST0          nessun oggetto nei buffer
        CLR     >LIST0+LINEOF
        CLR     >LIST1
        CLR     >LIST1+LINEOF

        LDA     #PAGE0
        BSR     CLRPAGE
        LDA     #PAGE1
        BSR     CLRPAGE
        LBSR    HUDLBL
* niente roccia sullo schermo: a=0, b=COLS
        LDX     #SHOWN0
        LDD     #COLS
NL2     STD     ,X++
        CMPX    #SHOWNEND
        BLO     NL2
        CLR     TICKS
        CLR     FRAMES
        LDD     #0              terreno e HUD da riscrivere
        STD     BCAM+1
        STD     BCAM+4
        LDA     #$FF
        STA     >HUDV
        STA     >HUDV+HUDN
        LDA     >TICK           il tempo di caricamento non conta
        STA     LASTTK
        RTS

CLRPAGE STA     RAMBANK
        LDX     #PLANEA
        BSR     CLRPL
        LDX     #PLANEB
CLRPL   LEAU    8000,X
        STU     DST
        LDD     #0
CLRP1   STD     ,X++
        CMPX    DST
        BLO     CLRP1
        RTS

*---------------------------------------------------------------------
* decodifica le pareti: per ogni parete due tabelle (conteggi, passi).
* La voce 1 vale 255 righe; poi una voce alla volta; conteggio 0 = 256;
* conteggio $FF = ultima voce, prosegue fino in fondo.
*---------------------------------------------------------------------
DECODE  LDB     LEVEL
        LDA     #8
        MUL
        ADDD    >B5_TAB
        TFR     D,Y
        LDD     ,Y
        STD     CPTR
        LDD     2,Y
        STD     IPTR
        LDD     #LEFTW
        STD     DST
        CLRA                    parete sinistra parte da X=0
        PSHS    Y
        BSR     DECWALL
        PULS    Y
        LDD     4,Y
        STD     CPTR
        LDD     6,Y
        STD     IPTR
        LDD     #RIGHTW
        STD     DST
        LDA     #$FF            parete destra parte da X=255
DECWALL STA     XACC
        LDA     #1
        STA     IDX
        LDD     #255
        STD     RUN
        LDD     #0
        STD     YW
DW1     LDD     RUN
        BNE     DW2
* voce successiva
        INC     IDX
        LDB     IDX
        LDX     CPTR
        ABX
        LDB     ,X
        CLRA
        CMPB    #$FF
        BNE     DW1A
        LDD     #$7FFF          ultima voce
        BRA     DW1B
DW1A    TSTB
        BNE     DW1B
        LDD     #256
DW1B    STD     RUN
DW2     LDB     IDX
        LDX     IPTR
        ABX
        LDA     XACC
        ADDA    ,X
        STA     XACC
        LDD     RUN
        SUBD    #1
        STD     RUN
        LDD     YW
        CMPD    #MAPTOP
        BLO     DW3
        LDX     DST
        LDA     XACC
        STA     ,X+
        STX     DST
DW3     LDD     YW
        ADDD    #1
        STD     YW
        CMPD    #MAPTOP+MAPH
        BLO     DW1
        RTS

*---------------------------------------------------------------------
* tempo: TICK incrementato a 50 Hz dall'IRQ, accumulatore a 32 tick/s
*---------------------------------------------------------------------
POLL    LDB     LASTTK
        CMPB    >TICK
        BEQ     POLLR
        INC     LASTTK
        INC     FRAMES
        LDB     TACC
        ADDB    #TICKHZ
        CMPB    #50
        BLO     POLL1
        SUBB    #50
        INC     TICKS
POLL1   STB     TACC
        BRA     POLL
POLLR   RTS

*---------------------------------------------------------------------
* attende il prossimo 50 Hz e scambia le pagine
FLIP    BSR     POLL            consuma un flag gia' presente
        LDA     FRAMES
        PSHS    A
        LDX     #0
FL1     BSR     POLL
        LDA     FRAMES
        CMPA    ,S
        BNE     FL2
        LEAX    -1,X
        BNE     FL1
        LDA     #1              nessun flag: sincronismo non valido
        STA     NOSYNC
        INC     FRAMES
        INC     TICKS
FL2     LEAS    1,S
        LDA     #PAGE0*64
        TST     BACK
        BEQ     FL3
        LDA     #PAGE1*64
FL3     STA     VPAGE
        STA     DDSHADOW
        LDA     FRAMES
        STA     LASTFR
        CLR     FRAMES
        INC     NFL
        CMPA    CURMAX
        BLS     FS1
        STA     CURMAX
FS1     ADDA    SECT
        STA     SECT
        CMPA    #50
        BLO     FS2
        SUBA    #50
        STA     SECT
        LDA     NFL
        STA     FPS
        LDA     CURMAX
        STA     MAXF
        CLR     NFL
        CLR     CURMAX
FS2
        LDA     BACK
        EORA    #1
        STA     BACK
        RTS

* A = colore bordo, conserva la pagina visualizzata
SETBORD PSHS    A
        LDA     DDSHADOW
        ANDA    #$C0
        ORA     ,S+
        STA     VPAGE
        RTS

SELBACK LDA     #PAGE0
        TST     BACK
        BEQ     SB1
        LDA     #PAGE1
SB1     STA     RAMBANK
        RTS

*---------------------------------------------------------------------
* logica, un passo per ogni tick
*---------------------------------------------------------------------
DOTICKS LDA     TICKS
        CMPA    #MAXTICK
        BLS     DT1
        LDA     #MAXTICK        il ritardo in eccesso si scarta
        STA     TICKS
DT1     TST     TICKS
        BEQ     DTR
        DEC     TICKS
        INC     TCOUNT
        LDA     #BANKLOG        la logica sta nel banco 6
        STA     RAMBANK
        LBSR    GAMETICK
        BRA     DT1
DTR     RTS

* Su DCMOTO ogni lettura di $A7CC/$A7CD produce un'IRQ: con JOYBUSY
* acceso IRQHOOK non la conta come TICK.
READJOY INC     >JOYBUSY
        LDA     JOYDIR          [DA VERIFICARE]
        LDB     JOYBTN          [DA VERIFICARE]
        NOP                     margine per l'IRQ dell'ultima lettura
        CLR     >JOYBUSY
        COMA
        ANDA    #$0F
        BITB    #$40
        BNE     RJ1
        ORA     #$40
RJ1     STA     JOY
        RTS

GAMETICK
        BSR     READJOY
        IFNE    DEBUG
        LDA     JOY
        ANDA    #$42
        CMPA    #$42
        BNE     GT0
        INC     >DBGCNT
        LDA     >DBGCNT
        CMPA    #DBGHOLD
        BLO     GT1
        CLR     >DBGCNT
        LBSR    NEXTLVL
        LBRA    NEWLEVEL
GT0     CLR     >DBGCNT
GT1
        ENDC
        LDD     >FUEL
        BNE     FQ1
        LDA     JOY             senza carburante: niente scudo ne' raggio
        ANDA    #$FD
        STA     JOY
FQ1     LDA     JOY             scudo = giu'
        ANDA    #$02
        STA     >SHIELD
        BEQ     FQ2
        LDA     #2
        LBSR    SNDPLAY
        LDA     TCOUNT          lo scudo consuma ogni 2 tick
        ANDA    #1
        BNE     FQ2
        LDD     >FUEL
        SUBD    #1
        STD     >FUEL
FQ2     LBSR    PTICK
        LBSR    GUNS
        LBSR    C4TICK
        LBSR    DOORTICK
        LBSR    SNDTICK
        TST     DEAD
        BEQ     GT2
        LDA     DEAD
        CMPA    #DEADT
        BNE     SNDD1
        LDA     #9
        LBSR    SNDPLAY
SNDD1   DEC     DEAD
        LBEQ    LOSELIFE
        LDA     DEAD
        CMPA    #DEADT-1
        LBEQ    SHIPEXP         esplosione della nave
        RTS
GT2     LBSR    ROTATE
        LBSR    FIRE
        TST     ARMED
        BNE     GT3
        LDA     JOY
        BITA    #$01
        BEQ     GT4
        INC     ARMED
GT3     LBSR    PHYSICS
        LBSR    PLACE
        LBSR    OBJCOL
        IFEQ    GODMODE
        LBSR    COLLIDE
        ELSE
        LBSR    COLLIDE
        CLR     DEAD
        ENDC
        TST     DEAD
        BNE     GT4
        LBSR    C4EXIT
        TSTA
        LBNE    ENDLEVEL
        LBSR    REFUEL
        LBSR    TRACTOR
GT4     LBRA    CAMERA

RESPAWN LDX     #PX             azzera posizione, velocita', stato
RS1     CLR     ,X+
        CMPX    #TMP
        BLO     RS1
        CLR     ANGLE
        CLR     ARMED
        CLR     DEAD
        LDA     #2
        STA     XLO
        LDA     #253
        STA     XHI
        LDD     #MAPTOP+6
        STD     YLO
        LDD     #MAPTOP+MAPH-10
        STD     YHI
        LBSR    RSLOAD
        LBSR    C4RESP
        LDA     PX              camera centrata, entro i limiti
        SUBA    #40
        BHS     RS2
        CLRA
RS2     CMPA    #WXMAX
        BLS     RS3
        LDA     #WXMAX
RS3     STA     WX
        LDD     PY
        SUBD    #46
        STD     WY
        LBRA    PLACE

*---------------------------------------------------------------------
* posizioni di nave e pod. Agganciati: PX,PY e' il baricentro,
* nave = baricentro + d(angolo), pod = baricentro - d(angolo)
*---------------------------------------------------------------------
PLACE   LDA     PODST
        CMPA    #2
        BEQ     PL1
        LDA     PX
        STA     SHX
        LDD     PY
        STD     SHY
        LDA     STANDX
        ADDA    #2
        STA     PODX
        LDD     STANDY
        ADDD    #2
        STD     PODY
        RTS
PL1     LBSR    TETHPTR
        LDD     PX              X 8.8 + dx
        ADDD    ,X
        STA     SHX
        LDD     PX
        SUBD    ,X
        STA     PODX
        LDA     PY+2            Y 16.8 + dy
        ADDA    3,X
        LDD     PY
        ADCB    2,X
        TST     2,X
        BMI     PL2
        ADCA    #0
        BRA     PL3
PL2     ADCA    #$FF
PL3     STD     SHY
        LDA     PY+2
        SUBA    3,X
        LDD     PY
        SBCB    2,X
        TST     2,X
        BMI     PL4
        SBCA    #0
        BRA     PL5
PL4     SBCA    #$FF
PL5     STD     PODY
        RTS
* X -> voce di HALFTAB per l'angolo TH (64 passi)
TETHPTR LDD     TH
        ASLB
        ROLA
        ANDA    #63
        LDB     #4
        MUL
        ADDD    #HALFTAB
        TFR     D,X
        RTS


*---------------------------------------------------------------------
* cancellazione dal buffer in disegno: ricostruisce lo sfondo dallo
* stato SHOWN (va fatta PRIMA di aggiornare il terreno)
* LIST: n, n x (col,riga,larghezza,altezza) ; n, n x (col,linea)
*---------------------------------------------------------------------
GETLIST LDX     #LIST0
        TST     BACK
        BEQ     GL1
        LDX     #LIST1
GL1     RTS

ERASE   BSR     GETLIST
        LDA     ,X
        CLR     ,X+
        STA     NREC
        STX     LPTR
ER0     TST     NREC
        LBEQ    ERLINE
        DEC     NREC
        LDX     LPTR
        LDD     ,X++
        STA     ECOL
        STB     SROW
        LDD     ,X++
        STA     EW
        STB     EH
        STX     LPTR
        BSR     ERRECT
        BRA     ER0
ERRECT  LDA     SROW
        LDB     #2
        MUL
        ADDD    #SHOWN0
        TST     BACK
        BEQ     ER1
        ADDD    #SHOWN1-SHOWN0
ER1     STD     EPTR
        LDA     ECOL
        ADDA    EW
        STA     CNT             colonna finale + 1
        LDY     EPTR
        LDB     EH
ERC1    LDA     ECOL
        CMPA    ,Y
        BLO     ERSLOW          c'e' roccia a sinistra
        LDA     CNT
        CMPA    1,Y
        BHI     ERSLOW          c'e' roccia a destra
        LEAY    2,Y
        DECB
        BNE     ERC1
        LDA     ECOL
        STA     CCOL
ERF1    LBSR    COLPTR
        LDB     EH
        CLRA
ERF2    STA     ,X
        STA     40,X
        LEAX    80,X
        DECB
        BNE     ERF2
        INC     CCOL
        DEC     EW
        BNE     ERF1
        RTS
ERSLOW  LDA     ECOL
        STA     CCOL
ER2     LBSR    COLPTR
        LDY     EPTR
        LDB     EH
        STB     CNT
ER3     LDA     CCOL
        CMPA    ,Y
        BLO     ER4             colonna < a : roccia
        CMPA    1,Y
        BHS     ER4             colonna >= b : roccia
        CLRA
        BRA     ER5
ER4     LDA     #ROCK
ER5     STA     ,X
        CLR     40,X
        LEAX    80,X
        LEAY    2,Y
        DEC     CNT
        BNE     ER3
        INC     CCOL
        DEC     EW
        BNE     ER2
        RTS
* punti del cavo
ERLINE  LBSR    GETLIST
        LEAX    LINEOF,X
        LDA     ,X
        CLR     ,X+
        STA     NREC
EL1     TST     NREC
        BEQ     ELR
        DEC     NREC
        LDD     ,X++            A = colonna, B = linea
        PSHS    X
        STA     CCOL
        PSHS    B
        LSRB                    riga; C = linea dispari
        BCS     EL3
        LDA     #2
        MUL
        ADDD    #SHOWN0
        TST     BACK
        BEQ     EL2
        ADDD    #SHOWN1-SHOWN0
EL2     TFR     D,Y
        LDA     CCOL
        CMPA    ,Y
        BLO     EL2A
        CMPA    1,Y
        BHS     EL2A
EL3     CLRA
        BRA     EL4
EL2A    LDA     #ROCK
EL4     PULS    B
        BSR     PLOT
        PULS    X
        BRA     EL1
ELR     RTS

* scrive A nella cella colonna CCOL, linea B
PLOT    PSHS    A
        LDA     #40
        MUL
        ADDD    #TOPLINE*40
        TFR     D,X
        LDB     CCOL
        LSRB
        BCS     PLO1
        ABX
        LEAX    PLANEA,X
        BRA     PLO2
PLO1    ABX
        LEAX    PLANEB,X
PLO2    PULS    A
        STA     ,X
        RTS

* X = indirizzo video della colonna CCOL alla riga SROW
COLPTR  LDA     SROW
        LDB     #80
        MUL
        ADDD    #TOPLINE*40
        TFR     D,X
        LDB     CCOL
        LSRB
        BCS     CP1
        ABX
        LEAX    PLANEA,X
        RTS
CP1     ABX
        LEAX    PLANEB,X
        RTS

*---------------------------------------------------------------------
* scena: piedistallo, cavo, pod, nave
*---------------------------------------------------------------------
SCENE   LDB     STANDX          piedistallo
        CLRA
        SUBB    WX
        SBCA    #0
        STD     SPX
        LDD     STANDY
        ADDD    #5
        SUBD    WY
        STD     SPY
        LDD     #$0504          piedistallo 5 x 4 (8 linee)
        STD     SPW
        LDD     #BASESPR
        STD     SPD
        LBSR    DRAWSPR
        TST     PODST
        BEQ     SC1
        TST     DEAD
        BNE     SC1
        LBSR    TETHLINE
SC1     LBSR    BEAM
        LDA     PODST
        CMPA    #2
        BNE     SC2
        TST     DEAD
        BNE     SCR
SC2     LDB     PODX
        CLRA
        SUBB    WX
        SBCA    #0
        SUBD    #1
        STD     SPX
        LDD     PODY
        SUBD    #3
        SUBD    WY
        STD     SPY
        LDD     #$0306          sfera 3 x 6 (12 linee)
        STD     SPW
        LDD     #PODSPR
        STD     SPD
        LBSR    DRAWSPR
        TST     DEAD
        BNE     SCR
        LDB     SHX
        CLRA
        SUBB    WX
        SBCA    #0
        SUBD    #2
        STD     SPX
        LDD     SHY
        SUBD    #4
        SUBD    WY
        STD     SPY
        LDD     #$0508
        STD     SPW
        LDA     ANGLE
        LDB     #80
        MUL
        ADDD    #SHIPSPR
        STD     SPD
        LBSR    DRAWSPR
        TST     >SHIELD
        BEQ     SCR
        LDB     SHX             anello 9 x 13 attorno alla nave
        CLRA
        SUBB    WX
        SBCA    #0
        SUBD    #4
        STD     SPX
        LDD     SHY
        SUBD    #6
        SUBD    WY
        STD     SPY
        LDD     #$090D
        STD     SPW
        LDD     #SHIELDSPR
        STD     SPD
        LBRA    DRAWSPR
SCR     RTS

* sprite SPW colonne x SPH righe in (SPX,SPY), ritagliato; i byte a
* zero sono trasparenti. Dati per colonne, 2*SPH byte ciascuna.
DRAWSPR CLR     C0
        LDA     SPW
        STA     C1
        LDD     SPX
        BPL     SP_C1
        COMA
        COMB
        ADDD    #1
        TSTA
        BNE     SCR
        CMPB    SPW
        BHS     SCR
        STB     C0
        BRA     SP_R
SP_C1   CMPD    #COLS
        BGE     SCR
        LDA     #COLS
        SUBA    SPX+1           colonne disponibili
        CMPA    SPW
        BHS     SP_R
        STA     C1
SP_R    CLR     R0
        LDA     SPH
        STA     R1
        LDD     SPY
        BPL     SP_R1
        COMA
        COMB
        ADDD    #1
        TSTA
        BNE     SCR
        CMPB    SPH
        BHS     SCR
        STB     R0
        BRA     SP_GO
SP_R1   CMPD    #ROWS
        BGE     SCR
        LDA     #ROWS
        SUBA    SPY+1
        CMPA    SPH
        BHS     SP_GO
        STA     R1
SP_GO   LDA     SPX+1
        ADDA    C0
        STA     CCOL
        LDA     SPY+1
        ADDA    R0
        STA     SROW
        LBSR    RECLIST         ricorda il rettangolo
        LDA     ,X
        INC     ,X+
        LDB     #4
        MUL
        ABX
        LDD     CCOL            CCOL
        LDA     CCOL
        LDB     SROW
        STD     ,X++
        LDA     C1
        SUBA    C0
        STA     KCNT
        LDB     R1
        SUBB    R0
        STD     ,X
        ASLB
        STB     EH              linee per colonna
        LDA     SPH
        ASLA
        STA     EW              passo fra le colonne dei dati
        LDB     C0
        MUL
        ADDD    SPD
        ADDB    R0
        ADCA    #0
        ADDB    R0
        ADCA    #0
        TFR     D,U
SP_COL  LBSR    COLPTR
        LEAY    ,U
        LDB     EH
SP_LN   LDA     ,Y+
        BEQ     SP_SK
        STA     ,X
SP_SK   LEAX    40,X
        DECB
        BNE     SP_LN
        LDB     EW
        CLRA
        LEAU    D,U
        INC     CCOL
        DEC     KCNT
        BNE     SP_COL
        RTS

* cavo: NPTS punti fra nave e pod (coordinate x16)
TETHLINE
        LDB     SHX
        CLRA
        SUBB    WX
        SBCA    #0
        LBSR    MUL16
        STD     LX
        LDB     PODX
        CLRA
        SUBB    WX
        SBCA    #0
        LBSR    MUL16
        SUBD    LX
        ASRA
        RORB
        ASRA
        RORB
        ASRA
        RORB
        ASRA
        RORB
        STD     DX              passo = differenza/16
        LDD     SHY
        SUBD    WY
        ASLB
        ROLA
        LBSR    MUL16
        STD     LY
        LDD     PODY
        SUBD    WY
        ASLB
        ROLA
        LBSR     MUL16
        SUBD    LY
        ASRA
        RORB
        ASRA
        RORB
        ASRA
        RORB
        ASRA
        RORB
        STD     DY
        LDA     #1
        STA     KCNT
TL1     LDD     LX
        ADDD    DX
        STD     LX
        LDD     LY
        ADDD    DY
        STD     LY
        LDA     PODST
        CMPA    #2
        BEQ     TL2
        LDA     KCNT            raggio: tratteggiato
        BITA    #1
        BEQ     TL4
TL2     LDD     LX
        LBSR     DIV16
        CMPD    #COLS
        BHS     TL4             fuori (anche negativo)
        STB     CCOL
        LDD     LY
        LBSR     DIV16
        CMPD    #ROWS*2
        BHS     TL4
        PSHS    B
        LBSR    GETLIST
        LEAX    LINEOF,X
        LDA     ,X
        INC     ,X+
        ASLA
        LEAX    A,X
        LDA     CCOL
        LDB     ,S
        STD     ,X
        LDA     #LINECOL
        PULS    B
        LBSR    PLOT
TL4     INC     KCNT
        LDA     KCNT
        CMPA    #NPTS
        BLS     TL1
        RTS
* raggio traente: due bordi a cono sotto la nave, a quadri alterni
BEAM    TST     >BEAMON
        BEQ     BMR
        TST     DEAD
        BNE     BMR
        LDA     >BEAMF
        EORA    #1
        STA     >BEAMF
        BEQ     BMR
        LDB     >BEAMD
        SUBB    #8
        BCC     BM0
        CLRB
BM0     CMPB    #16
        BLS     BM1
        LDB     #16
BM1     ADDB    #2
        STB     >BMN
        LDB     SHX
        CLRA
        SUBB    WX
        SBCA    #0
        STD     >BMC
        LDD     SHY
        SUBD    WY
        ASLB
        ROLA
        ADDD    #10
        STD     >BML
        CLR     >BMK
BM2     LDA     >BMK
        LSRA
        LSRA
        INCA
        CLRB
        EXG     A,B
        STD     >BMT
        LDD     >BMC
        SUBD    >BMT
        BSR     BMPT
        LDD     >BMC
        ADDD    >BMT
        BSR     BMPT
        INC     >BMK
        LDA     >BMK
        CMPA    >BMN
        BLO     BM2
BMR     RTS
BMPT    CMPD    #COLS
        BHS     BMPR
        STB     CCOL
        LDB     >BMK
        ASLB
        CLRA
        ADDD    >BML
        CMPD    #ROWS*2
        BHS     BMPR
        PSHS    B
        LBSR    GETLIST
        LEAX    LINEOF,X
        LDA     ,X
        CMPA    #LMAX
        BHS     BMP2
        INC     ,X+
        ASLA
        LEAX    A,X
        LDA     CCOL
        LDB     ,S
        STD     ,X
        LDA     #BEAMCOL
        PULS    B
        LBSR    PLOT
        RTS
BMP2    PULS    B
BMPR    RTS
MUL16   ASLB
        ROLA
        ASLB
        ROLA
        ASLB
        ROLA
        ASLB
        ROLA
        RTS
DIV16   ASRA
        RORB
        ASRA
        RORB
        ASRA
        RORB
        ASRA
        RORB
        RTS

*---------------------------------------------------------------------
* terreno: per ogni riga scrive solo le colonne cambiate rispetto a
* quanto gia' presente in QUESTO buffer.
* roccia se colonna < a oppure colonna >= b   (sempre a <= b)
* in coordinate mondo: aperto da L a R compresi, chiuso se L >= R
*---------------------------------------------------------------------
TERRAIN LDX     #BCAM
        LDA     BACK
        BEQ     TEC1
        LEAX    3,X
TEC1    LDA     WX
        CMPA    ,X
        BNE     TEC2
        LDD     WY
        CMPD    1,X
        BNE     TEC2
        RTS                     SHOWN e' gia' allineato
TEC2    LDA     WX
        STA     ,X
        LDD     WY
        STD     1,X
        LDD     WY
        SUBD    #MAPTOP
        ADDD    #LEFTW
        TFR     D,U             U -> parete sinistra
        LDY     #SHOWN0
        TST     BACK
        BEQ     TE0
        LDY     #SHOWN1
TE0     LDD     #TOPLINE*40
        STD     LINEOFS
        LDA     #ROWS
        STA     ROW
* a = sinistra - WX, limitata a 0..COLS
TEROW   LDA     ,U
        CMPA    RIGHTW-LEFTW,U  pareti unite o incrociate?
        BLO     TE0A
        LDA     #COLS           si: riga tutta roccia
        TFR     A,B
        STB     COLB
        BRA     TE6
TE0A    SUBA    WX
        BHS     TE1
        CLRA
TE1     CMPA    #COLS
        BLS     TE2
        LDA     #COLS
* b = destra - WX + 1, limitata a 0..COLS  (255 = nessuna roccia)
TE2     LDB     RIGHTW-LEFTW,U
        CMPB    #255
        BNE     TE2A
        LDB     #COLS
        BRA     TE5A
TE2A    SUBB    WX
        BHS     TE3
        CLRB
        BRA     TE5
TE3     CMPB    #COLS-1
        BLS     TE4
        LDB     #COLS-1
TE4     INCB
TE5
TE5A    STB     COLB
        CMPA    COLB
        BLS     TE6             pareti incrociate: tutta roccia
        LDA     #COLS
        STA     COLB
        LDB     #COLS
TE6     STA     COLA
        CMPD    ,Y
        BEQ     TENEXT
* --- bordo sinistro
        LDB     ,Y              vecchio a
        CMPB    COLA
        BEQ     TERIGHT
        BHI     TELDEL
        STB     SPAN_S          a cresce: roccia [vecchio,nuovo)
        LDA     COLA
        STA     SPAN_E
        LDA     #ROCK
        BRA     TELF
TELDEL  STB     SPAN_E          a cala: nero [nuovo,vecchio)
        LDA     COLA
        STA     SPAN_S
        CLRA
TELF    STA     FILLV
        LBSR    SPAN
* --- bordo destro
TERIGHT LDB     1,Y             vecchio b
        CMPB    COLB
        BEQ     TESAVE
        BLO     TERDEL
        LDA     COLB            b cala: roccia [nuovo,vecchio)
        STA     SPAN_S
        STB     SPAN_E
        LDA     #ROCK
        BRA     TERF
TERDEL  CMPB    COLA            b cresce: nero [max(vecchio,a),nuovo)
        BHS     TERD1
        LDB     COLA
TERD1   STB     SPAN_S
        LDA     COLB
        STA     SPAN_E
        CLRA
TERF    STA     FILLV
        BSR     SPAN
TESAVE  LDD     COLA            COLA,COLB contigui
        STD     ,Y
TENEXT  LEAY    2,Y
        LEAU    1,U
        LDD     LINEOFS
        ADDD    #80             due linee
        STD     LINEOFS
        DEC     ROW
        LBNE    TEROW
        RTS

* riempie le colonne [SPAN_S,SPAN_E) della riga con FILLV
* piano A: colonne pari, piano B: colonne dispari
SPAN    LDB     SPAN_E
        SUBB    SPAN_S
        CMPB    #2
        BHI     SPGEN
        DECB
        BMI     SPGEN           tratto vuoto
        BNE     SPTWO
        LDB     SPAN_S          una colonna
        LDX     LINEOFS
        LSRB
        BCS     SPO1
        ABX
        STA     PLANEA,X
        RTS
SPO1    ABX
        STA     PLANEB,X
        RTS
SPTWO   LDB     SPAN_S          due colonne
        LDX     LINEOFS
        LSRB
        BCS     SPO2
        ABX
        STA     PLANEA,X
        STA     PLANEB,X
        RTS
SPO2    ABX
        STA     PLANEB,X
        STA     PLANEA+1,X
        RTS
SPGEN   LDB     SPAN_E
        INCB
        LSRB                    fine piano A = (e+1)/2
        LDA     SPAN_S
        INCA
        LSRA                    inizio = (s+1)/2
        STA     CNT
        SUBB    CNT
        BLS     SP2
        LDX     #PLANEA
        BSR     RUNFILL
SP2     LDB     SPAN_E
        LSRB                    fine piano B = e/2
        LDA     SPAN_S
        LSRA                    inizio = s/2
        STA     CNT
        SUBB    CNT
        BLS     SPR
        LDX     #PLANEB
* X = piano, CNT = primo byte, B = quanti
RUNFILL PSHS    B
        LDD     LINEOFS
        LEAX    D,X
        LDB     CNT
        ABX
        PULS    B
        LDA     FILLV
RF1     STA     ,X+
        DECB
        BNE     RF1
SPR     RTS

*---------------------------------------------------------------------
* HUD: barra di controllo dei piani, livello, quadri per ridisegno
*---------------------------------------------------------------------
        INCLUDE "thrust_m5_hud.inc"
* A = cifra, B = colonna di byte
DIGAT   LDX     #PLANEA+4*40
        ABX
        LDU     #PLANEB+4*40
        LEAU    B,U
* A = cifra, X/U = destinazione nei due piani (4x5 pixel)
DIGIT   LDB     #5
        MUL
        ADDD    #FONT
        TFR     D,Y
        LDA     #5
        STA     CNT
DG1     LDB     ,Y              bit3 bit2 -> piano A
        LSRB
        LSRB
        BSR     TWOPIX
        STA     ,X
        LDB     ,Y+             bit1 bit0 -> piano B
        ANDB    #3
        BSR     TWOPIX
        STA     ,U
        LEAX    40,X
        LEAU    40,U
        DEC     CNT
        BNE     DG1
        RTS
TWOPIX  PSHS    X
        LDX     #PIXTAB
        LDA     B,X
        PULS    X,PC
PIXTAB  FCB     $00,$04,$40,$44
FONT    FCB     $E,$A,$A,$A,$E,$4,$C,$4,$4,$E,$E,$2,$E,$8,$E
        FCB     $E,$2,$6,$2,$E,$A,$A,$E,$2,$2,$E,$8,$E,$2,$E
        FCB     $E,$8,$E,$A,$E,$E,$2,$4,$4,$4,$E,$A,$E,$A,$E
        FCB     $E,$A,$E,$2,$E
        FCB     0,0,0,0,0       10 = vuoto

DDSHADOW FCB    0
NLEV    FCB     0               numero di livelli

        INCLUDE "thrust_irq_m3d.inc"
        INCLUDE "thrust_ship_fix.inc"
        INCLUDE "thrust_pod_fix.inc"
        INCLUDE "thrust_obj_fix.inc"
        INCLUDE "thrust_m5_fix.inc"
        INCLUDE "thrust_m5_game.inc"
        INCLUDE "thrust_m5.inc"
        INCLUDE "thrust_shield.inc"
        INCLUDE "thrust_m5_snd.inc"
        INCLUDE "thrust_m5_txt.inc"

* stato disegnato nei due buffer: (a,b) per riga
SHOWN0  RMB     ROWS*2
SHOWN1  RMB     ROWS*2
SHOWNEND
LINEOF  EQU     1+4*4           inizio dei punti del cavo nella lista
LIST0   RMB     LINEOF+1+LMAX*2
LIST1   RMB     LINEOF+1+LMAX*2
PROGEND
        IFGT    PROGEND-BANKW
        ERROR   "la parte fissa supera $5FFF"
        ENDC

        INCLUDE "thrust_m5_b6.inc"

        END     START
