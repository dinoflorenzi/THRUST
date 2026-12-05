*---------------------------------------------------------------------
* HUD M4c: punteggio, vite, carburante, livello, conto alla rovescia.
* Si ridisegna solo quando cambia qualcosa rispetto a quanto gia'
* scritto in QUESTO buffer (HUDV, HUDN byte per buffer).
*---------------------------------------------------------------------
HUDN    EQU     11
HUD     LDX     #HUDS
        LDA     LEVEL
        STA     ,X+
        LDA     FPS
        STA     ,X+
        LDA     MAXF
        STA     ,X+
        LDA     >SPUR
        STA     ,X+
        LDA     >LIVES
        STA     ,X+
        LDD     >FUEL
        STD     ,X++
        LDD     >SCORE
        STD     ,X++
        LDA     >SCORE+2
        STA     ,X+
        LDA     >CDTM
        STA     ,X
        LDU     #HUDV
        TST     BACK
        BEQ     HU0
        LEAU    HUDN,U
HU0     TST     NOSYNC
        BNE     HU1
        LDX     #HUDS
        LEAY    ,U
        LDB     #HUDN
HU0A    LDA     ,X+
        CMPA    ,Y+
        BNE     HU1
        DECB
        BNE     HU0A
        RTS
HU1     LDX     #HUDS
        LDB     #HUDN
HU1A    LDA     ,X+
        STA     ,U+
        DECB
        BNE     HU1A
        LDA     #$22            barra di controllo dei piani
        STA     PLANEA+80
        STA     PLANEA+120
        LDA     #$33
        STA     PLANEB+80
        STA     PLANEB+120
* punteggio: 6 cifre BCD e uno zero fisso
        LDA     #4
        LBSR     SETCOL
        LDA     >HUDS+7
        LDB     #1
        LBSR     DBCD
        LDA     >HUDS+8
        LDB     #3
        LBSR     DBCD
        LDA     >HUDS+9
        LDB     #5
        LBSR     DBCD
        CLRA
        LDB     #7
        LBSR    DIGAT
* vite (verde)
        LDA     #3
        LBSR     SETCOL
        LDA     >HUDS+4
        LDB     #10
        LBSR    DIGAT
* carburante: rosso sotto 200
        LDD     >HUDS+5
        CMPD    #200
        LDA     #4
        BHS     HU2
        LDA     #2
HU2     LBSR     SETCOL
        LDD     >HUDS+5
        LBSR     DEC4
        LDA     >DGBUF
        LDB     #13
        LBSR    DIGAT
        LDA     >DGBUF+1
        LDB     #14
        LBSR    DIGAT
        LDA     >DGBUF+2
        LDB     #15
        LBSR    DIGAT
        LDA     >DGBUF+3
        LDB     #16
        LBSR    DIGAT
* livello
        LDA     #4
        LBSR     SETCOL
        LDA     >HUDS
        INCA
        CMPA    #9
        BLS     HU3
        LDA     #9
HU3     LDB     #20
        LBSR    DIGAT
* conto alla rovescia (rosso), vuoto se non attivo
        LDA     #2
        LBSR     SETCOL
        LDA     >HUDS+10
        LDB     #10             cifra 10 = vuoto
        CMPA    #$FF
        BNE     HU4
        TFR     B,A
        BRA     HU6
HU4     CMPA    #10
        BLO     HU5
        LDA     #1              "10"
        LDB     #24
        LBSR    DIGAT
        CLRA
        LDB     #25
        LBSR    DIGAT
        BRA     HU7
HU5     PSHS    A
        LDA     #10
        LDB     #24
        LBSR    DIGAT
        PULS    A
        LDB     #25
        LBSR    DIGAT
        BRA     HU7
HU6     LDB     #24
        LBSR    DIGAT
        LDA     #10
        LDB     #25
        LBSR    DIGAT
HU7
        IFNE    DEBUG
        LDA     #4
        BSR     SETCOL
        LDA     >HUDS+1         FPS
        LDB     #-1
HU8     INCB
        SUBA    #10
        BCC     HU8
        ADDA    #10
        PSHS    A
        TFR     B,A
        LDB     #29
        LBSR    DIGAT
        PULS    A
        LDB     #30
        LBSR    DIGAT
        LDA     >HUDS+2         MAXF
        CMPA    #9
        BLS     HU9
        LDA     #9
HU9     LDB     #32
        LBSR    DIGAT
        LDA     >HUDS+3         SPUR
HU10    CMPA    #10
        BLO     HU11
        SUBA    #10
        BRA     HU10
HU11    LDB     #34
        LBSR    DIGAT
        ENDC
        TST     NOSYNC          quadratino rosso = TICK fermo
        BEQ     HUR
        LDA     #$22
        STA     PLANEA+4*40+37
        STA     PLANEA+5*40+37
HUR     LDA     #4              colore di riposo
        BRA     SETCOL

* A = colore (1-4) per le cifre
SETCOL  LDX     #PIXTAB
        STA     1,X
        ASLA
        ASLA
        ASLA
        ASLA
        STA     2,X
        ORA     1,X
        STA     3,X
        RTS
* A = byte BCD, B = colonna: due cifre
DBCD    PSHS    A,B
        LSRA
        LSRA
        LSRA
        LSRA
        LBSR    DIGAT
        PULS    A,B
        ANDA    #$0F
        INCB
        LBRA    DIGAT
* D = valore (<= 9999) -> 4 cifre in DGBUF
DEC4    CMPD    #9999
        BLS     DC0
        LDD     #9999
DC0     LDX     #DGBUF
        LDY     #DTAB
DC1     CLR     ,X
DC2     CMPD    ,Y
        BLO     DC3
        SUBD    ,Y
        INC     ,X
        BRA     DC2
DC3     LEAX    1,X
        LEAY    2,Y
        CMPY    #DTAB+8
        BLO     DC1
        RTS
DTAB    FDB     1000,100,10,1
