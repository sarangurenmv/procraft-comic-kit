clang --target=wasm32 -O2 -nostdlib -ffreestanding -Wl,--no-entry -Wl,--export-memory -Wl,-z,stack-size=1048576 -Wall plugin.c -o plugin.wasm && python3 -I build.py && ls -l *.procraft-plugin
