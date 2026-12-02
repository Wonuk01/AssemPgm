# MASM 이미지 변환기

JPG·PNG 등 일반 사진을 선택하면 **흑백·색 반전·좌우 반전** 결과를 생성하는 32비트 MASM 기말 프로젝트입니다. 별도로 BMP로 저장하거나 파일명을 바꿀 필요가 없습니다.

## 실행 방법

1. `RGBConverter-SchoolDemo.zip`을 학교 Windows PC로 옮겨 **압축을 모두 풉니다**.
2. `RGBConverter` 폴더에서 **`start-demo.cmd` 또는 `ImageConverter.exe`를 더블클릭**합니다.
3. 파일 선택창에서 예제나 원하는 사진을 고릅니다.
4. 세 가지 효과가 자동으로 계산되고 결과 비교 화면이 기본 브라우저에서 열립니다.

사진 한 장을 **`ImageConverter.exe` 위로 끌어 놓아도** 같은 작업을 수행합니다. 다른 폴더의 사진과 한글·공백 파일명을 지원합니다. 여러 사진은 한 장씩 실행합니다. 선택을 취소하면 변환 없이 종료합니다.

실행에는 Visual Studio·Irvine·Python·인터넷 연결이 필요 없습니다. Windows 기본 기능을 사용합니다. 학교의 실행 권한은 별개이므로 발표 전에 해당 PC에서 한 번 실행해 보세요.

## 포함된 예제 4장

사용자가 제공한 JPG를 해상도나 내용을 바꾸지 않고 복사했습니다. 모두 **3840×2160**입니다.

| 예제 파일 | 내용 | 제공된 원본 파일명 |
| --- | --- | --- |
| `examples/01-coast.jpg` | 해안 | `133858752201195242.jpg` |
| `examples/02-lake.jpg` | 호수 | `133872542696296415.jpg` |
| `examples/03-cliffs.jpg` | 절벽 | `133792285282891681.jpg` |
| `examples/04-delta.jpg` | 하구 | `133865960467895945.jpg` |

프로그램의 파일 선택창은 기본적으로 `examples` 폴더를 보여 줍니다. 본인의 다른 사진을 찾아 선택해도 됩니다. `실행결과.png`는 이 네 장을 실제 실행 파일로 변환한 결과를 축소해 모은 그림입니다.

## 지원 형식과 처리 범위

- 입력: **JPG/JPEG, PNG, BMP, GIF, TIFF**. Windows 기본 GDI+ 디코더를 사용합니다.
- GIF와 다중 페이지 TIFF는 첫 프레임·페이지를 처리합니다.
- 투명 영역은 흰색 배경에 합성합니다. JPEG EXIF 방향 정보도 보정합니다.
- 픽셀 처리는 8비트 B·G·R, 총 24비트 색상으로 통일하고 원본 해상도를 유지합니다.
- 디코딩한 24비트 BMP 기준 **64 MiB 이하**를 처리합니다. 압축 JPG 파일 크기 기준이 아닙니다.
- 모든 이미지 형식의 지원을 보장하지는 않습니다. WebP·HEIC·AVIF·SVG 등은 이 버전의 지원 대상이 아니며, 지원하지 않거나 손상된 파일은 오류로 종료합니다.

## 세 가지 MASM 알고리즘

| 기능 | 직접 수행하는 계산 |
| --- | --- |
| 흑백 — 회색조 | `floor((B + G + R) / 3)`을 세 채널에 동일하게 저장 |
| 색 반전 — 네거티브 | 각 색상 바이트에 `NOT`을 적용해 `255 - 기존값`으로 변환 |
| 좌우 반전 — 거울 효과 | 행마다 양 끝의 픽셀을 `XCHG`로 교환하며 가운데로 이동 |

흑백은 검정과 흰색 두 단계의 이진화가 아닌 회색조입니다. 세 효과는 항상 동일한 원본의 복사본에 적용해 결과가 누적되지 않습니다.

Windows GDI+는 **파일 디코딩·색 형식 정규화·투명도 합성·원본 방향 보정**을 담당합니다. 발표할 세 가지 효과는 **`PixelOps.inc`의 MASM 코드가 픽셀을 직접 읽고 써서 계산**합니다. HTML은 저장된 BMP를 보여 주기만 합니다.

## 결과 저장과 원본 보존

실행할 때마다 `results/rgbXXXX.tmp/` 형태의 **새 폴더**를 만들고 다음 파일을 저장합니다. `.tmp`로 끝나는 이름이지만 폴더입니다.

- `original.bmp`: 디코딩·방향 보정한 표시용 원본
- `gray.bmp`: 흑백
- `negative.bmp`: 색 반전
- `mirror.bmp`: 좌우 반전
- `compare.html`: 이 실행의 네 이미지를 비교하는 화면

입력한 JPG·PNG 등 원본 파일과 이전 실행 결과를 덮어쓰지 않습니다. 이전 결과 이미지를 다시 입력으로 선택해도 새 폴더에 저장합니다. 결과 BMP는 압축된 JPG보다 파일 크기가 큽니다.

브라우저가 자동으로 열리지 않으면 콘솔에 표시된 결과 폴더의 `compare.html`을 직접 엽니다. BMP를 Windows 이미지 뷰어로 각각 열어 비교해도 됩니다. 프로그램 폴더에는 결과를 저장할 쓰기 권한이 필요합니다.

## 소스 구성

| 파일 | 역할 |
| --- | --- |
| `ImageConverter.asm` | 시작점, 버퍼 복사와 행 순회, 세 효과 호출, 결과 저장 |
| `PixelOps.inc` | **발표 핵심**: `GrayRow`, `NegativeRow`, `MirrorRow` |
| `ImageIO.inc` | Windows GDI+ 파일 디코딩과 24비트 BGR 버퍼 생성 |
| `Input.inc` | Unicode 경로, 끌어놓기 인자, Windows 파일 선택창 |
| `WinApi.inc` | Windows 함수·구조체 선언 |
| `Console.inc` | 콘솔 문자열 출력 |
| `build.ps1` | Microsoft MASM과 링커로 재빌드 |
| `verify.py` | 개발용 실행 파일 검사 |

`.inc`는 `INCLUDE`로 함께 어셈블하는 소스이므로 **모든 `.inc`를 `.asm`과 함께 제출**합니다. 문법과 실행 모델은 32비트 MASM이며, 학교에서 쓰던 Irvine32는 별도로 설치하지 않아도 되도록 구성했습니다.

## 빌드·테스트 — 개발할 때만 필요

재빌드는 Visual Studio의 **C++를 사용한 데스크톱 개발** 구성 요소가 필요합니다. 프로젝트 폴더의 PowerShell에서 실행합니다.

```powershell
.\build.ps1
```

Windows 기본 DLL용 가져오기 라이브러리를 Microsoft `lib.exe`로 만들고, `ml.exe`와 링커로 실행 파일을 생성합니다. 외부 이미지 DLL을 다운로드하거나 배포하지 않습니다.

개발용 검사는 Python 3와 Pillow가 설치된 환경에서 실행합니다. 이 도구들은 배포 실행 파일의 실행에 필요하지 않습니다.

```powershell
python verify.py
```

터미널에서 브라우저를 열지 않고 변환만 수행할 수도 있습니다.

```powershell
.\ImageConverter.exe 'C:\사진\나의 사진.png' --no-open
```

## 검증 결과 — 2026-12-02

- 실제 MASM 실행 파일의 **39개 시나리오**가 통과했습니다.
- 제공 사진 4장 모두 원본 해상도에서 세 효과의 전체 픽셀을 기준 결과와 비교했습니다.
- JPG·PNG·BMP·GIF·TIFF, 한글·공백 경로, 상대 경로, EXIF 방향 8가지, 투명도와 여러 BMP 색 깊이를 검사했습니다.
- 이미지 파일 보존, 새 결과 폴더 생성, 이전 결과를 입력한 경우의 보존, 픽셀 헤더와 행 패딩을 검사했습니다.
- 손상·누락 파일, 디코딩 크기 제한, 결과 경로 저장 실패를 검사했습니다.
- 파일 선택창에서 예제를 고르고 결과 브라우저 창이 열리는 흐름을 실제 조작했습니다.
- 실제 학교 PC 환경은 아직 확인하지 않았습니다.

## 과제 발표·GitHub 제출

개발 목적과 기능은 이 문서 앞부분, 주요 명령어·알고리즘은 `코드이해와질문.md`, 약 4분 발표 구성은 `발표대본.md`에 정리했습니다. 기능 시연 후 `PixelOps.inc`의 세 함수를 자신의 말로 설명할 수 있도록 준비하세요.

GitHub에는 프로그램 폴더의 **`.asm`, 모든 `.inc`, `ImageConverter.exe`, `start-demo.cmd`, `compare.html`, `examples/`와 문서·빌드·테스트 파일**을 올립니다. `results/`와 `build/`는 중간·생성 산출물이므로 제외해도 됩니다. ZIP은 학교로 옮기는 전달용입니다.

참고: Microsoft [GDI+ Bitmap Functions](https://learn.microsoft.com/en-us/windows/win32/gdiplus/-gdiplus-bitmap-flat), [LockBits](https://learn.microsoft.com/en-us/windows/win32/api/gdiplusheaders/nf-gdiplusheaders-bitmap-lockbits), [RGBTRIPLE](https://learn.microsoft.com/en-us/windows/win32/api/wingdi/ns-wingdi-rgbtriple).
