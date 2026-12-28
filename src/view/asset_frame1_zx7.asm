; sp.py asset: src/view/frame1.zx7
; symbol: frame1_zx7
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove frame1_zx7 view
; frame1_zx7 is the first byte of src/view/frame1.zx7. No length is stored after the data.

SECTION BANK_17

PUBLIC _frame1_zx7

_frame1_zx7:
    BINARY "frame1.zx7"
