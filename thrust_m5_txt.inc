*=====================================================================
* SCHERMATE DI TESTO (M6a): titolo e fine partita. Font 3x5 (cifre da FONT,
* lettere da FONT2), punto = TXTSC x TXTSC pixel/linee. Si disegna in
* entrambe le pagine con RAMBANK = pagina video: tutto questo codice sta
* nella parte fissa; al ritorno RAMBANK = banco della logica.
*=====================================================================
TITLEON EQU     1               0 = niente schermata del titolo

TXTCOL  FCB     4
TXTSC   FCB     2
TXTX    FCB     0
TXTY    FCB     0
TXTYR   FCB     0
TXTR    FCB     0
TXTB    FCB     0
TXTXC   FCB     0
TXTM    FCB     0

FONT2   FCB     $4,$A,$E,$A,$A          A
        FCB     $C,$A,$C,$A,$C          B
        FCB     $6,$8,$8,$8,$6          C
        FCB     $C,$A,$A,$A,$C          D
        FCB     $E,$8,$C,$8,$E          E
        FCB     $E,$8,$C,$8,$8          F
        FCB     $6,$8,$A,$A,$6          G
        FCB     $A,$A,$E,$A,$A          H
        FCB     $E,$4,$4,$4,$E          I
        FCB     $2,$2,$2,$A,$4          J
        FCB     $A,$A,$C,$A,$A          K
        FCB     $8,$8,$8,$8,$E          L
        FCB     $A,$E,$E,$A,$A          M
        FCB     $C,$A,$A,$A,$A          N
        FCB     $4,$A,$A,$A,$4          O
        FCB     $C,$A,$C,$8,$8          P
        FCB     $4,$A,$A,$E,$6          Q
        FCB     $C,$A,$C,$A,$A          R
        FCB     $6,$8,$4,$2,$C          S
        FCB     $E,$4,$4,$4,$4          T
        FCB     $A,$A,$A,$A,$E          U
        FCB     $A,$A,$A,$A,$4          V
        FCB     $A,$A,$E,$E,$A          W
        FCB     $A,$A,$4,$A,$A          X
        FCB     $A,$A,$4,$4,$4          Y
        FCB     $E,$2,$4,$8,$E          Z

* A = x (0-159), B = y (0-199): un pixel di colore TXTCOL (la pagina e' nera)
TPLOT    PSHS    D,X
        PSHS    A
        LDA     #40
        MUL
        TFR     D,X
        PULS    A
        TFR     A,B
        ANDB    #1              pixel sinistro (0) o destro (1) del byte
        PSHS    B
        LSRA                    colonna
        TFR     A,B
        ANDB    #1              piano: 0 = A ($8000), 1 = B ($6000)
        LSRA                    byte nella riga
        LEAX    A,X
        TSTB
        BNE     ZPLB
        LEAX    $8000,X
        BRA     ZPL1
ZPLB     LEAX    $6000,X
ZPL1     LDA     >TXTCOL
        TST     ,S+
        BNE     ZPL2
        ASLA
        ASLA
        ASLA
        ASLA
ZPL2     ORA     ,X
        STA     ,X
        PULS    D,X,PC

* A = x, B = y: quadrato TXTSC x TXTSC
TDOT     PSHS    D
        LDB     >TXTSC
        PSHS    B
ZDOR     LDA     1,S
        LDB     >TXTSC
        PSHS    B
ZDOC     LDB     3,S
        LBSR    TPLOT
        INCA
        DEC     ,S
        BNE     ZDOC
        LEAS    1,S
        INC     2,S
        DEC     ,S
        BNE     ZDOR
        LEAS    1,S
        PULS    D,PC

* A = carattere ASCII (0-9, A-Z, altro = spazio): disegna in (TXTX,TXTY) e avanza
TPUTC    PSHS    D,X,Y
        CMPA    #'0'
        BLO     ZPCSK
        CMPA    #'9'
        BHI     ZPCL
        SUBA    #'0'
        LDX     #FONT
        BRA     ZPCG
ZPCL     CMPA    #'A'
        BLO     ZPCSK
        CMPA    #'Z'
        BHI     ZPCSK
        SUBA    #'A'
        LDX     #FONT2
ZPCG     LDB     #5
        MUL
        LEAX    D,X
        LDA     >TXTY
        STA     >TXTYR
        LDA     #5
        STA     >TXTR
ZPCR     LDA     ,X+
        STA     >TXTB
        LDA     >TXTX
        STA     >TXTXC
        LDA     #8
        STA     >TXTM
ZPCC     LDA     >TXTB
        ANDA    >TXTM
        BEQ     ZPCN
        LDA     >TXTXC
        LDB     >TXTYR
        LBSR    TDOT
ZPCN     LDA     >TXTXC
        ADDA    >TXTSC
        STA     >TXTXC
        LSR     >TXTM
        LDA     >TXTM
        CMPA    #1
        BNE     ZPCC
        LDA     >TXTYR
        ADDA    >TXTSC
        STA     >TXTYR
        DEC     >TXTR
        BNE     ZPCR
ZPCSK    LDA     >TXTSC
        ASLA
        ASLA
        ADDA    >TXTX
        STA     >TXTX
        PULS    D,X,Y,PC

* X -> x, y, colore, scala, testo, 0
TXTPUT  LDA     ,X+
        STA     >TXTX
        LDA     ,X+
        STA     >TXTY
        LDA     ,X+
        STA     >TXTCOL
        LDA     ,X+
        STA     >TXTSC
ZTP1     LDA     ,X+
        BEQ     ZTPR
        LBSR    TPUTC
        BRA     ZTP1
ZTPR     RTS

* X -> tabella di puntatori ai testi (FDB ..., 0): azzera e disegna le due pagine
SCRDRAW PSHS    X
        LDA     #PAGE0
        BSR     SCR1
        PULS    X
        LDA     #PAGE1
        BSR     SCR1
        LDA     #PAGE0*64       mostra la pagina 0
        STA     VPAGE
        STA     DDSHADOW
        RTS
SCR1    STA     RAMBANK
        PSHS    X
        LDY     #$6000
ZSXA     CLR     ,Y+
        CMPY    #$A000
        BLO     ZSXA
        PULS    X
ZSXB     LDY     ,X++
        BEQ     ZSXC
        PSHS    X
        TFR     Y,X
        LDA     ,X
        INCA
        BNE     ZSXD
        LEAX    1,X             primo byte $FF = icona 8x8
        LBSR    ICOPUT
        BRA     ZSXE
ZSXD     LBSR    TXTPUT
ZSXE     PULS    X
        BRA     ZSXB
ZSXC    RTS

* X -> x, y, 8 righe x 4 byte (un nibble per pixel, 0 = vuoto): ogni pixel = 2x2
ICOPUT  PSHS    D,X,Y
        LDA     ,X+
        STA     >TXTX
        LDA     ,X+
        STA     >TXTYR
        LDA     #2
        STA     >TXTSC
        LDA     #8
        STA     >TXTR
ZIR      LDA     >TXTX
        STA     >TXTXC
        LDA     #4
        STA     >TXTM
ZIB      LDA     ,X+
        PSHS    A
        LSRA
        LSRA
        LSRA
        LSRA
        BSR     ZIP
        PULS    A
        ANDA    #$0F
        BSR     ZIP
        DEC     >TXTM
        BNE     ZIB
        LDA     >TXTYR
        ADDA    #2
        STA     >TXTYR
        DEC     >TXTR
        BNE     ZIR
        PULS    D,X,Y,PC
ZIP      BEQ     ZIPS
        STA     >TXTCOL
        LDA     >TXTXC
        LDB     >TXTYR
        LBSR    TDOT
ZIPS     LDA     >TXTXC
        ADDA    #2
        STA     >TXTXC
        RTS


*---------------------------------------------------------------------
* didascalie del cruscotto (linee 10-14, sotto le cifre): scritte nelle due
* pagine dopo la pulizia di NEWLEVEL; RAMBANK resta sulla pagina 1 come
* dopo CLRPAGE. HUDLBLON 0 = senza didascalie.
*---------------------------------------------------------------------
HUDLBLON EQU    1
HUDLBL
        IFNE    HUDLBLON
        LDA     #PAGE0
        BSR     HLB1
        LDA     #PAGE1
HLB1    STA     RAMBANK
        LDX     #HLBTAB
HLB2    LDY     ,X++
        BEQ     HLBR
        PSHS    X
        TFR     Y,X
        LBSR    TXTPUT
        PULS    X
        BRA     HLB2
HLBR    RTS
HLBTAB  FDB     HDL1,HDL2,HDL3,HDL4,HDL5,0
HDL1     FCB     4,10,3,1
        FCC     "SCORE"
        FCB     0
HDL2     FCB     30,10,3,1
        FCC     "LIVES"
        FCB     0
HDL3     FCB     52,10,3,1
        FCC     "FUEL"
        FCB     0
HDL4     FCB     74,10,3,1
        FCC     "LEVEL"
        FCB     0
HDL5     FCB     96,10,3,1
        FCC     "TIMER"
        FCB     0
        ELSE
        RTS
        ENDC

* attende un quadro a 50 Hz (con uscita di sicurezza se manca l'IRQ)
WAIT1   PSHS    X
        LDX     #0
ZWA1     LBSR    POLL
        LDA     FRAMES
        BNE     ZWA2
        LEAX    -1,X
        BNE     ZWA1
ZWA2     CLR     FRAMES
        PULS    X,PC

* fine schermata: banco della logica, tempo e suoni azzerati
SCREND  LDA     #BANKLOG
        STA     RAMBANK
        CLR     TICKS
        CLR     FRAMES
        CLR     >SNDREQ
        RTS

TITLE
        IFNE    TITLEON
        LDX     #TITTAB
        LBSR     SCRDRAW
ZTI1     LBSR    WAIT1           aspetta che il fuoco sia rilasciato
        LBSR    READJOY
        LDA     JOY
        BITA    #$40
        BNE     ZTI1
ZTI2     LBSR    WAIT1           poi che venga premuto
        LBSR    READJOY
        LDA     JOY
        BITA    #$40
        BEQ     ZTI2
        BRA     SCREND
        ELSE
        RTS
        ENDC

* fine partita: punteggio, 3 secondi o fuoco
GAMEOVER
        IFNE    TITLEON
        LDX     #SCRSC+10       punteggio: 6 cifre e uno 0
        LDY     #SCORE
        LDB     #3
ZGO1     LDA     ,Y+
        PSHS    A
        LSRA
        LSRA
        LSRA
        LSRA
        ADDA    #'0'
        STA     ,X+
        PULS    A
        ANDA    #$0F
        ADDA    #'0'
        STA     ,X+
        DECB
        BNE     ZGO1
        LDA     #'0'            zero fisso
        STA     ,X+
        CLR     ,X
        LDX     #GOVTAB
        LBSR     SCRDRAW
        LDB     #150
ZGO2     PSHS    B
        LBSR    WAIT1
        LBSR    READJOY
        PULS    B
        CMPB    #100            i primi 50 quadri il fuoco non vale
        BHI     ZGO3
        LDA     JOY
        BITA    #$40
        BNE     ZGO4
ZGO3     DECB
        BNE     ZGO2
ZGO4     BRA     SCREND
        ELSE
        RTS
        ENDC

        IFNE    TITLEON
TITTAB  FDB     TIT1,I1,T1,I2,T2,I3,T3,I4,T4,I5,T5,I6,T6,I7,T7,TIT8,TIT9,0
GOVTAB  FDB     GOV1,SCRSC,0
TIT1    FCB     32,4,2,4
        FCC     "THRUST"
        FCB     0
I1      FCB     $FF,8,30
        FCB     $00,$00,$00,$00
        FCB     $00,$40,$04,$00
        FCB     $04,$40,$04,$40
        FCB     $44,$44,$44,$44
        FCB     $04,$40,$04,$40
        FCB     $00,$40,$04,$00
        FCB     $00,$00,$00,$00
        FCB     $00,$00,$00,$00
T1      FCB     32,33,4,2
        FCC     "LEFT RIGHT TURN"
        FCB     0
I2      FCB     $FF,8,50
        FCB     $00,$04,$40,$00
        FCB     $00,$04,$40,$00
        FCB     $00,$44,$44,$00
        FCB     $00,$44,$44,$00
        FCB     $04,$44,$44,$40
        FCB     $04,$40,$04,$40
        FCB     $00,$22,$22,$00
        FCB     $00,$02,$20,$00
T2      FCB     32,53,4,2
        FCC     "UP THRUST"
        FCB     0
I3      FCB     $FF,8,70
        FCB     $00,$33,$33,$00
        FCB     $03,$04,$40,$30
        FCB     $30,$44,$44,$03
        FCB     $30,$44,$44,$03
        FCB     $30,$44,$44,$03
        FCB     $30,$40,$04,$03
        FCB     $03,$00,$00,$30
        FCB     $00,$33,$33,$00
T3      FCB     32,73,4,2
        FCC     "DOWN SHIELD"
        FCB     0
I4      FCB     $FF,8,90
        FCB     $00,$02,$20,$00
        FCB     $00,$00,$00,$00
        FCB     $00,$04,$40,$00
        FCB     $00,$44,$44,$00
        FCB     $00,$44,$44,$00
        FCB     $04,$44,$44,$40
        FCB     $04,$40,$04,$40
        FCB     $00,$00,$00,$00
T4      FCB     32,93,4,2
        FCC     "FIRE SHOOT"
        FCB     0
I5      FCB     $FF,8,110
        FCB     $03,$33,$33,$30
        FCB     $33,$33,$33,$33
        FCB     $33,$44,$43,$33
        FCB     $33,$43,$33,$33
        FCB     $33,$44,$33,$33
        FCB     $33,$43,$33,$33
        FCB     $33,$33,$33,$33
        FCB     $03,$33,$33,$30
T5      FCB     32,113,4,2
        FCC     "FUEL HOLD DOWN"
        FCB     0
I6      FCB     $FF,8,130
        FCB     $00,$00,$00,$00
        FCB     $00,$44,$44,$00
        FCB     $04,$44,$44,$40
        FCB     $04,$44,$44,$40
        FCB     $00,$44,$44,$00
        FCB     $00,$02,$20,$00
        FCB     $02,$22,$22,$20
        FCB     $22,$22,$22,$22
T6      FCB     32,133,4,2
        FCC     "TOW THE POD"
        FCB     0
I7      FCB     $FF,8,150
        FCB     $00,$00,$00,$22
        FCB     $00,$00,$02,$20
        FCB     $00,$00,$22,$00
        FCB     $00,$22,$22,$00
        FCB     $02,$22,$22,$20
        FCB     $02,$22,$22,$20
        FCB     $22,$22,$22,$22
        FCB     $22,$22,$22,$22
T7      FCB     32,153,4,2
        FCC     "AVOID GUNS"
        FCB     0
TIT8    FCB     40,178,3,2
        FCC     "PRESS FIRE"
        FCB     0
TIT9    FCB     60,192,3,1
        FCC     "PC128 PORT"
        FCB     0
GOV1    FCB     8,56,2,4
        FCC     "GAME OVER"
        FCB     0
SCRSC   FCB     28,112,4,2              x, y, colore, scala
        FCC     "SCORE "
        FCB     0,0,0,0,0,0,0,0,0,0,0,0,0,0     cifre (azzerate da GAMEOVER)
        ENDC
