*=====================================================================
* M4b, parte fissa: vite, scelta della ripartenza, scudo (variabili)
*=====================================================================
LIVES   FCB     INITLIVES       vite di riserva
SHIELD  FCB     0               !=0 se lo scudo e' acceso
RSIDX   FCB     0               voce di ripartenza scelta
RSPOD   FCB     0               1 = riparte agganciato al pod
RSN     FCB     0
GPROB   FCB     1               probabilita' di sparo (su 256)
DXV     FDB     0
ETMP    FCB     0,0,0,0

* fine del tempo di urto: perde una vita, sceglie il punto di ripartenza
LOSELIFE
        LDD     >FUEL           senza carburante: fine partita
        BEQ     LL0
        TST     >LIVES
        BNE     LL1
LL0     LBSR    GAMEOVER
        LBSR    TITLE
        LBSR    INITGAME        partita finita: tutto da capo
        LBRA    NEWLEVEL
LL1     DEC     >LIVES
RETRYLV BSR     SELRST
        LDX     #PART+EB0*PSIZE proiettili nemici ancora in volo
LL2     CLR     ,X+
        CMPX    #PARTEND
        BLO     LL2
        LBRA    RESPAWN

* come nell'originale: prima voce con Y >= Y della nave; senza pod si
* torna alla precedente, con il pod si usa questa (non l'ultima)
SELRST  LDA     #BANKLEV
        STA     RAMBANK
        LDB     LEVEL
        ASLB
        LDX     >B5_RST
        ABX
        LDX     ,X
        LDA     ,X+
        STA     >RSN
        CLR     >RSIDX
        CLR     >RSPOD
SR1     LDD     1,X
        SUBD    SHY
        BHS     SR2
        LEAX    6,X
        INC     >RSIDX
        LDA     >RSIDX
        CMPA    >RSN
        BLO     SR1
        LDA     >RSN            nessuna: l'ultima, senza pod
        DECA
        STA     >RSIDX
        BRA     SR9
SR2     LDA     PODST
        CMPA    #2
        BNE     SR3
        LDA     >RSIDX
        INCA
        CMPA    >RSN
        BEQ     SR9
        INC     >RSPOD
        BRA     SR9
SR3     LDA     >RSIDX
        BEQ     SR9
        DECA
        STA     >RSIDX
SR9     LDA     #BANKLOG
        STA     RAMBANK
        RTS

* legge la voce RSIDX: posizione della nave (o baricentro col pod)
RSLOAD  LDA     #BANKLEV
        STA     RAMBANK
        LDB     LEVEL
        ASLB
        LDX     >B5_RST
        ABX
        LDX     ,X
        LDA     >RSIDX
        LDB     #6
        MUL
        LEAX    1,X
        ABX
        LDA     ,X
        STA     PX
        LDD     1,X
        STD     PY
        LDA     #BANKLOG
        STA     RAMBANK
        TST     >RSPOD
        BEQ     RSL9
        LDA     #2              pod appeso sotto la nave
        STA     PODST
        LDA     #10
        STA     XLO
        LDA     #245
        STA     XHI
        LDD     #MAPTOP+20
        STD     YLO
        LDD     #MAPTOP+MAPH-24
        STD     YHI
RSL9    RTS
