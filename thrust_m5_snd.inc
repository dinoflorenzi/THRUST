*=====================================================================
* SUONI (M5c): DAC a 6 bit su $A7CD bit 0-5 (PIA porta B), come in Burger Time.
* Un canale solo, una raffica di NSAMP campioni per tick di gioco
* (nessun timer piu' veloce dell'IRQ a 50 Hz). Il bit 6 di $A7CD
* resta ingresso (fuoco joystick): DDRB = $3F.
* Effetti = priorita': piu' alto vince. SNDPLAY: A = effetto (conserva B,X,Y,U).
*   1 spinta  2 scudo  3 rifornimento  4 sparo nemico  5 sparo
*   6 conto alla rovescia  7 esplosione  8 vita extra  9 morte nave
* SOUND=0 li disattiva (SNDPLAY e SNDTICK diventano RTS).
*=====================================================================
SOUND   EQU     1
NSAMP   EQU     96              campioni per tick (~28 cicli l'uno)

        IFNE    SOUND
* DDRB: [DA VERIFICARE] sequenza CRB bit 2 = 0 -> DDR, poi bit 2 = 1 -> dati
SNDINIT LDA     >JOYCRB
        ANDA    #$FB
        STA     >JOYCRB
        LDA     #$3F
        STA     >JOYBTN
        LDA     >JOYCRB
        ORA     #$04
        STA     >JOYCRB
        LDA     #$20
        STA     >JOYBTN
        CLR     >SNDREQ
        CLR     >SNDCUR
        CLR     >SNDREM
        CLR     >SNDPH
        LDA     #1
        STA     >SNDLF
        RTS

SNDPLAY CMPA    >SNDREQ
        BLS     SNDR
        STA     >SNDREQ
SNDR    RTS

SNDTICK PSHS    D,X,Y
        LDA     >SNDREQ
        BEQ     STB1
        CLR     >SNDREQ
        LDB     >SNDREM
        BEQ     STLD            canale libero
        CMPA    >SNDCUR
        BLO     STB1            effetto meno importante: ignorato
STLD    STA     >SNDCUR
        LDB     #6
        MUL
        SUBD    #6
        ADDD    #SNDTAB
        TFR     D,X
        LDA     ,X
        STA     >SNDTYP
        LDA     1,X
        STA     >SNDSTP
        LDA     2,X
        STA     >SNDDLT
        LDA     3,X
        STA     >SNDAMP
        LDA     4,X
        STA     >SNDADC
        LDA     5,X
        STA     >SNDREM
STB1    LDA     >SNDREM
        LBEQ     STRET
        TST     >SNDTYP
        BNE     STNOI
* onda quadra: fase a 8 bit, passo SNDSTP (freq ~ 140 Hz x passo)
        LDA     #$20
        ADDA    >SNDAMP
        STA     >SNDHI
        LDA     #$20
        SUBA    >SNDAMP
        STA     >SNDLO
        LDA     >SNDPH
        LDY     #NSAMP
SQ1     ADDA    >SNDSTP
        BMI     SQH
        LDB     >SNDLO
        BRA     SQS
SQH     LDB     >SNDHI
SQS     STB     >JOYBTN
        LEAY    -1,Y
        BNE     SQ1
        STA     >SNDPH
        BRA     STEND
* rumore: LFSR a 8 bit aggiornato quando la fase da' riporto (passo = velocita')
STNOI   LDA     #$1F
STN1    CMPA    >SNDAMP
        BLS     STN2
        LSRA
        BRA     STN1
STN2    STA     >SNDMSK
        TFR     A,B
        INCB
        LSRB
        NEGB
        ADDB    #$20
        STB     >SNDBAS
        LDA     >SNDPH
        LDY     #NSAMP
SNN1     ADDA    >SNDSTP
        BCC     SNN3
        LSR     >SNDLF
        BCC     SNN2
        LDB     >SNDLF
        EORB    #$B8
        STB     >SNDLF
SNN2     LDB     >SNDLF
        ANDB    >SNDMSK
        ADDB    >SNDBAS
        STB     >JOYBTN
SNN3     LEAY    -1,Y
        BNE     SNN1
        STA     >SNDPH
STEND   LDA     #$20            DAC a riposo al centro
        STA     >JOYBTN
        LDB     >SNDSTP         glissando e smorzamento
        ADDB    >SNDDLT
        BGT     STU1
        LDB     #1
STU1    STB     >SNDSTP
        LDA     >SNDAMP
        SUBA    >SNDADC
        BHS     STU2
        CLRA
STU2    STA     >SNDAMP
        DEC     >SNDREM
        BNE     STRET
        CLR     >SNDCUR
STRET   PULS    D,X,Y,PC

* per effetto: tipo (0 quadra, 1 rumore), passo, delta passo, ampiezza, calo, durata (tick)
SNDTAB  FCB     1,60,0,7,0,2            1 spinta
        FCB     0,3,0,6,0,2             2 scudo
        FCB     0,6,0,8,0,2             3 rifornimento
        FCB     0,14,-2,12,2,5          4 sparo nemico
        FCB     0,20,-3,18,3,6          5 sparo
        FCB     0,8,0,16,3,5            6 conto alla rovescia
        FCB     1,120,-8,28,2,14        7 esplosione
        FCB     0,4,1,18,1,16           8 vita extra
        FCB     1,200,-6,31,1,30        9 morte nave

SNDREQ  FCB     0
SNDCUR  FCB     0
SNDREM  FCB     0
SNDTYP  FCB     0
SNDSTP  FCB     0
SNDDLT  FCB     0
SNDAMP  FCB     0
SNDADC  FCB     0
SNDPH   FCB     0
SNDLF   FCB     1
SNDHI   FCB     0
SNDLO   FCB     0
SNDMSK  FCB     0
SNDBAS  FCB     0
        ELSE
SNDINIT RTS
SNDPLAY RTS
SNDTICK RTS
        ENDC
