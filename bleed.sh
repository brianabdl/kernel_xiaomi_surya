#!/usr/bin/bash

git clone --depth=1 https://github.com/mvaisakh/gcc-arm64 -b gcc-master gcc64
git clone --depth=1 https://github.com/mvaisakh/gcc-arm -b gcc-master gcc32
git clone --depth=1 https://github.com/stormbreaker-project/AnyKernel3 -b surya AnyKernel
git clone --depth=1 https://android.googlesource.com/platform/system/libufdt libufdt

IMAGE=$(pwd)/out/arch/arm64/boot/Image.gz-dtb
TANGGAL=$(date +"%F-%S")
LOG=$(echo *.log)
START=$(date +"%s")

TC_DIR=${PWD}
GCC64_DIR="${PWD}/gcc64"
GCC32_DIR="${PWD}/gcc32"
export PATH="$TC_DIR/bin/:$GCC64_DIR/bin/:$GCC32_DIR/bin/:/usr/bin:$PATH"
export ARCH=arm64
export KBUILD_BUILD_HOST="lostvanye_builds"
export KBUILD_BUILD_USER="escanor"

# Compile plox
function compile() {
   make O=out ARCH=arm64 surya-perf_defconfig
   make -j$(nproc --all) O=out \
                ARCH=arm64 \
			    CROSS_COMPILE_ARM32=arm-eabi- \
			    CROSS_COMPILE=aarch64-elf- \
			    AR=aarch64-elf-ar \
			    OBJDUMP=aarch64-elf-objdump \
			    STRIP=aarch64-elf-strip 2>&1 | tee error.log
   
}

# Zipping
function zipping() {
    cp out/arch/arm64/boot/Image.gz-dtb AnyKernel
    python "libufdt/utils/src/mkdtboimg.py" \
            create "out/arch/arm64/boot/dtbo.img" --page_size=4096 out/arch/arm64/boot/dts/qcom/*.dtbo
    cp out/arch/arm64/boot/dtbo.img AnyKernel
    cd AnyKernel
    zip -r9 ../surya-Stormbreaker-${TANGGAL}.zip * -x *.git *README.md *.github *placeholder
    cd ..
}

compile
zipping
END=$(date +"%s")
DIFF=$(($END - $START))
echo "Build took $(($DIFF / 60)) minute(s) and $(($DIFF % 60)) second(s)."