; MASM image converter: native decoding + three hand-written pixel algorithms.
.386
.model flat, stdcall
.stack 4096
INCLUDE WinApi.inc

.data
sourceBuffer DWORD 0
workBuffer DWORD 0
fileSize DWORD 0
pixelOffset DWORD 54
imageWidth DWORD 0
imageRows DWORD 0
rowStride DWORD 0
openBrowser DWORD 1
resultsRoot BYTE 'results',0
folderPrefix BYTE 'rgb',0
folderPath BYTE 260 DUP(0)
outputPath BYTE 512 DUP(0)
pathSlash BYTE '\',0
originalName BYTE 'original.bmp',0
grayName BYTE 'gray.bmp',0
negativeName BYTE 'negative.bmp',0
mirrorName BYTE 'mirror.bmp',0
compareName BYTE 'compare.html',0
titleText BYTE 13,10,'=== MASM Image Converter ===',13,10
          BYTE 'Select or drag in JPG / PNG / BMP / GIF / TIFF.',13,10
          BYTE 'All three effects are computed by MASM pixel loops.',13,10,0
windowTitle BYTE 'MASM Image Converter',0
loadingText BYTE 'Loading image and decoding to 24-bit BGR...',13,10,0
loadedText BYTE 'Decoded. Applying grayscale, negative, and mirror...',13,10,0
loadError BYTE 'ERROR: Cannot load image. Unsupported, damaged, too large, or unavailable.',13,10
          BYTE 'Supported: JPG/JPEG, PNG, BMP, GIF, TIFF. Decoded BMP limit: 64 MiB.',13,10,0
argumentError BYTE 'ERROR: Usage: ImageConverter.exe [image-path [--no-open]]',13,10,0
directoryError BYTE 'ERROR: Cannot use the program directory.',13,10,0
saveError BYTE 'ERROR: Cannot create or save results. Check write permission.',13,10,0
memoryError BYTE 'ERROR: Cannot allocate image memory.',13,10,0
galleryError BYTE 'ERROR: compare.html is missing or could not be copied. BMP results were saved.',13,10,0
cancelText BYTE 'Cancelled. No input image was changed.',13,10,0
savedText BYTE 'Saved: ',0
resultText BYTE 'RESULT: ',0
doneText BYTE 'All three effects saved. Original input preserved.',13,10,0
browserError BYTE 'Could not open the browser. Open compare.html in the result folder manually.',13,10,0
newlineText BYTE 13,10,0

INCLUDE Console.inc
INCLUDE PixelOps.inc
INCLUDE Input.inc
INCLUDE ImageIO.inc

.code
; Every effect starts from the decoded original, never the previous effect.
ApplyEffect PROC USES ecx esi edi, effect:DWORD
    cld
    mov esi, sourceBuffer
    mov edi, workBuffer
    mov ecx, fileSize
    rep movsb
    mov esi, workBuffer
    add esi, pixelOffset
    mov edi, imageRows
effectRow:
    mov ecx, imageWidth
    cmp effect, 1
    je grayEffect
    cmp effect, 2
    je negativeEffect
    call MirrorRow
    jmp rowFinished
grayEffect:
    call GrayRow
    jmp rowFinished
negativeEffect:
    call NegativeRow
rowFinished:
    add esi, rowStride
    dec edi
    jnz effectRow
    ret
ApplyEffect ENDP

; Native unique-name allocation prevents overwriting old results or input.
CreateResultFolder PROC
    INVOKE CreateDirectoryA, ADDR resultsRoot, 0
    INVOKE GetTempFileNameA, ADDR resultsRoot, ADDR folderPrefix, 0, ADDR folderPath
    test eax, eax
    jz folderFailed
    ; GetTempFileName creates a placeholder; replace only that file with a folder.
    INVOKE DeleteFileA, ADDR folderPath
    test eax, eax
    jz folderFailed
    INVOKE CreateDirectoryA, ADDR folderPath, 0
    ret
folderFailed:
    xor eax, eax
    ret
CreateResultFolder ENDP

MakeOutputPath PROC, leafName:DWORD
    INVOKE lstrcpyA, ADDR outputPath, ADDR folderPath
    INVOKE lstrcatA, ADDR outputPath, ADDR pathSlash
    INVOKE lstrcatA, ADDR outputPath, leafName
    ret
MakeOutputPath ENDP

SaveBuffer PROC, bufferPtr:DWORD, leafName:DWORD
    LOCAL outputHandle:DWORD, bytesWritten:DWORD, success:DWORD
    mov success, 0
    INVOKE MakeOutputPath, leafName
    ; CREATE_NEW: never replace any existing file, even inside a result folder.
    INVOKE CreateFileA, ADDR outputPath, 40000000h, 0, 0, 1, 80h, 0
    cmp eax, -1
    je saveFinished
    mov outputHandle, eax
    INVOKE WriteFile, outputHandle, bufferPtr, fileSize, ADDR bytesWritten, 0
    test eax, eax
    jz closeOutput
    mov eax, bytesWritten
    cmp eax, fileSize
    jne closeOutput
    mov success, 1
closeOutput:
    INVOKE CloseHandle, outputHandle
    test eax, eax
    jnz saveFinished
    mov success, 0
saveFinished:
    mov eax, success
    ret
SaveBuffer ENDP

ConvertAndSave PROC USES edx, effect:DWORD
    LOCAL outputName:DWORD
    INVOKE ApplyEffect, effect
    mov outputName, OFFSET grayName
    cmp effect, 1
    je nameSelected
    mov outputName, OFFSET negativeName
    cmp effect, 2
    je nameSelected
    mov outputName, OFFSET mirrorName
nameSelected:
    INVOKE SaveBuffer, workBuffer, outputName
    test eax, eax
    jz conversionDone
    mov edx, OFFSET savedText
    call Print
    mov edx, outputName
    call Print
    mov edx, OFFSET newlineText
    call Print
conversionDone:
    ret
ConvertAndSave ENDP

Cleanup PROC
    call ReleaseDecoder
    cmp sourceBuffer, 0
    je sourceAlreadyFreed
    INVOKE VirtualFree, sourceBuffer, 0, 8000h
    mov sourceBuffer, 0
sourceAlreadyFreed:
    cmp workBuffer, 0
    je workAlreadyFreed
    INVOKE VirtualFree, workBuffer, 0, 8000h
    mov workBuffer, 0
workAlreadyFreed:
    ret
Cleanup ENDP

main PROC
    mov edx, OFFSET titleText
    call Print
    call GetInputArgument
    mov ebx, eax
    cmp ebx, -1
    je badArguments
    call SetAppDirectory
    test eax, eax
    jz badDirectory
    cmp ebx, 1
    je haveImagePath
    call ChooseImage
    test eax, eax
    jz cancelled
haveImagePath:
    mov edx, OFFSET loadingText
    call Print
    call LoadImage
    test eax, eax
    jz cannotLoad
    INVOKE VirtualAlloc, 0, fileSize, 3000h, 4
    test eax, eax
    jz noMemory
    mov workBuffer, eax
    call CreateResultFolder
    test eax, eax
    jz cannotSave
    INVOKE SaveBuffer, sourceBuffer, ADDR originalName
    test eax, eax
    jz cannotSave
    mov edx, OFFSET loadedText
    call Print
    INVOKE ConvertAndSave, 1
    test eax, eax
    jz cannotSave
    INVOKE ConvertAndSave, 2
    test eax, eax
    jz cannotSave
    INVOKE ConvertAndSave, 3
    test eax, eax
    jz cannotSave
    INVOKE MakeOutputPath, ADDR compareName
    INVOKE CopyFileA, ADDR compareName, ADDR outputPath, 1
    test eax, eax
    jz cannotCopyGallery
    mov edx, OFFSET resultText
    call Print
    mov edx, OFFSET folderPath
    call Print
    mov edx, OFFSET newlineText
    call Print
    mov edx, OFFSET doneText
    call Print
    cmp openBrowser, 0
    je successExit
    INVOKE ShellExecuteA, 0, 0, ADDR outputPath, 0, 0, 1
    cmp eax, 32
    ja successExit
    mov edx, OFFSET browserError
    call Print
successExit:
    call Cleanup
    INVOKE ExitProcess, 0
badArguments:
    mov edx, OFFSET argumentError
    jmp errorExit
badDirectory:
    mov edx, OFFSET directoryError
    jmp errorExit
cannotLoad:
    mov edx, OFFSET loadError
    jmp errorExit
noMemory:
    mov edx, OFFSET memoryError
    jmp errorExit
cannotSave:
    mov edx, OFFSET saveError
    jmp errorExit
cannotCopyGallery:
    mov edx, OFFSET galleryError
errorExit:
    call Print
    cmp openBrowser, 0
    je quietError
    INVOKE MessageBoxA, 0, edx, ADDR windowTitle, 10h
quietError:
    call Cleanup
    INVOKE ExitProcess, 1
cancelled:
    mov edx, OFFSET cancelText
    call Print
    INVOKE ExitProcess, 0
main ENDP
END main
