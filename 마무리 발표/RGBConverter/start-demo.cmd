@echo off
setlocal
pushd "%~dp0"
title MASM Image Converter
if "%~1"=="" (
  ImageConverter.exe
) else (
  ImageConverter.exe "%~1"
)
if errorlevel 1 (
  echo.
  echo Conversion failed. Check the selected image and read README.md.
  pause
  popd
  exit /b 1
)
popd
