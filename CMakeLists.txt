name: Build PS Vita VPK
on: [push, workflow_dispatch]

jobs:
  build:
    runs-on: ubuntu-latest
    container: vitasdk/vitasdk:latest
    steps:
      - uses: actions/checkout@v4
      - name: Compile and Pack
        run: |
          export VITASDK=/usr/local/vitasdk
          export PATH=$VITASDK/bin:$PATH
          
          # Компилируем исходник напрямую
          arm-vita-eabi-gcc -Wall -O3 -o tetris.elf main.c -lvita2d -lSceCtrl_stub -lSceKernel_stub -lSceRtc_stub -lSceDisplay_stub -lSceSysmodule_stub -lSceGxm_stub -lSceCommonDialog_stub
          
          # Создаем файл конфигурации для упаковщика
          cat <<EOF > param.sfo
          VITA_TITLE=Tetris
          VITA_TITLEID=VITATETRIS
          VITA_CATEGORY=gd
          VITA_VERSION=01.00
          VITA_APP_VER=01.00
          EOF
          
          # Упаковываем в vpk
          vita-make-fself tetris.elf eboot.bin
          vita-make-vpk -s param.sfo -b eboot.bin -a tetris.elf tetris.vpk
          
      - uses: actions/upload-artifact@v4
        with:
          name: Tetris-VPK
          path: tetris.vpk
