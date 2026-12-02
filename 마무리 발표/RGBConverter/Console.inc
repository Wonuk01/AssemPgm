; Minimal text I/O. Image processing is not delegated to any library.
.code
Print PROC USES eax ecx edx edi
    LOCAL written:DWORD, outputHandle:DWORD
    mov edi, edx
    xor ecx, ecx
countText:
    cmp BYTE PTR [edi+ecx], 0
    je printText
    inc ecx
    jmp countText
printText:
    push ecx
    INVOKE GetStdHandle, -11
    mov outputHandle, eax
    pop ecx
    INVOKE WriteFile, outputHandle, edi, ecx, ADDR written, 0
    ret
Print ENDP


