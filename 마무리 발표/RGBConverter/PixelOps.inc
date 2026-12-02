; All image effects are implemented here in 32-bit MASM.
; Row procedure inputs: ESI = first BGR pixel, ECX = pixel count.
; Every procedure preserves the caller's registers.

.const
channelCount DWORD 3

.code
GrayRow PROC USES eax ecx edx esi
    jecxz grayDone
grayPixel:
    movzx eax, BYTE PTR [esi]       ; B
    movzx edx, BYTE PTR [esi+1]     ; G
    add eax, edx
    movzx edx, BYTE PTR [esi+2]     ; R
    add eax, edx                   ; Sum is in 0..765.
    xor edx, edx
    div channelCount              ; Integer mean: (B+G+R)/3.
    mov [esi], al
    mov [esi+1], al
    mov [esi+2], al
    add esi, 3
    loop grayPixel
grayDone:
    ret
GrayRow ENDP

NegativeRow PROC USES ecx esi
    jecxz negativeDone
negativePixel:
    not BYTE PTR [esi]             ; For a BYTE, NOT x = 255-x.
    not BYTE PTR [esi+1]
    not BYTE PTR [esi+2]
    add esi, 3
    loop negativePixel
negativeDone:
    ret
NegativeRow ENDP

MirrorRow PROC USES eax ecx esi edi
    cmp ecx, 2
    jb mirrorDone
    mov eax, ecx
    dec eax
    imul eax, eax, 3
    lea edi, [esi+eax]             ; Rightmost pixel in this row.
    shr ecx, 1                    ; Only width/2 pairs need swapping.
mirrorPair:
    mov al, [esi]
    xchg al, [edi]
    mov [esi], al
    mov al, [esi+1]
    xchg al, [edi+1]
    mov [esi+1], al
    mov al, [esi+2]
    xchg al, [edi+2]
    mov [esi+2], al
    add esi, 3
    sub edi, 3
    loop mirrorPair
mirrorDone:
    ret
MirrorRow ENDP
