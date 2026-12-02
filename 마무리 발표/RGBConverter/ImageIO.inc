; GDI+ only decodes files, handles EXIF orientation, and flattens transparency.
; It does NOT implement the grayscale, negative, or horizontal mirror effects.
.data
gdiInput DWORD 1,0,0,0
gdiToken DWORD 0
decodedImage DWORD 0
rgbImage DWORD 0
graphics DWORD 0
bitsLocked DWORD 0
lockedBits LOCKED_BITMAP <>
lockRectangle DWORD 0,0,0,0
propertySize DWORD 0
orientationData BYTE 64 DUP(0)
orientationType DWORD 0
dimensionCount DWORD 0
frameDimensions BYTE 128 DUP(0)
; EXIF orientation 1..8 -> GDI+ RotateFlipType.
orientationMap DWORD 0,4,2,6,5,1,7,3

.code
ReleaseDecoder PROC
    cmp bitsLocked, 0
    je noLockedBits
    INVOKE GdipBitmapUnlockBits, rgbImage, ADDR lockedBits
    mov bitsLocked, 0
noLockedBits:
    cmp graphics, 0
    je noGraphics
    INVOKE GdipDeleteGraphics, graphics
    mov graphics, 0
noGraphics:
    cmp rgbImage, 0
    je noRgbImage
    INVOKE GdipDisposeImage, rgbImage
    mov rgbImage, 0
noRgbImage:
    cmp decodedImage, 0
    je noDecodedImage
    INVOKE GdipDisposeImage, decodedImage
    mov decodedImage, 0
noDecodedImage:
    cmp gdiToken, 0
    je noGdiToken
    INVOKE GdiplusShutdown, gdiToken
    mov gdiToken, 0
noGdiToken:
    ret
ReleaseDecoder ENDP

; Camera JPEGs can store a rotation in EXIF instead of rotating stored pixels.
SelectFirstFrame PROC USES eax
    INVOKE GdipImageGetFrameDimensionsCount, decodedImage, ADDR dimensionCount
    test eax, eax
    jnz frameDone
    cmp dimensionCount, 1
    jb frameDone
    cmp dimensionCount, 8
    ja frameDone
    INVOKE GdipImageGetFrameDimensionsList, decodedImage, ADDR frameDimensions, dimensionCount
    test eax, eax
    jnz frameDone
    INVOKE GdipImageSelectActiveFrame, decodedImage, ADDR frameDimensions, 0
frameDone:
    ret
SelectFirstFrame ENDP

OrientImage PROC USES eax ecx edx esi
    mov orientationType, 0
    INVOKE GdipGetPropertyItemSize, decodedImage, 112h, ADDR propertySize
    test eax, eax
    jnz orientationDone
    cmp propertySize, 18
    jb orientationDone
    cmp propertySize, SIZEOF orientationData
    ja orientationDone
    INVOKE GdipGetPropertyItem, decodedImage, 112h, propertySize, ADDR orientationData
    test eax, eax
    jnz orientationDone
    cmp DWORD PTR orientationData[4], 2
    jb orientationDone
    cmp WORD PTR orientationData[8], 3
    jne orientationDone
    mov esi, DWORD PTR orientationData[12]
    lea eax, orientationData[16]
    cmp esi, eax
    jb orientationDone
    lea eax, orientationData
    add eax, propertySize
    sub eax, 2
    cmp esi, eax
    ja orientationDone
    movzx ecx, WORD PTR [esi]
    dec ecx
    cmp ecx, 7
    ja orientationDone
    mov eax, orientationMap[ecx*4]
    mov orientationType, eax
orientationDone:
    ; Some decoders move the active frame while reading metadata.
    call SelectFirstFrame
    cmp orientationType, 0
    je noOrientationTransform
    INVOKE GdipImageRotateFlip, decodedImage, orientationType
noOrientationTransform:
    ret
OrientImage ENDP

; Build a canonical, top-down, 24-bit BMP in sourceBuffer.
; EAX = 1 on success, 0 on unsupported/corrupt/oversized/unavailable input.
LoadImage PROC USES ebx ecx edx esi edi
    INVOKE GdiplusStartup, ADDR gdiToken, ADDR gdiInput, 0
    test eax, eax
    jnz decodeFailed
    INVOKE GdipCreateBitmapFromFile, ADDR inputPath, ADDR decodedImage
    test eax, eax
    jnz decodeFailed
    call OrientImage
    INVOKE GdipGetImageWidth, decodedImage, ADDR imageWidth
    test eax, eax
    jnz decodeFailed
    INVOKE GdipGetImageHeight, decodedImage, ADDR imageRows
    test eax, eax
    jnz decodeFailed
    mov eax, imageWidth
    test eax, eax
    jle decodeFailed
    cmp imageRows, 0
    jle decodeFailed
    mov ecx, 3
    mul ecx
    test edx, edx
    jnz decodeFailed
    add eax, 3
    jc decodeFailed
    and eax, 0FFFFFFFCh
    mov rowStride, eax
    mul imageRows
    test edx, edx
    jnz decodeFailed
    add eax, 54
    jc decodeFailed
    ; ponytail: two whole BMP buffers, at most 64 MiB each; stream for larger images.
    cmp eax, 4000000h
    ja decodeFailed
    mov fileSize, eax
    INVOKE VirtualAlloc, 0, fileSize, 3000h, 4
    test eax, eax
    jz decodeFailed
    mov sourceBuffer, eax

    ; Draw at original size on opaque white to handle transparent PNG/GIF.
    INVOKE GdipCreateBitmapFromScan0, imageWidth, imageRows, 0, 21808h, 0, ADDR rgbImage
    test eax, eax
    jnz decodeFailed
    INVOKE GdipGetImageGraphicsContext, rgbImage, ADDR graphics
    test eax, eax
    jnz decodeFailed
    INVOKE GdipGraphicsClear, graphics, 0FFFFFFFFh
    test eax, eax
    jnz decodeFailed
    INVOKE GdipDrawImageRectI, graphics, decodedImage, 0, 0, imageWidth, imageRows
    test eax, eax
    jnz decodeFailed
    INVOKE GdipDeleteGraphics, graphics
    mov graphics, 0
    mov eax, imageWidth
    mov lockRectangle[8], eax
    mov eax, imageRows
    mov lockRectangle[12], eax
    INVOKE GdipBitmapLockBits, rgbImage, ADDR lockRectangle, 1, 21808h, ADDR lockedBits
    test eax, eax
    jnz decodeFailed
    mov bitsLocked, 1

    ; VirtualAlloc zeroes the header, padding and reserved fields.
    mov edi, sourceBuffer
    mov WORD PTR [edi], 4D42h
    mov eax, fileSize
    mov [edi+2], eax
    mov DWORD PTR [edi+10], 54
    mov DWORD PTR [edi+14], 40
    mov eax, imageWidth
    mov [edi+18], eax
    mov eax, imageRows
    neg eax                         ; Negative height means top-down BMP.
    mov [edi+22], eax
    mov WORD PTR [edi+26], 1
    mov WORD PTR [edi+28], 24
    mov eax, fileSize
    sub eax, 54
    mov [edi+34], eax
    mov DWORD PTR [edi+38], 2835
    mov DWORD PTR [edi+42], 2835
    add edi, 54
    mov esi, lockedBits.scan0
    mov ebx, imageRows
    cld
copyDecodedRow:
    push esi
    mov ecx, imageWidth
    imul ecx, ecx, 3
    mov edx, rowStride
    sub edx, ecx
    rep movsb
    add edi, edx                    ; Preserve canonical zero padding.
    pop esi
    add esi, lockedBits.stride      ; Respect the decoder's signed stride.
    dec ebx
    jnz copyDecodedRow
    call ReleaseDecoder
    mov eax, 1
    ret
decodeFailed:
    call ReleaseDecoder
    xor eax, eax
    ret
LoadImage ENDP
