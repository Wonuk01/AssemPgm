# MASM 이미지 변환기

32비트 MASM으로 작성한 어셈블리 언어 기말 프로젝트입니다. 사진을 선택하면 흑백(회색조), 색 반전, 좌우 반전 결과를 생성합니다.

## 제출 자료

- `RGBConverter/ImageConverter.asm`: 메인 어셈블리 소스
- `RGBConverter/PixelOps.inc`: 세 가지 픽셀 변환 알고리즘의 MASM 소스
- `RGBConverter/*.inc`: Windows API 선언과 입출력 등 보조 MASM 소스
- `RGBConverter/ImageConverter.exe`: 실행 가능한 Windows 프로그램
- `RGBConverter/examples/`: 시연용 예제 이미지 4장
- `ASSEMPGM_2020575068_최원욱.pdf`: 발표 자료

## 실행 방법

1. 이 저장소의 **Code → Download ZIP**으로 내려받고 압축을 모두 풉니다.
2. `RGBConverter` 폴더에서 `start-demo.cmd` 또는 `ImageConverter.exe`를 실행합니다.
3. 파일 선택창에서 예제 이미지 또는 지원하는 사진 파일을 선택합니다.
4. 자동으로 열린 비교 화면에서 원본과 세 변환 결과를 확인합니다.

실행에는 Windows가 필요합니다. Visual Studio, Irvine 라이브러리, Python, 인터넷 연결을 별도로 준비할 필요는 없습니다. 결과 비교 화면은 로컬 HTML이며, 픽셀 변환은 MASM 실행 파일에서 수행합니다.

## 구현 원리

- 흑백: `(B + G + R) / 3`의 정수 몫을 세 채널에 동일하게 저장합니다.
- 색 반전: 각 채널에 `NOT`을 적용해 `255 - 원래 값`으로 바꿉니다.
- 좌우 반전: 각 행의 양 끝 픽셀을 교환하며 가운데로 이동합니다.

입력 이미지는 Windows GDI+로 읽어 24비트 BGR 형식으로 통일합니다. 세 효과의 픽셀 계산은 `PixelOps.inc`의 MASM 코드에서 직접 수행합니다.

입력은 JPG/JPEG, PNG, BMP, GIF, TIFF를 지원하며 디코딩한 BMP 기준 64 MiB 이내를 처리합니다. 자세한 조건과 재빌드 방법은 [프로그램 설명](RGBConverter/README.md)을 참고하세요.

## 실행 결과 파일

변환 결과는 실행 시 `RGBConverter/results/` 아래의 새 폴더에 생성됩니다. 원본 사진을 덮어쓰지 않습니다. 대용량 결과 BMP와 빌드 중간 파일은 저장소에 포함하지 않습니다.
