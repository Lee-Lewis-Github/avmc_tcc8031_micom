#/bin/sh
SNOR_SIZE=4
UTILITY_DIR=../make_utility
OUTPUT_DIR=output
OUTPUT_FILE=tcc803x_snor_boot.rom

pushd $UTILITY_DIR

chmod 755 $UTILITY_DIR/tcc803x-snor-mkimage-tools-cs.exe
./tcc803x-snor-mkimage-tools-cs.exe -c ./mkimage.cs.gcc.cfg -o ../gcc/$OUTPUT_DIR/$OUTPUT_FILE

popd
