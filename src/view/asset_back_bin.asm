; sp.py asset: src/view/back.bin
; symbol: back_bin
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove back_bin view
; back_bin is the first byte of src/view/back.bin. No length is stored after the data.

SECTION BANK_17

PUBLIC _back_bin

_back_bin:
    BINARY "back.bin"
