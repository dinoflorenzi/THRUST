*=====================================================================
* M4c, parte fissa: carburante, punteggio, generatore, missione
*=====================================================================
FUEL    FDB     1000            carburante (binario)
SCORE   FCB     0,0,0           punteggio BCD, 6 cifre (si mostra uno 0 in piu')
GDMG    FCB     50              danno permanente del generatore
GREC    FCB     15              ricarica: finche' > 0 i cannoni tacciono
CDTM    FCB     $FF             conto alla rovescia ($FF = non attivo)
CDTK    FCB     0               tick fra un secondo e l'altro del conto
MISSION FCB     1
GPROBB  FCB     1               probabilita' di sparo di base
GMOD    FCB     0
REVG    FCB     0               gravita' inversa ($FF = si)
INVIS   FCB     0               terreno invisibile ($FF = si)
DOORA   FCB     0               contatore interruttore
DOORB   FCB     0               apertura della porta
DOORP   FCB     $FF             apertura gia' scritta in tabella               +8 dopo un pianeta distrutto (un livello)
DGBUF   RMB     4
HUDS    RMB     HUDN
HUDV    RMB     2*HUDN

* nuova partita
INITGAME
        LDD     #1000
        STD     >FUEL
        CLR     >SCORE
        CLR     >SCORE+1
        CLR     >SCORE+2
        LDA     #INITLIVES
        STA     >LIVES
        LDA     #1
        STA     >MISSION
        STA     >GPROBB
        ADDA    #GUNBOOST
        STA     >GPROB
        CLR     >GMOD
        CLR     >REVG
        CLR     >INVIS
        CLR     LEVEL
        RTS

C4LEVEL LDA     #50
        STA     >GDMG
        CLR     >DOORA
        CLR     >DOORB
        LDA     #$FF
        STA     >DOORP
        RTS
C4RESP  LDA     #15
        STA     >GREC
        LDA     #$FF
        STA     >CDTM
        TST     >REVG           gravita' inversa: nave a testa in giu', pod sopra
        BEQ     C4R9
        LDA     #16
        STA     ANGLE
        STA     TH
C4R9    RTS

* livello successivo; dopo l'ultimo cambiano i modificatori
* (normale, gravita' inversa, invisibile, inversa+invisibile)
NEXTLVL LDA     LEVEL
        INCA
        CMPA    >NLEV
        BLO     NXL2
        CLRA
        LDB     >REVG
        COMB
        STB     >REVG
        BNE     NXL2
        LDB     >INVIS
        COMB
        STB     >INVIS
NXL2    STA     LEVEL
        RTS

* fine livello, A = 1 completata, 2 fallita (pianeta distrutto),
* 3 da ripetere, 4 fine partita
ENDLEVEL
        CMPA    #4
        LBEQ    LL0
        CMPA    #3
        LBEQ    RETRYLV
        LDA     >MISSION
        INCA
        STA     >MISSION
        CMPA    #3
        BLO     NX1
        LDA     >GPROBB
        INCA
        CMPA    #$23
        BLS     NX0
        LDA     #$23
NX0     STA     >GPROBB
NX1     LDA     >GPROBB
        ADDA    >GMOD
        ADDA    #GUNBOOST
        STA     >GPROB
        CLR     >GMOD
        LBSR    NEXTLVL
        LBRA    NEWLEVEL
