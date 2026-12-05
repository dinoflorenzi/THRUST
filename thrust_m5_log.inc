*---------------------------------------------------------------------
* M4c, banco 6: punteggio, generatore, rifornimento, uscita
*---------------------------------------------------------------------
* A = valore BCD da sommare alle cifre basse; +1 vita ogni 10000
SCOREADD
        PSHS    B
        LDB     >SCORE+1
        ANDB    #$F0
        PSHS    B
        ADDA    >SCORE+2
        DAA
        STA     >SCORE+2
        LDA     >SCORE+1
        ADCA    #0
        DAA
        STA     >SCORE+1
        LDA     >SCORE
        ADCA    #0
        DAA
        STA     >SCORE
        LDA     >SCORE+1
        ANDA    #$F0
        CMPA    ,S+
        BEQ     SA9
        LDA     >LIVES
        CMPA    #9
        BHS     SA9
        INC     >LIVES
        LDA     #8
        LBSR    SNDPLAY
SA9     PULS    B,PC

* colpo al generatore: danno casuale; oltre 255 parte il conto
GENHIT  LBSR     RND
        ANDA    #$1F
        ADDA    >GDMG
        STA     >GDMG
        STA     >GREC
        BCC     GH9
        TST     >CDTM
        BPL     GH9
        LDA     #$FF
        STA     >GREC
        LDA     #10
        STA     >CDTM
        LDA     #1
        STA     >CDTK
GH9     RTS

* ogni tick: ricarica del generatore e conto alla rovescia
C4TICK  LDA     TCOUNT
        ANDA    #1
        BNE     C41
        LDA     >GREC
        BEQ     C41
        DEC     >GREC
C41     DEC     >CDTK
        BPL     C4R
        LDA     #32
        STA     >CDTK
        LDA     >CDTM
        BMI     C4R
        BEQ     C4R
        LDA     #6
        LBSR    SNDPLAY
        DEC     >CDTM
        BNE     C4R
        TST     DEAD
        BNE     C4R
        LDA     #DEADT          zero: la nave salta in aria
        STA     DEAD
C4R     RTS

* serbatoi: scudo/raggio premuto, pod non agganciato, nave sopra
REFUEL  CLR     >BEAMON
        LDA     JOY
        BITA    #$02
        BEQ     RFUR
        LDA     PODST
        CMPA    #2
        BEQ     RFUR
        LDY     #OBJTBL
RFU1     LDA     ,Y
        CMPA    #$FF
        BEQ     RFUR
        CMPA    #4
        BNE     RFU3
        TST     4,Y
        BEQ     RFU3
        LDB     1,Y
        SUBB    SHX
        ADDB    #2
        BEQ     RFU3
        CMPB    #6
        BHS     RFU3
        LDD     2,Y
        SUBD    SHY
        ADDD    #4
        TSTA
        BNE     RFU3
        CMPB    #28
        BHS     RFU3
        LDA     #3
        LBSR    SNDPLAY
        INC     5,Y
        LDA     #1
        STA     >BEAMON
        STB     >BEAMD
        LDD     >FUEL
        ADDD    #11
        CMPD    #9999
        BLS     RFU2
        LDD     #9999
RFU2     STD     >FUEL
        LDA     5,Y
        CMPA    #26
        BLO     RFU3
        CLR     4,Y             serbatoio svuotato
        LDD     #$0101
        STD     >OBJDIRT
        LDA     #$30
        LBSR     SCOREADD
RFU3     LEAY    OSIZE,Y
        BRA     RFU1
RFUR     RTS

* uscita dall'alto: A = 0 niente, 1 missione completata, 2 pianeta
* distrutto (fallita), 3 si ripete, 4 fine partita (senza carburante)
C4EXIT  LDD     PY
        CMPD    #288
        BHS     CX0
        LDD     >FUEL
        BEQ     CX4
        LDA     PODST
        CMPA    #2
        BEQ     CX1
        TST     >CDTM
        BMI     CX3
        LDA     #8
        STA     >GMOD
        LDA     #2
        RTS
CX3     LDA     #3
        RTS
CX4     LDA     #4
        RTS
CX0     CLRA
        RTS
CX1     LDA     LEVEL
        ADDA    #5
        TST     >CDTM
        BMI     CX2
        ADDA    #5
CX2     TFR     A,B
CX5     LDA     #$40
        LBSR     SCOREADD
        DECB
        BNE     CX5
        LDA     #8              suono di fine missione
        LBSR    SNDPLAY
        LDA     #1
        RTS
