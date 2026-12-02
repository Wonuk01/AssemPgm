; x86 stdcall declarations for Windows' built-in DLLs.
ExitProcess PROTO, exitCode:DWORD
GetStdHandle PROTO, kind:DWORD
WriteFile PROTO, fileHandle:DWORD, buffer:DWORD, byteCount:DWORD, bytesWritten:DWORD, overlapped:DWORD
CreateFileA PROTO, fileName:DWORD, accessMode:DWORD, shareMode:DWORD, security:DWORD, creation:DWORD, attributes:DWORD, template:DWORD
CloseHandle PROTO, objectHandle:DWORD
VirtualAlloc PROTO, address:DWORD, byteCount:DWORD, allocationType:DWORD, protection:DWORD
VirtualFree PROTO, address:DWORD, byteCount:DWORD, freeType:DWORD
GetCommandLineW PROTO
GetFullPathNameW PROTO, namePtr:DWORD, capacity:DWORD, outputPtr:DWORD, filePart:DWORD
GetModuleFileNameW PROTO, module:DWORD, namePtr:DWORD, capacity:DWORD
SetCurrentDirectoryW PROTO, directory:DWORD
LocalFree PROTO, block:DWORD
lstrcmpW PROTO, left:DWORD, right:DWORD
lstrcpyA PROTO, destination:DWORD, source:DWORD
lstrcatA PROTO, destination:DWORD, source:DWORD
CreateDirectoryA PROTO, directory:DWORD, security:DWORD
GetTempFileNameA PROTO, directory:DWORD, prefix:DWORD, unique:DWORD, outputPtr:DWORD
DeleteFileA PROTO, filename:DWORD
CopyFileA PROTO, source:DWORD, destination:DWORD, failIfExists:DWORD
CommandLineToArgvW PROTO, command:DWORD, countPtr:DWORD
ShellExecuteA PROTO, owner:DWORD, operation:DWORD, filename:DWORD, parameters:DWORD, directory:DWORD, show:DWORD
GetOpenFileNameW PROTO, dialogPtr:DWORD
MessageBoxA PROTO, owner:DWORD, message:DWORD, caption:DWORD, flags:DWORD
GdiplusStartup PROTO, tokenPtr:DWORD, inputPtr:DWORD, outputPtr:DWORD
GdiplusShutdown PROTO, token:DWORD
GdipCreateBitmapFromFile PROTO, filename:DWORD, bitmapPtr:DWORD
GdipGetImageWidth PROTO, image:DWORD, widthPtr:DWORD
GdipGetImageHeight PROTO, image:DWORD, heightPtr:DWORD
GdipCreateBitmapFromScan0 PROTO, imageWidth:DWORD, imageHeight:DWORD, stride:DWORD, format:DWORD, pixels:DWORD, bitmapPtr:DWORD
GdipGetImageGraphicsContext PROTO, image:DWORD, graphicsPtr:DWORD
GdipGraphicsClear PROTO, graphics:DWORD, color:DWORD
GdipDrawImageRectI PROTO, graphics:DWORD, image:DWORD, x:DWORD, y:DWORD, imageWidth:DWORD, imageHeight:DWORD
GdipBitmapLockBits PROTO, image:DWORD, rectangle:DWORD, flags:DWORD, format:DWORD, dataPtr:DWORD
GdipBitmapUnlockBits PROTO, image:DWORD, dataPtr:DWORD
GdipDeleteGraphics PROTO, graphics:DWORD
GdipDisposeImage PROTO, image:DWORD
GdipGetPropertyItemSize PROTO, image:DWORD, propertyId:DWORD, sizePtr:DWORD
GdipGetPropertyItem PROTO, image:DWORD, propertyId:DWORD, byteCount:DWORD, propertyPtr:DWORD
GdipImageRotateFlip PROTO, image:DWORD, transform:DWORD
GdipImageGetFrameDimensionsCount PROTO, image:DWORD, countPtr:DWORD
GdipImageGetFrameDimensionsList PROTO, image:DWORD, dimensionsPtr:DWORD, count:DWORD
GdipImageSelectActiveFrame PROTO, image:DWORD, dimensionPtr:DWORD, frameIndex:DWORD

; Classic x86 OPENFILENAMEW layout (88 bytes), supported by Windows 10/11.
OPEN_FILE STRUCT
    structSize DWORD 0
    owner DWORD 0
    instance DWORD 0
    filterPtr DWORD 0
    customFilter DWORD 0
    maxCustom DWORD 0
    filterIndex DWORD 0
    filePtr DWORD 0
    maxFile DWORD 0
    fileTitle DWORD 0
    maxTitle DWORD 0
    initialDir DWORD 0
    titlePtr DWORD 0
    flags DWORD 0
    fileOffset WORD 0
    extensionOffset WORD 0
    defaultExtension DWORD 0
    customData DWORD 0
    hookPtr DWORD 0
    templatePtr DWORD 0
    reservedPtr DWORD 0
    reservedValue DWORD 0
    flagsEx DWORD 0
OPEN_FILE ENDS

LOCKED_BITMAP STRUCT
    pixelWidth DWORD 0
    pixelHeight DWORD 0
    stride SDWORD 0
    format DWORD 0
    scan0 DWORD 0
    reserved DWORD 0
LOCKED_BITMAP ENDS
