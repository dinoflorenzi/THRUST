*=====================================================================
* THRUST - BANCO 5: dati dei livelli (usa il tuo thrust_levels.inc)
* lwasm --decb --6809 -o thrust_b5.bin thrust_m5_b5.asm
*=====================================================================
        ORG     $6000
        FCC     "T5"
        FCB     NLEVELS,0
        FDB     LEVTAB,LEVGRAV,LEVPOD,LEVOBJ,LEVRST

        INCLUDE "thrust_levels.inc"
B5END
        IFGT    B5END-$A000
        ERROR   "il banco 5 supera 16 KB"
        ENDC
        END
