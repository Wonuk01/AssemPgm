; Unicode command-line paths, drag-and-drop, and the native file picker.
.data
noOpenFlag WORD 45,45,110,111,45,111,112,101,110,0
dialogTitle WORD 83,101,108,101,99,116,32,97,110,32,105,109,97,103,101,32,45,32,77,65,83,77,32,73,109,97,103,101,32,67,111,110,118,101,114,116,101,114,0
exampleDirectory WORD 101,120,97,109,112,108,101,115,0
imageFilter WORD 73,109,97,103,101,115,32,40,74,80,71,32,80,78,71,32,66,77,80,32
            WORD 71,73,70,32,84,73,70,70,41,0,42,46,106,112,103,59,42,46,106,112
            WORD 101,103,59,42,46,112,110,103,59,42,46,98,109,112,59,42,46,103,105,102
            WORD 59,42,46,116,105,102,59,42,46,116,105,102,102,0,65,108,108,32,102,105
            WORD 108,101,115,0,42,46,42,0,0
openDialog OPEN_FILE <>
argumentList DWORD 0
argumentCount DWORD 0
.data?
inputPath WORD 32768 DUP(?)
appPath WORD 32768 DUP(?)

.code
; Resolve arguments BEFORE switching to the executable's directory.
; EAX: 1 = supplied path, 0 = show picker, -1 = bad arguments/path.
GetInputArgument PROC USES esi edx
    LOCAL result:DWORD
    mov result, -1
    INVOKE GetCommandLineW
    mov esi, eax
    INVOKE CommandLineToArgvW, esi, ADDR argumentCount
    test eax, eax
    jz argumentFinished
    mov argumentList, eax
    mov esi, eax
    cmp argumentCount, 1
    je noArgument
    cmp argumentCount, 3
    ja freeArguments
    jb resolveArgument
    mov edx, [esi+8]
    INVOKE lstrcmpW, edx, ADDR noOpenFlag
    test eax, eax
    jnz freeArguments
    mov openBrowser, 0
resolveArgument:
    mov edx, [esi+4]
    INVOKE GetFullPathNameW, edx, 32768, ADDR inputPath, 0
    test eax, eax
    jz freeArguments
    cmp eax, 32768
    jae freeArguments
    mov result, 1
    jmp freeArguments
noArgument:
    mov result, 0
freeArguments:
    INVOKE LocalFree, argumentList
    mov argumentList, 0
argumentFinished:
    mov eax, result
    ret
GetInputArgument ENDP

; Keep all output files beside the executable even when dragged onto it.
SetAppDirectory PROC USES ecx
    INVOKE GetModuleFileNameW, 0, ADDR appPath, 32768
    test eax, eax
    jz directoryFailed
    cmp eax, 32768
    jae directoryFailed
    mov ecx, eax
findDirectorySlash:
    dec ecx
    js directoryFailed
    cmp WORD PTR appPath[ecx*2], 92
    jne findDirectorySlash
    mov WORD PTR appPath[ecx*2], 0
    INVOKE SetCurrentDirectoryW, ADDR appPath
    ret
directoryFailed:
    xor eax, eax
    ret
SetAppDirectory ENDP

ChooseImage PROC
    mov inputPath, 0
    mov openDialog.structSize, SIZEOF OPEN_FILE
    mov openDialog.filterPtr, OFFSET imageFilter
    mov openDialog.filterIndex, 1
    mov openDialog.filePtr, OFFSET inputPath
    mov openDialog.maxFile, 32768
    mov openDialog.initialDir, OFFSET exampleDirectory
    mov openDialog.titlePtr, OFFSET dialogTitle
    mov openDialog.flags, 88180Ch
    INVOKE GetOpenFileNameW, ADDR openDialog
    ret
ChooseImage ENDP
