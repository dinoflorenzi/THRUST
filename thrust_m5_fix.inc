*=====================================================================
* M4a: oggetti, proiettili del giocatore, detriti
*=====================================================================
MAXOBJ  EQU     32
OSIZE   EQU     6               tipo, X, Y(2), vivo, parametro
NPB     EQU     4               proiettili del giocatore
EB0     EQU     20              prima casella dei proiettili nemici
NEB     EQU     8               proiettili nemici
NPART   EQU     EB0+NEB         4 miei + 16 detriti + 8 nemici
PSIZE   EQU     10              vita, X(8.8), Y(16.8), DX, DY
BLIFE   EQU     40              durata di un proiettile in tick
NDEB    EQU     8               detriti per esplosione
MAXVIS  EQU     16              oggetti disegnati per buffer
DBGHOLD EQU     64              giu'+fuoco per 2 s = livello seguente

*---------------------------------------------------------------------
* nuovo livello
*---------------------------------------------------------------------
OBJINIT LDB     LEVEL
        ASLB
        LDX     >B5_OBJ
        ABX
        LDX     ,X
        LDU     #OBJTBL
        LDB     #MAXOBJ
        STB     >MCNT
OI1     LDA     ,X
        CMPA    #$FF
        BEQ     OI2
        LDD     ,X++            tipo, X
        STD     ,U
        LDD     ,X++            Y
        STD     2,U
        LDA     ,X+             parametro
        STA     5,U
        LDA     #1
        STA     4,U
        LEAU    OSIZE,U
        DEC     >MCNT
        BNE     OI1
OI2     LDA     #$FF
        STA     ,U
        LDX     #PART
OI3     CLR     ,X+
        CMPX    #PARTEND
        BLO     OI3
        CLR     >OBJL0
        CLR     >OBJL1
        CLR     >PLIST0
        CLR     >PLIST1
        CLR     >BSLOT
        CLR     >DSLOT
        CLR     >FIREPREV
        LDD     #$0101
        STD     >OBJDIRT
        LDD     #0
        STD     >RECSEL
        RTS

* X = particella: carry = 1 se sta nella roccia (o fuori tabella)
PWALL   LDD     3,X
        SUBD    #MAPTOP
        BLO     PW9
        CMPD    #MAPH
        BHS     PW9
        ADDD    #LEFTW
        TFR     D,U
        LDB     ,U
        CMPB    RIGHTW-LEFTW,U
        BHS     PW9
        LDA     1,X
        CMPA    ,U
        BLO     PW9
        LDB     RIGHTW-LEFTW,U
        CMPB    #255
        BEQ     PW0
        CMPA    RIGHTW-LEFTW,U
        BHI     PW9
PW0     ANDCC   #$FE
        RTS
PW9     ORCC    #$01
        RTS

*---------------------------------------------------------------------
* oggetti a schermo: restano nei buffer; si ridisegnano tutti quando
* cambia la camera o ne sparisce uno, altrimenti solo quelli toccati
* da cio' che viene cancellato
*---------------------------------------------------------------------
* X -> lista rettangoli in cui DRAWSPR deve annotare
RECLIST LDX     >RECSEL
        BNE     RL1
        LBRA    GETLIST
RL1     RTS

* X = lista oggetti del buffer in disegno, U = indici
OBJPTRS LDX     #OBJL0
        LDU     #OBJI0
        TST     BACK
        BEQ     OP1
        LDX     #OBJL1
        LDU     #OBJI1
OP1     RTS

OBJPRE  CLR     >OFULL
        LDX     #OBJDIRT
        LDB     BACK
        TST     B,X
        LBNE     OPF
        LDX     #BCAM
        LDA     #3
        MUL
        ABX
        LDA     WX
        CMPA    ,X
        LBNE     OPF
        LDD     WY
        CMPD    1,X
        LBNE     OPF
        LBSR    GETLIST         copia dei rettangoli da cancellare
        LDY     #CHECK+4
        LDB     ,X
        STB     >NCHK
        BEQ     OP5
        LEAX    1,X
        LDA     #4
        MUL
        STB     >MCNT
OP2     LDA     ,X+
        STA     ,Y+
        DEC     >MCNT
        BNE     OP2
        LBSR    GETLIST
        TST     LINEOF,X        c'e' il cavo?
        BEQ     OP5
        LBSR    HULL            rettangolo che contiene tutti
OP5     LBSR    OBJPTRS
        LDA     ,X+
        STA     >MCNT
        LDY     #MARK
OP6     TST     >MCNT
        BEQ     OP9
        CLR     ,Y
        LDU     #CHECK+4
        TST     >NCHK
        BEQ     OP6B
        LDA     >NCHK
        STA     >MCNT2
OP7     LDA     ,X              col
        ADDA    2,X
        CMPA    ,U
        BLS     OP8
        LDA     ,U
        ADDA    2,U
        CMPA    ,X
        BLS     OP8
        LDA     1,X             riga
        ADDA    3,X
        CMPA    1,U
        BLS     OP8
        LDA     1,U
        ADDA    3,U
        CMPA    1,X
        BLS     OP8
        INC     ,Y
        BRA     OP6B
OP8     LEAU    4,U
        DEC     >MCNT2
        BNE     OP7
OP6B    LEAX    4,X
        LEAY    1,Y
        DEC     >MCNT
        BRA     OP6
OP9     RTS
OPF     INC     >OFULL
        RTS

* aggiunge a CHECK l'unione dei rettangoli (copre il cavo)
HULL    LDX     #CHECK+4
        LDD     #$FFFF
        STD     >CHECK          minimi
        LDD     #0
        STD     >CHECK+2        massimi (esclusi)
        LDA     >NCHK
        STA     >MCNT
HL1     LDA     ,X
        CMPA    >CHECK
        BHS     HL2
        STA     >CHECK
HL2     ADDA    2,X
        CMPA    >CHECK+2
        BLS     HL3
        STA     >CHECK+2
HL3     LDA     1,X
        CMPA    >CHECK+1
        BHS     HL4
        STA     >CHECK+1
HL4     ADDA    3,X
        CMPA    >CHECK+3
        BLS     HL5
        STA     >CHECK+3
HL5     LEAX    4,X
        DEC     >MCNT
        BNE     HL1
        LDA     >CHECK+2        diventa col,riga,larghezza,altezza
        SUBA    >CHECK
        STA     ,X
        LDA     >CHECK+3
        SUBA    >CHECK+1
        STA     3,X
        LDA     ,X
        STA     2,X
        LDD     >CHECK
        STD     ,X
        INC     >NCHK
        RTS

* cancella tutti gli oggetti del buffer (prima di TERRAIN)
OBJERA  TST     >OFULL
        BEQ     OERR
        LBSR     OBJPTRS
        LDA     ,X
        CLR     ,X+
        STA     >NOER
        STX     >OERP
OE1     TST     >NOER
        BEQ     OERR
        DEC     >NOER
        LDX     >OERP
        LDD     ,X++
        STA     ECOL
        STB     SROW
        LDD     ,X++
        STA     EW
        STB     EH
        STX     >OERP
        LBSR    ERRECT
        BRA     OE1
OERR    RTS

OBJDRAW TST     >OFULL
        BEQ     OD5
        LDX     #OBJDIRT
        LDB     BACK
        CLR     B,X
        LDY     #OBJTBL
OD1     LDA     ,Y
        CMPA    #$FF
        BEQ     ODX
        TST     4,Y
        BEQ     OD3
        CMPA    #5
        BEQ     OD3
        LBSR    OBJPTRS
        LDA     ,X
        CMPA    #MAXVIS
        BHS     ODX
        STA     >MCNT2
        STX     >RECSEL
        PSHS    Y
        BSR     ONESPR
        PULS    Y
        LBSR    OBJPTRS
        LDA     ,X
        CMPA    >MCNT2
        BEQ     OD3             fuori schermo: non annotato
        LDB     >MCNT2
        ASLB
        LEAU    B,U
        STY     ,U
OD3     LEAY    OSIZE,Y
        BRA     OD1
OD5     LBSR    OBJPTRS
        LDA     ,X
        STA     >NOER
        STU     >OERP
        LDY     #MARK
        STY     >MARKP
OD6     TST     >NOER
        BEQ     ODX
        DEC     >NOER
        LDX     >MARKP
        LDA     ,X+
        STX     >MARKP
        LDX     >OERP
        LDY     ,X++
        STX     >OERP
        TSTA
        BEQ     OD6
        CLR     >SCRATCH
        LDX     #SCRATCH
        STX     >RECSEL
        BSR     ONESPR
        BRA     OD6
ODX     LDD     #0
        STD     >RECSEL
        RTS

* disegna l'oggetto Y (DRAWSPR ritaglia e annota il rettangolo)
ONESPR  LDD     2,Y             scarto grossolano in verticale
        SUBD    WY
        CMPD    #ROWS
        BGE     ONR
        CMPD    #-16
        BLE     ONR
        STD     SPY
        CLRA
        LDB     1,Y
        SUBB    WX
        SBCA    #0
        STD     SPX
        LDA     ,Y
        LDB     #6
        MUL
        ADDD    #OBJTAB
        TFR     D,X
        LDD     ,X
        STD     SPD
        LDD     4,X
        STD     SPW             SPW, SPH
        LBRA    DRAWSPR
ONR     RTS

*---------------------------------------------------------------------
* particelle a schermo: un pixel largo, due linee
*---------------------------------------------------------------------
PPTR    LDX     #PLIST0
        TST     BACK
        BEQ     PP1
        LDX     #PLIST1
PP1     RTS

PERASE  BSR     PPTR
        LDB     ,X
        CLR     ,X+
        TSTB
        BEQ     PER
        ASLB                    dalla fine: ripristina cio' che c'era sotto
        ASLB
        ABX
        LSRB
        LSRB
PE1     LEAX    -4,X
        LDU     ,X
        LDA     2,X
        STA     ,U
        LDA     3,X
        STA     40,U
        DECB
        BNE     PE1
PER     RTS

PDRAW   LDX     #PART
        STX     >PDP
        CLR     >PIDX
        BSR     PPTR
        LEAX    1,X
        STX     >PLP
PD1     LDX     >PDP
        TST     ,X
        BEQ     PD7
        LDB     1,X
        SUBB    WX
        BLO     PD7
        CMPB    #COLS
        BHS     PD7
        STB     CCOL
        LDD     3,X
        SUBD    WY
        BLO     PD7
        CMPD    #ROWS
        BHS     PD7
        STB     SROW
        LBSR    PWALL
        BCS     PD7
        LDA     #$40            bianco: proiettile
        LDB     >PIDX
        CMPB    #NPB
        BLO     PD2
        CMPB    #EB0
        BHS     PD2             anche i proiettili nemici
        LDA     #$20            rosso: detrito
PD2     TST     2,X             mezza colonna: pixel destro
        BPL     PD3
        LSRA
        LSRA
        LSRA
        LSRA
PD3     PSHS    A
        LBSR    COLPTR
        PULS    A
        LDB     ,X              salva cio' che c'e' sotto
        PSHS    B
        LDB     40,X
        PSHS    B
        STA     ,X
        STA     40,X
        TFR     X,U
        LDX     >PLP
        STU     ,X++
        PULS    A,B
        STB     ,X+
        STA     ,X+
        STX     >PLP
        LBSR     PPTR
        INC     ,X
PD7     LDX     >PDP
        LEAX    PSIZE,X
        STX     >PDP
        INC     >PIDX
        LDA     >PIDX
        CMPA    #NPART
        BLO     PD1
        RTS

*---------------------------------------------------------------------
* variabili del modulo (azzerate da OBJINIT dove serve)
*---------------------------------------------------------------------
SEED    FDB     $ACE1
RECSEL  FDB     0
OBJDIRT FCB     1,1
OFULL   FCB     0
DBGCNT  FCB     0
FIREPREV FCB    0
BSLOT   FCB     0
DSLOT   FCB     0
PIDX    FCB     0
PDP     RMB     2
PLP     RMB     2
MCNT    RMB     1
MCNT2   RMB     1
MTMP    RMB     1
MTMP2   RMB     1
MROWS   RMB     1
HITP    RMB     2
HITN    RMB     1
HITC    RMB     1
HITR    RMB     2
NCHK    RMB     1
NOER    RMB     1
OERP    RMB     2
MARKP   RMB     2
CHECK   RMB     4+4*5
MARK    RMB     MAXVIS
OBJTBL  RMB     MAXOBJ*OSIZE+1
PART    RMB     NPART*PSIZE
PARTEND
OBJL0   RMB     1+MAXVIS*4
OBJL1   RMB     1+MAXVIS*4
OBJI0   RMB     MAXVIS*2
OBJI1   RMB     MAXVIS*2
SCRATCH RMB     1+4
PLIST0  RMB     1+NPART*4
PLIST1  RMB     1+NPART*4
