*=====================================================================
* BANCO 6: logica dei tick (mappato da DOTICKS) e sue tabelle.
* Da qui non si cambia banco e non si scrive a video.
*=====================================================================
        ORG     BANKW
        FCC     "T6"
        FDB     PROGEND,PWALL   per riconoscere un file vecchio

ROTATE  LDA     JOY
        ANDA    #$0C
        BEQ     RO0
        CMPA    #$0C
        BEQ     RO0
        TST     ROTCNT
        BNE     RO2
        LDB     ANGLE
        BITA    #$04
        BEQ     RO1
        SUBB    #2              sinistra: -2+1
RO1     INCB
        ANDB    #31
        STB     ANGLE
        LDB     #ROTDIV
        STB     ROTCNT
RO2     DEC     ROTCNT
        RTS
RO0     CLR     ROTCNT
        RTS

*---------------------------------------------------------------------
* fisica: gravita', spinta, attrito, posizione
*---------------------------------------------------------------------
PHYSICS LDB     TCOUNT
        ANDB    #15
        LDX     #GRAVPAT
        TST     B,X
        BEQ     PH1
        TST     >REVG
        BNE     PHR
        LDA     VY+1            VY += GRAV/256
        ADDA    GRAV
        STA     VY+1
        LDA     VY
        ADCA    #0
        STA     VY
        BRA     PH1
PHR     LDA     VY+1            gravita' inversa: VY -= GRAV/256
        SUBA    GRAV
        STA     VY+1
        LDA     VY
        SBCA    #0
        STA     VY
PH1     LDA     JOY
        BITA    #$01
        LBEQ     PH5
        LDD     >FUEL
        LBEQ     PH5
        SUBD    #1
        STD     >FUEL
        LDA     #1
        LBSR    SNDPLAY
        LDB     ANGLE
        ASLB
        ASLB
        LDX     #THRTAB
        ABX
        LDD     ,X
        STD     THX
        LDD     2,X
        STD     THY
        LDX     #THX
        LBSR    SCALE
        LDX     #THY
        LBSR    SCALE
        LDA     PODST
        CMPA    #2
        BNE     PH1B
        ASR     THX             massa doppia: spinta lineare dimezzata
        ROR     THX+1
        ASR     THY
        ROR     THY+1
        LDB     ANGLE           coppia: seno(angolo nave - angolo cavo)
        SUBB    TH
        ANDB    #31
        LDX     #SINTAB
        LDA     B,X
        BPL     PH1C
        NEGA
        LDB     #TORQUE
        MUL
        ASLB
        ROLA                    A = |s|*TORQUE/128
        STA     TMP
        LDD     OM
        SUBB    TMP
        SBCA    #0
        BRA     PH1D
PH1C    LDB     #TORQUE
        MUL
        ASLB
        ROLA
        STA     TMP
        LDD     OM
        ADDB    TMP
        ADCA    #0
PH1D    STD     OM
PH1B    LDD     VX+1
        ADDD    THX
        STD     VX+1
        LDA     VX
        LDB     THX
        BMI     PH2
        ADCA    #0
        BRA     PH3
PH2     ADCA    #$FF
PH3     STA     VX
        LDD     VY+1
        ADDD    THY
        STD     VY+1
        LDA     VY
        LDB     THY
        BMI     PH4
        ADCA    #0
        BRA     PH4A
PH4     ADCA    #$FF
PH4A    STA     VY
* rotazione del cavo
PH5     LDA     PODST
        CMPA    #2
        BNE     PH5B
        LDD     OM
        STD     TMP
        LDB     #DAMPSH
PH5A    ASR     TMP
        ROR     TMP+1
        DECB
        BNE     PH5A
        LDD     OM
        SUBD    TMP
        STD     OM
        ADDD    TH
        ANDA    #31
        STD     TH
PH5B
* attrito X: VX -= VX/64
PH5C    LDD     VX
        STD     TMP
        LDA     VX+2
        STA     TMP+2
        LDB     #6
PH6     ASR     TMP
        ROR     TMP+1
        ROR     TMP+2
        DECB
        BNE     PH6
        LDD     VX+1
        SUBD    TMP+1
        STD     VX+1
        LDA     VX
        SBCA    TMP
        STA     VX
* attrito Y: VY -= VY/256
        LDD     VY
        STD     TMP
        LDD     VY+1
        SUBD    TMP
        STD     VY+1
        LDA     VY
        LDB     TMP
        BMI     PH7
        SBCA    #0
        BRA     PH8
PH7     SBCA    #$FF
PH8     STA     VY
* X (per ora senza giro del mondo: si ferma a 2 e 253)
        LDB     PX              vecchia parte intera
        LDX     PX+1
        PSHS    B
        LDD     PX+1
        ADDD    VX+1
        STD     PX+1
        LDA     PX
        ADCA    VX
        STA     PX
        PULS    B
        TST     VX
        BMI     PH10
        CMPA    XHI
        BHI     PH9
        STB     TMP
        CMPA    TMP
        BHS     PH12
PH9     LDA     XHI
        BRA     PH11
PH10    CMPA    XLO
        BLO     PH10A
        STB     TMP
        CMPA    TMP
        BLS     PH12
PH10A   LDA     XLO
PH11    STA     PX
        CLR     PX+1
        CLR     PX+2
        CLR     VX
        CLR     VX+1
        CLR     VX+2
* Y
PH12    LDD     PY+2
        ADDD    VY+1
        STD     PY+2
        LDB     PY+1
        ADCB    VY
        STB     PY+1
        LDA     VY
        BMI     PH13
        LDA     PY
        ADCA    #0
        BRA     PH14
PH13    LDA     PY
        ADCA    #$FF
PH14    STA     PY
        LDD     PY
        CMPD    YLO
        BHS     PH15
        LDD     YLO
        BRA     PH16
PH15    CMPD    YHI
        BLS     PH17
        LDD     YHI
PH16    STD     PY
        CLR     VY
        CLR     VY+1
        CLR     VY+2
PH17    RTS
* ,X (16 bit con segno) = ,X * THRUSTK / 256
SCALE   LDD     ,X
        PSHS    A               segno
        BPL     SK1
        COMA
        COMB
        ADDD    #1
SK1     STD     TMP
        LDA     TMP+1
        LDB     #THRUSTK
        MUL
        STA     TMP+2
        LDA     TMP
        LDB     #THRUSTK
        MUL
        ADDB    TMP+2
        ADCA    #0
        TST     ,S+
        BPL     SK2
        COMA
        COMB
        ADDD    #1
SK2     STD     ,X
        RTS

GRAVPAT FCB     1,0,0,1,0,1,0,0,1,0,0,1,0,1,0,0

*---------------------------------------------------------------------
* raggio traente: giu' vicino al pod lo prende di mira; quando la
* distanza raggiunge la lunghezza del cavo il pod si aggancia
*---------------------------------------------------------------------
TRACTOR LDA     PODST
        CMPA    #2
        BEQ     TRR
        LDA     JOY
        BITA    #$02
        BNE     TR1
        CLR     PODST
TRR     RTS
TR1     LDB     SHX             |dx| in colonne
        SUBB    PODX
        BHS     TR2
        NEGB
TR2     CMPB    #40
        BHI     TRFAR
        ASLB                    1 colonna = 2 righe
        STB     TMP
        LDD     SHY
        SUBD    PODY
        BPL     TR3
        COMA
        COMB
        ADDD    #1
TR3     CMPD    #80
        BHI     TRFAR
        CMPB    TMP             distanza = max + min/2
        BHS     TR4
        LDA     TMP
        LSRB
        STB     TMP
        ADDA    TMP
        BRA     TR5
TR4     LSR     TMP
        ADDB    TMP
        TFR     B,A
TR5     TST     PODST
        BNE     TR6
        CMPA    #TETHER-2
        BHI     TRR
        INC     PODST
        RTS
TR6     CMPA    #TETHER
        BLO     TRR
        BRA     ATTACH
TRFAR   CLR     PODST
        RTS

* sceglie l'angolo del cavo piu' vicino al vettore pod -> nave
ATTACH  LDD     #$7FFF
        STD     BEST
        LDY     #FULLTAB
        CLR     CNT
AT1     LDB     SHX
        SUBB    PODX
        SUBB    ,Y
        BPL     AT2
        NEGB
AT2     ASLB
        STB     TMP
        LDD     SHY
        SUBD    PODY
        SUBB    1,Y             |dy| piccolo: basta il byte basso
        BPL     AT3
        NEGB
AT3     CLRA
        ADDB    TMP
        ADCA    #0
        CMPD    BEST
        BHS     AT4
        STD     BEST
        LDA     CNT
        STA     BIDX
AT4     LEAY    2,Y
        INC     CNT
        LDA     CNT
        CMPA    #64
        BLO     AT1
        LDA     BIDX
        CLRB
        LSRA
        RORB
        STD     TH
        LDD     #0
        STD     OM
        LBSR    TETHPTR
        LDD     PX              baricentro = nave - d
        SUBD    ,X
        STD     PX
        LDA     PY+2
        SUBA    3,X
        STA     PY+2
        LDD     PY
        SBCB    2,X
        TST     2,X
        BMI     AT5
        SBCA    #0
        BRA     AT6
AT5     SBCA    #$FF
AT6     STD     PY
        ASR     VX              quantita' di moto divisa in due
        ROR     VX+1
        ROR     VX+2
        ASR     VY
        ROR     VY+1
        ROR     VY+2
        LDA     #10
        STA     XLO
        LDA     #245
        STA     XHI
        LDD     #MAPTOP+20
        STD     YLO
        LDD     #MAPTOP+MAPH-24
        STD     YHI
        LDA     #2
        STA     PODST
        LBRA    PLACE

*---------------------------------------------------------------------
* collisione: per ogni riga della sagoma, primo e ultimo byte pieno
* contro le due pareti (stessa regola del disegno)
*---------------------------------------------------------------------
COLLIDE LDA     ANGLE
        LDB     #16
        MUL
        ADDD    #SHIPHIT
        TFR     D,Y
        LDA     #8
        STA     KCNT
        LDA     SHX
        SUBA    #2
        STA     CCOL
        LDD     SHY
        SUBD    #4
        BSR     COLBOX
        LDA     PODST
        CMPA    #2
        BNE     COR
        LDY     #PODHIT
        LDA     #5
        STA     KCNT
        LDA     PODX
        DECA
        STA     CCOL
        LDD     PODY
        SUBD    #2
* D = riga mondo, CCOL = colonna mondo, Y = sagoma, KCNT = righe
COLBOX  SUBD    #MAPTOP
        ADDD    #LEFTW
        TFR     D,U
CO1     LDA     ,Y
        CMPA    #255
        BEQ     CO3             riga vuota
        LDB     ,U
        CMPB    RIGHTW-LEFTW,U
        BHS     COHIT
        ADDA    CCOL
        CMPA    ,U
        BLO     COHIT
        LDB     RIGHTW-LEFTW,U
        CMPB    #255
        BEQ     CO3
        LDA     1,Y
        ADDA    CCOL
        CMPA    RIGHTW-LEFTW,U
        BHI     COHIT           la colonna R e' ancora aperta
CO3     LEAY    2,Y
        LEAU    1,U
        DEC     KCNT
        BNE     CO1
COR     RTS
COHIT   LDA     #DEADT
        STA     DEAD
        RTS

*---------------------------------------------------------------------
* camera: recupera meta' dello sconfinamento a ogni tick
*---------------------------------------------------------------------
CAMERA  LDB     SHX
        CLRA
        SUBB    WX
        SBCA    #0
        CMPD    #CAMXL
        BGE     CM1
        LDD     #CAMXL+1        passo = (CAMXL - d + 1)/2
        SUBB    SHX
        ADDB    WX
        LSRB
        STB     TMP
        LDB     WX
        SUBB    TMP
        BHS     CM3
        CLRB
        BRA     CM3
CM1     CMPD    #CAMXH
        BLE     CM4
        SUBD    #CAMXH-1
        LSRB
        ADDB    WX
        BCS     CM2
        CMPB    #WXMAX
        BLS     CM3
CM2     LDB     #WXMAX
CM3     STB     WX
CM4     LDD     SHY
        SUBD    WY
        CMPD    #CAMYL
        BGE     CM6
        STD     TMP
        LDD     #CAMYL+1
        SUBD    TMP
        LSRA
        RORB
        STD     TMP
        LDD     WY
        SUBD    TMP
        CMPD    #MAPTOP
        BGE     CM8
        LDD     #MAPTOP
        BRA     CM8
CM6     CMPD    #CAMYH
        BLE     CM9
        SUBD    #CAMYH-1
        LSRA
        RORB
        ADDD    WY
        CMPD    #WYMAX
        BLS     CM8
        LDD     #WYMAX
CM8     STD     WY
CM9     RTS

*---------------------------------------------------------------------
* sparo: un colpo per ogni pressione, se la casella di turno e' libera
*---------------------------------------------------------------------
FIRE    LDA     JOY
        ANDA    #$40
        BNE     FI1
        CLR     >FIREPREV
FIR     RTS
FI1     TST     >FIREPREV
        BNE     FIR
        INC     >FIREPREV
        LDA     #5
        LBSR    SNDPLAY
        LDB     >BSLOT
        LDA     #PSIZE
        MUL
        ADDD    #PART
        TFR     D,X
        TST     ,X
        BNE     FIR
        LDA     >BSLOT
        INCA
        ANDA    #NPB-1
        STA     >BSLOT
        LDA     #BLIFE
        STA     ,X
        LDA     SHX             parte dal centro della nave
        CLRB
        STD     1,X
        LDD     SHY
        STD     3,X
        CLR     5,X
        LDB     ANGLE
        LDA     #4
        MUL
        ADDD    #BVEL
        TFR     D,U
        LDD     ,U
        STD     6,X
        LDD     2,U
        STD     8,X
        BSR     PMOVE           due passi in avanti
        BSR     PMOVE
        LDD     6,X             eredita la velocita' della nave
        ADDD    VX
        STD     6,X
        LDD     8,X
        ADDD    VY
        STD     8,X
        RTS

* X = particella: un passo; carry = 1 se esce a lato
PMOVE   LDD     4,X             Y basso + frazione
        ADDD    8,X
        STD     4,X
        LDA     3,X
        LDB     8,X
        BMI     PM1
        ADCA    #0
        BRA     PM2
PM1     ADCA    #$FF
PM2     STA     3,X
        LDD     1,X
        ADDD    6,X
        STD     1,X
        TST     6,X
        BMI     PM3
        RTS                     carry = uscita a destra
PM3     BCS     PM4             negativo: senza riporto = uscita
        ORCC    #$01
        RTS
PM4     ANDCC   #$FE
        RTS

* X = particella: Y -> oggetto colpito, carry = 1; altrimenti carry = 0
POBJ    LDY     #OBJTBL
PO1     LDA     ,Y
        CMPA    #$FF
        BEQ     PO0
        TST     4,Y
        BEQ     PO3
        CMPA    #5
        BEQ     PO3
        LDD     3,X
        SUBD    2,Y
        BLO     PO3
        TSTA
        BNE     PO3
        STB     >MTMP
        LDA     ,Y
        LDB     #6
        MUL
        ADDD    #OBJTAB
        TFR     D,U
        LDB     >MTMP
        CMPB    5,U             righe
        BHS     PO3
        LDB     1,X
        SUBB    1,Y
        BLO     PO3
        CMPB    4,U             larghezza
        BHS     PO3
        ORCC    #$01
        RTS
PO3     LEAY    OSIZE,Y
        BRA     PO1
PO0     ANDCC   #$FE
        RTS

*---------------------------------------------------------------------
* un tick per tutte le particelle
*---------------------------------------------------------------------
PTICK   LDX     #PART
        CLR     >PIDX
PT1     TST     ,X
        BEQ     PT5
        DEC     ,X
        BEQ     PT5
        LBSR     PMOVE
        BCS     PTKILL
        LBSR    PWALL
        BCS     PTKILL
        LDA     >PIDX
        CMPA    #EB0
        BLO     PT2
        LBSR    EBHIT           proiettile nemico: contro la nave
        BRA     PT5
PT2     BSR     POBJ
        BCC     PT5
        CLR     ,X
        LDA     >PIDX
        CMPA    #NPB
        BHS     PT5             i detriti non distruggono
        LDA     ,Y
        CMPA    #4
        BHI     PTG
        CLR     4,Y             cannone o serbatoio distrutto
        LDD     #$0101
        STD     >OBJDIRT
        LDA     #$75
        LDB     ,Y
        CMPB    #4
        BNE     PT2A
        LDA     #$15
PT2A    LBSR    SCOREADD
        PSHS    X
        BSR     EXPLODE
        PULS    X
        BRA     PT5
PTG     CMPA    #6              generatore: danno, poi assorbe
        BEQ     PTG6
        CMPA    #7              interruttori (7, 8): aprono la porta
        BLO     PT5
        LDA     #DOORHIT
        STA     >DOORA
        PSHS    X
        BSR     EXPLODE
        PULS    X
        BRA     PT5
PTG6    PSHS    X
        LBSR    GENHIT
        BSR     EXPLODE
        PULS    X
        BRA     PT5
PTKILL  CLR     ,X
PT5     LEAX    PSIZE,X
        INC     >PIDX
        LDA     >PIDX
        CMPA    #NPART
        BLO     PT1
        RTS

* Y = oggetto: NDEB detriti dal suo centro, direzioni casuali
EXPLODE LDA     #7
        LBSR    SNDPLAY
        LDA     #NDEB
        STA     >MCNT
EX1     LDB     >DSLOT
        INCB
        ANDB    #15
        STB     >DSLOT
        ADDB    #NPB
        LDA     #PSIZE
        MUL
        ADDD    #PART
        TFR     D,X
        BSR     RND
        ANDA    #7
        ADDA    #8
        STA     ,X              vita 8..15
        LDA     1,Y
        ADDA    #2
        LDB     #128
        STD     1,X
        LDD     2,Y
        ADDD    #4
        STD     3,X
        CLR     5,X
        BSR     RND
        ANDA    #$7C            angolo * 4
        LDU     #BVEL
        LEAU    A,U
        LDD     ,U
        ASRA
        RORB
        STD     6,X
        LDD     2,U
        ASRA
        RORB
        STD     8,X
        BSR     RND
        BPL     EX2
        ASR     6,X             meta' dei detriti e' piu' lenta
        ROR     7,X
        ASR     8,X
        ROR     9,X
EX2     DEC     >MCNT
        BNE     EX1
        RTS

* A = numero pseudocasuale (registro a scorrimento a 16 bit)
RND     PSHS    B
        LDB     #8
RN1     LSL     >SEED+1
        ROL     >SEED
        BCC     RN2
        LDA     >SEED+1
        EORA    #$2D
        STA     >SEED+1
RN2     DECB
        BNE     RN1
        LDA     >SEED+1
        PULS    B,PC

*---------------------------------------------------------------------
* urto di nave e pod contro gli oggetti (sagome per riga)
*---------------------------------------------------------------------
OBJCOL  TST     DEAD
        LBNE     OCR
        LDA     ANGLE
        LDB     #16
        MUL
        ADDD    #SHIPHIT
        STD     >HITP
        LDA     #8
        STA     >HITN
        LDA     SHX
        SUBA    #2
        STA     >HITC
        LDD     SHY
        SUBD    #4
        STD     >HITR
        BSR     OCBOX
        LDA     PODST
        CMPA    #2
        LBNE     OCR
        LDD     #PODHIT
        STD     >HITP
        LDA     #5
        STA     >HITN
        LDA     PODX
        DECA
        STA     >HITC
        LDD     PODY
        SUBD    #2
        STD     >HITR
OCBOX   LDY     #OBJTBL
OC1     LDA     ,Y
        CMPA    #$FF
        LBEQ     OCR
        TST     4,Y
        BEQ     OC8
        CMPA    #5
        BEQ     OC8
        LDD     >HITR           riga della sagoma - riga dell'oggetto
        SUBD    2,Y
        CMPD    #16
        BGE     OC8
        CMPD    #-16
        BLE     OC8
        STB     >MTMP           scarto con segno
        LDA     ,Y
        LDB     #6
        MUL
        ADDD    #OBJTAB
        TFR     D,U
        LDA     5,U             righe oggetto
        STA     >MROWS
        LDU     2,U             sagoma oggetto
        LDX     >HITP
        LDA     >HITN
        STA     >MCNT
OC2     LDB     >MTMP
        BMI     OC4
        CMPB    >MROWS
        BHS     OC4
        ASLB
        PSHS    U
        LEAU    B,U
        LDA     ,X              riga nave vuota?
        CMPA    #255
        BEQ     OC3
        LDB     ,U              riga oggetto vuota?
        CMPB    #255
        BEQ     OC3
        ADDA    >HITC           sinistra nave
        LDB     1,U
        ADDB    1,Y             destra oggetto
        STB     >MTMP2
        CMPA    >MTMP2
        BHI     OC3
        LDA     1,X
        ADDA    >HITC           destra nave
        LDB     ,U
        ADDB    1,Y             sinistra oggetto
        STB     >MTMP2
        CMPA    >MTMP2
        BLO     OC3
        LDA     #DEADT
        STA     DEAD
OC3     PULS    U
OC4     LEAX    2,X
        INC     >MTMP
        DEC     >MCNT
        BNE     OC2
OC8     LEAY    OSIZE,Y
        LBRA     OC1
OCR     RTS

        INCLUDE "thrust_ship_hit.inc"
THRTAB
        FDB     $0000,$D800
        FDB     $03E7,$D8C5
        FDB     $07A7,$DB0B
        FDB     $0B1D,$DEBE
        FDB     $0E24,$E3B7
        FDB     $10A1,$E9C7
        FDB     $127A,$F0B1
        FDB     $139E,$F832
        FDB     $1400,$0000
        FDB     $139E,$07CE
        FDB     $127A,$0F4F
        FDB     $10A1,$1639
        FDB     $0E24,$1C49
        FDB     $0B1D,$2142
        FDB     $07A7,$24F5
        FDB     $03E7,$273B
        FDB     $0000,$2800
        FDB     $FC19,$273B
        FDB     $F859,$24F5
        FDB     $F4E3,$2142
        FDB     $F1DC,$1C49
        FDB     $EF5F,$1639
        FDB     $ED86,$0F4F
        FDB     $EC62,$07CE
        FDB     $EC00,$0000
        FDB     $EC62,$F832
        FDB     $ED86,$F0B1
        FDB     $EF5F,$E9C7
        FDB     $F1DC,$E3B7
        FDB     $F4E3,$DEBE
        FDB     $F859,$DB0B
        FDB     $FC19,$D8C5
PODHIT
        FCB     $00,$02,$00,$02,$00,$02,$00,$02,$00,$02
FULLTAB
        FCB     $00,$E8,$01,$E8,$02,$E8,$03,$E9,$05,$EA,$06,$EB,$07,$EC,$08,$ED
        FCB     $08,$EF,$09,$F1,$0A,$F3,$0B,$F5,$0B,$F7,$0B,$F9,$0C,$FB,$0C,$FE
        FCB     $0C,$00,$0C,$02,$0C,$05,$0B,$07,$0B,$09,$0B,$0B,$0A,$0D,$09,$0F
        FCB     $08,$11,$08,$13,$07,$14,$06,$15,$05,$16,$03,$17,$02,$18,$01,$18
        FCB     $00,$18,$FF,$18,$FE,$18,$FD,$17,$FB,$16,$FA,$15,$F9,$14,$F8,$13
        FCB     $F8,$11,$F7,$0F,$F6,$0D,$F5,$0B,$F5,$09,$F5,$07,$F4,$05,$F4,$02
        FCB     $F4,$00,$F4,$FE,$F4,$FB,$F5,$F9,$F5,$F7,$F5,$F5,$F6,$F3,$F7,$F1
        FCB     $F8,$EF,$F8,$ED,$F9,$EC,$FA,$EB,$FB,$EA,$FD,$E9,$FE,$E8,$FF,$E8
SINTAB
        FCB     $00,$19,$31,$47,$5A,$6A,$75,$7D,$7F,$7D,$75,$6A,$5A,$47,$31,$19
        FCB     $00,$E7,$CF,$B9,$A6,$96,$8B,$83,$81,$83,$8B,$96,$A6,$B9,$CF,$E7
BVEL
        FDB     $0000,$FD80
        FDB     $003E,$FD8C
        FDB     $007A,$FDB1
        FDB     $00B2,$FDEC
        FDB     $00E2,$FE3B
        FDB     $010A,$FE9C
        FDB     $0128,$FF0B
        FDB     $013A,$FF83
        FDB     $0140,$0000
        FDB     $013A,$007D
        FDB     $0128,$00F5
        FDB     $010A,$0164
        FDB     $00E2,$01C5
        FDB     $00B2,$0214
        FDB     $007A,$024F
        FDB     $003E,$0274
        FDB     $0000,$0280
        FDB     $FFC2,$0274
        FDB     $FF86,$024F
        FDB     $FF4E,$0214
        FDB     $FF1E,$01C5
        FDB     $FEF6,$0164
        FDB     $FED8,$00F5
        FDB     $FEC6,$007D
        FDB     $FEC0,$0000
        FDB     $FEC6,$FF83
        FDB     $FED8,$FF0B
        FDB     $FEF6,$FE9C
        FDB     $FF1E,$FE3B
        FDB     $FF4E,$FDEC
        FDB     $FF86,$FDB1
        FDB     $FFC2,$FD8C

        INCLUDE "thrust_m5_log.inc"
        INCLUDE "thrust_m5_door.inc"
        INCLUDE "thrust_m5_gun.inc"

B6END
        IFGT    B6END-$A000
        ERROR   "il banco 6 supera 16 KB"
        ENDC
