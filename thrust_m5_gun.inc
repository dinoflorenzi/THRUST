*---------------------------------------------------------------------
* M4b, banco 6: cannoni nemici, proiettili nemici contro nave e scudo
*---------------------------------------------------------------------
GOFFX   FCB     4,4,1,1         scarto del proiettile dal cannone
GOFFY   FCB     0,8,0,8
GSPREAD FCB     1,3,7,15

* ogni tick: i cannoni visibili sparano con probabilita' GPROB/256
GUNS    TST     >GREC           generatore danneggiato: cannoni zitti
        BNE     GNR
        LDY     #OBJTBL
GN2     LDA     ,Y
        CMPA    #$FF
        BEQ     GNR
        CMPA    #3
        BHI     GN8             solo cannoni (tipi 0-3)
        TST     4,Y
        BEQ     GN8
        LDB     1,Y             visibile: colonna
        CLRA
        SUBB    WX
        SBCA    #0
        CMPD    #-5
        BLT     GN8
        CMPD    #COLS
        BGE     GN8
        LDD     2,Y             e riga
        SUBD    WY
        CMPD    #-8
        BLT     GN8
        CMPD    #ROWS
        BGE     GN8
        LBSR    RND
        CMPA    >GPROB
        BHS     GN8
        PSHS    Y
        BSR     GFIRE
        PULS    Y
GN8     LEAY    OSIZE,Y
        BRA     GN2
GNR     RTS

* Y = cannone: un proiettile nella prima casella libera
GFIRE   LDX     #PART+EB0*PSIZE
        LDB     #NEB
GF1     TST     ,X
        BEQ     GF2
        LEAX    PSIZE,X
        DECB
        BNE     GF1
        RTS
GF2     LDA     #4
        LBSR    SNDPLAY
        LDA     #BLIFE
        STA     ,X
        LDB     ,Y
        LDU     #GOFFX
        LDA     B,U
        ADDA    1,Y
        LDB     #128
        STD     1,X
        LDB     ,Y
        LDU     #GOFFY
        LDB     B,U
        CLRA
        ADDD    2,Y
        STD     3,X
        CLR     5,X
        LBSR    RND             direzione: base + (rnd & dispersione) + (rnd & 3)
        ANDA    #3
        STA     >MTMP
        LBSR    RND
        LDB     5,Y
        ANDB    #3
        LDU     #GSPREAD
        ANDA    B,U
        LDB     5,Y
        ANDB    #$1C
        PSHS    B
        ADDA    ,S+
        ADDA    >MTMP
        ANDA    #31
        ASLA
        ASLA
        LDU     #BVEL
        LEAU    A,U
        LDD     ,U
        STD     6,X
        LDD     2,U
        STD     8,X
        RTS

* X = proiettile nemico gia' mosso: colpisce la nave o lo scudo
EBHIT   TST     DEAD
        BNE     EBR
        LDB     1,X             dx = colonna - SHX (16 bit)
        CLRA
        SUBB    SHX
        SBCA    #0
        STD     >DXV
        LDD     3,X             dy = riga - SHY
        SUBD    SHY
        TST     >SHIELD
        BEQ     EB2
        CMPD    #-6             scudo: assorbe dentro 9 x 13
        BLT     EBR
        CMPD    #6
        BGT     EBR
        LDD     >DXV
        CMPD    #-4
        BLT     EBR
        CMPD    #4
        BGT     EBR
        CLR     ,X
        RTS
EB2     ADDD    #4              riga della sagoma 0..7
        CMPD    #8
        BHS     EBR
        ASLB
        PSHS    B
        LDA     ANGLE
        LDB     #16
        MUL
        ADDD    #SHIPHIT
        TFR     D,U
        PULS    B
        LEAU    B,U
        LDA     ,U
        CMPA    #255
        BEQ     EBR
        LDD     >DXV            colonna nella sagoma = dx + 2
        ADDD    #2
        TSTA
        BNE     EBR
        CMPB    ,U
        BLO     EBR
        CMPB    1,U
        BHI     EBR
        LDA     #DEADT
        STA     DEAD
        CLR     ,X
EBR     RTS

* esplosione della nave: due scoppi di detriti dal suo centro
SHIPEXP LDA     SHX
        SUBA    #2
        STA     >ETMP+1
        LDD     SHY
        SUBD    #4
        STD     >ETMP+2
        LDY     #ETMP
        LBSR    EXPLODE
        LDY     #ETMP
        LBRA    EXPLODE
