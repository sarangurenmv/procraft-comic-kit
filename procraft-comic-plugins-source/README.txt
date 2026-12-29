ProCraft comic plugins - source code

comic-panels   version 1.1.0
comic-bubbles  version 1.3.0

In each folder:
  plugin.c   the plugin itself
  build.py   the manifest (name, version, controls) and packaging
  build.sh   compiles and packages

To build (needs clang with wasm32 support, wasm-ld and python3):
  cd comic-panels    (or comic-bubbles)
  sh build.sh

That writes the .procraft-plugin file in the same folder.
When you change a plugin, raise its version number in build.py.
