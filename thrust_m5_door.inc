*=====================================================================
* PORTE (livelli 3, 4, 5): riscrivono righe della tabella LEFTW.
* Porta chiusa = parete sinistra >= destra (roccia piena e collisione).
* A = contatore dell'interruttore (DOORHIT al colpo, scende di 1/tick)
* B = apertura: segue A se A < max, altrimenti sale di 1 fino a max
*=====================================================================
DOORTICK LDA    >DOORA
        BEQ     DRT1
        DEC     >DOORA
DRT1     LDA     LEVEL
        CMPA    #3
        BEQ     DL3
        CMPA    #4
        BEQ     DL4
        CMPA    #5
        LBEQ    DL5
DRET    RTS

* A = massimo; ritorna Z se B non e' cambiato rispetto a quanto scritto
DRAMP   CMPA    >DOORA
        BHI     DRA1
        CMPA    >DOORB
        BLS     DRA9
        INC     >DOORB
        BRA     DRA9
DRA1    LDB     >DOORA
        STB     >DOORB
DRA9    LDB     >DOORB
        CMPB    >DOORP
        RTS

DL3     LDA     #16
        BSR     DRAMP
        BEQ     DRET
        STB     >DOORP
        LDA     #$AE
        SUBA    >DOORB
        LDX     #LEFTW+361
        LDB     #13
DL3L    STA     ,X+
        DECB
        BNE     DL3L
        BRA     DINV

DL4     LDA     #21
        BSR     DRAMP
        BEQ     DRET
        STB     >DOORP
        LDX     #LEFTW+580
        LDA     #1
DL4L    CMPA    >DOORB
        BHI     DL4C
        LDB     #$98
        BRA     DL4S
DL4C    LDB     #$A6
DL4S    STB     ,X+
        INCA
        CMPA    #22
        BNE     DL4L
        BRA     DINV

DL5     LDA     #18
        LBSR    DRAMP
        BEQ     DRET
        STB     >DOORP
        LDA     #$C0
        SUBA    >DOORB
        LDX     #LEFTW+624
        LDB     #7
DL5T    STA     ,X+
        INCA
        DECB
        BNE     DL5T
        LDB     #8
DL5B    STA     ,X+
        DECA
        DECB
        BNE     DL5B

* i due buffer devono ridisegnare il terreno
DINV    LDA     #$FF
        STA     >BCAM
        STA     >BCAM+3
        RTS
