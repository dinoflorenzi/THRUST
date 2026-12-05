*---------------------------------------------------------------------
* IRQ: routine di Dino con il suo RTI, piu' il test di JOYBUSY.
* Le EQU qui sotto sono mie: confrontarle con quelle del tuo sorgente.
*---------------------------------------------------------------------
IRQVEC  EQU     $2061
PIA_PRA EQU     $A7CC           [DA VERIFICARE]
PIA_PRB EQU     $A7CD           [DA VERIFICARE]
PIA_CRA EQU     $A7CE           [DA VERIFICARE]
PIA_CRB EQU     $A7CF           [DA VERIFICARE]

INSTALLIRQ	PSHS	CC
		ORCC	#$50
		LDX	IRQVEC
		CMPX	#IRQHOOK
		BEQ	II_X
		STX	>OLDIRQ
		LDX	#IRQHOOK
		STX	IRQVEC
II_X		PULS	CC,PC

IRQHOOK		PSHS	CC,A
		LDA	>PIA_CRA
		ORA	>PIA_CRB
		ANDA	#$C0
		BEQ	IH_NORM
		LDA	>PIA_PRA
		LDA	>PIA_PRB
		INC	>SPUR
		PULS	CC,A
		RTI
IH_NORM		TST	>JOYBUSY	; IRQ nata da una lettura joystick?
		BNE	IH_END		; si': non e' un quadro
		INC	>TICK
IH_END		PULS	CC,A
		RTI

OLDIRQ  FDB     0
TICK    FCB     0
SPUR    FCB     0
JOYBUSY	FCB	0
