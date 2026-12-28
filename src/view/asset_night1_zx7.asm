; sp.py asset: src/view/night1.zx7
; symbol: night1_zx7
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove night1_zx7 view
; night1_zx7 is the first byte of src/view/night1.zx7. No length is stored after the data.

SECTION BANK_17

PUBLIC _night1_zx7

_night1_zx7:
    BINARY "night1.zx7"
