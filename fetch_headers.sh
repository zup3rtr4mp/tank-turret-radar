#!/bin/sh
# Downloads the vendor headers (not committed to this repository).
set -e
mkdir -p vendor
M=https://raw.githubusercontent.com/ARMmbed/mbed-os/mbed-os-6.17.0
curl -sfL $M/targets/TARGET_Freescale/TARGET_KLXX/TARGET_KL25Z/device/MKL25Z4.h -o vendor/MKL25Z4.h
for f in core_cm0plus.h cmsis_gcc.h cmsis_compiler.h cmsis_version.h; do
  curl -sfL https://raw.githubusercontent.com/ARM-software/CMSIS_5/5.9.0/CMSIS/Core/Include/$f -o vendor/$f
done
# only the clock variable declared here is used
printf '#include <stdint.h>\nextern uint32_t SystemCoreClock;\n' > vendor/system_MKL25Z4.h
