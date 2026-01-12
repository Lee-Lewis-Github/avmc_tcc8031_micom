@echo off
echo Target chipset is %1.

set SNOR_SIZE=4
set UTILITY_DIR=..\make_utility
set OUTPUT_DIR=output

set OUTPUT_FILE=tcc803x_snor_boot.rom

pushd %UTILITY_DIR%
	
if "%1" == "tcc803xpe" (
	echo tcc803x_snor_boot.rom is not generated automatically.
) else (	
	call tcc803x-snor-mkimage-tools-cs.exe -c mkimage.cs.ghc.cfg -o ..\ghc\%OUTPUT_DIR%\%OUTPUT_FILE%
)

popd